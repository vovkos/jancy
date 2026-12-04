//..............................................................................
//
//  This file is part of the Jancy toolkit.
//
//  Jancy is distributed under the MIT license.
//  For details see accompanying license.txt file,
//  the public copy of which is also available at:
//  http://tibbo.com/downloads/archive/jancy/license.txt
//
//..............................................................................

#include "pch.h"
#include "jnc_ct_Template.h"
#include "jnc_ct_UnionType.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_ParseContext.h"
#include "jnc_ct_Parser.llk.h"

namespace jnc {
namespace ct {

//..............................................................................

size_t
TemplateInstance::appendArgLinkId(sl::String* string) const {
	string->appendCu('<');

	size_t argCount = m_argArray.getCount();
	for (size_t i = 0; i < argCount; i++)
		*string += m_argArray[i]->getSignature();

	string->appendCu('>');
	return string->getLength();
}

size_t
TemplateInstance::appendArgString(sl::String* string) const {
	string->appendCu('<');

	*string += m_argArray[0]->getTypeString();
	size_t argCount = m_argArray.getCount();
	for (size_t i = 1; i < argCount; i++) {
		*string += ", ";
		*string += m_argArray[i]->getTypeString();
	}

	string->appendCu('>');
	return string->getLength();
}

inline
ModuleItem*
TemplateInstance::failInstantiation() {
	m_error = err::getLastError();
	m_item = NULL;
	return NULL;
}

//..............................................................................

ModuleItem*
Template::instantiate(const sl::ArrayRef<Type*>& argArray0) {
	size_t argCount = m_argArray.getCount();
	size_t actualArgCount = argArray0.getCount();
	if (actualArgCount > argCount)
		return err::fail<ModuleItem*>(NULL, "too many template arguments for '%s'", getItemName().sz());

	if (actualArgCount == argCount && argArray0.find(NULL) == -1) {
		m_module->m_namespaceMgr.openTemplateInstNamespace(*this, m_argArray, argArray0);
		ModuleItem* item = instantiateImpl(argArray0);
		m_module->m_namespaceMgr.closeTemplateInstNamespace();
		return item;
	}

	char buffer[256];
	sl::Array<Type*> argArray(rc::BufKind_Stack, buffer, sizeof(buffer));
	argArray.setCountZeroConstruct(argCount);
	memcpy(argArray.p(), argArray0, actualArgCount * sizeof(Type*));

	m_module->m_namespaceMgr.openTemplateInstNamespace(*this, m_argArray, argArray);
	ModuleItem* item = setDefaultArgs(&argArray) ? instantiateImpl(argArray) : NULL;
	m_module->m_namespaceMgr.closeTemplateInstNamespace();
	return item;
}

ModuleItem*
Template::instantiate(
	const ModuleItemContext& context,
	const sl::List<Token>& argArrayTokenList
) {
	if (argArrayTokenList.isEmpty())
		return instantiate(sl::ArrayRef<Type*>());

	sl::List<Token> tokenList;
	cloneTokenList(&tokenList, argArrayTokenList);

	ParseContext parseContext(ParseContextKind_TypeName, m_module, context);
	Parser parser(m_module, m_pragmaConfig, Parser::Mode_Compile);
	bool result = parser.parseTokenList(SymbolKind_template_inst_type_name_list_save, &tokenList);
	return result ? instantiate(parser.getLastTypeArray()) : NULL;
}

bool
Template::setDefaultArgs(sl::Array<Type*>* argArray) {
	Namespace* nspace = m_module->m_namespaceMgr.getCurrentNamespace();
	ASSERT(nspace->getNamespaceKind() == NamespaceKind_TemplateInstantiation);

	size_t count = argArray->getCount();
	sl::Array<Type*>::Rwi rwi = argArray->rwi();
	for (size_t i = 0; i < count; i++) {
		if (rwi[i])
			continue;

		TemplateDeclType* defaultType = m_argArray[i]->getDefaultType();
		if (!defaultType)
			return err::fail(
				"argument '%s' of template '%s' has no default type",
				m_argArray[i]->getName().sz(),
				getItemName().sz()
			);

		Type* type = defaultType->instantiate(*argArray);
		if (!type)
			return false;

		rwi[i] = type;
		bool result = nspace->addItem(m_argArray[i]->getName(), type);
		ASSERT(result); // should have been checked in parser
	}

	return true;
}

ModuleItem*
Template::instantiateImpl(const sl::ArrayRef<Type*>& argArray) {
	size_t argCount = argArray.getCount();
	ASSERT(argCount == m_argArray.getCount());

	sl::String signature;
	for (size_t i = 0; i < argCount; i++)
		signature += argArray[i]->getSignature();

	sl::StringHashTableIterator<TemplateInstance> mapIt = m_instanceMap.visit(signature);
	TemplateInstance* instance = &mapIt->m_value;
	instance->m_template = this;
	instance->m_argArray = argArray;

	if (instance->m_item)
		return instance->m_item;

	if (instance->m_error)
		return err::fail<ModuleItem*>(NULL, instance->m_error);

	if (m_flags & PtrTypeFlag_ConstKindMask) {
		ASSERT(argArray.getCount() == 2);

		ModuleItem* item = argArray[0]->getDualConstType(argArray[1], getConstKindFromFlags(m_flags));
		if (!item)
			return instance->failInstantiation();

		instance->m_item = item;
	} else if (m_declType) {
		uint_t thisArgTypeFlags;
		DerivableType* parentType = m_declType->getParentType();
		Type* type = m_declType->instantiate(argArray, parentType ? &thisArgTypeFlags : NULL);
		if (!type)
			return instance->failInstantiation();

		if (m_storageKind == StorageKind_Typedef) {
			Typedef* tdef = m_module->m_typeMgr.createTypedef(m_name, type);
			tdef->m_templateInstance = instance;
			copyDecl(tdef);
			instance->m_item = tdef;
		} else {
			if (type->getTypeKind() != TypeKind_Function) {
				err::setError("cannot instantiate template '%s' (not a function)", getItemName().sz());
				return instance->failInstantiation();
			}

			Function* function = m_module->m_functionMgr.createFunction((FunctionType*)type);
			function->m_templateInstance = instance;
			copyDecl(function);
			instance->m_item = function;

			if (parentType) {
				function->m_thisArgTypeFlags = thisArgTypeFlags;
				function->convertToMemberMethod(parentType);
			}
		}
	} else {
		DerivableType* type;
		switch (m_derivableTypeKind) {
		case TypeKind_Struct:
			type = m_module->m_typeMgr.createStructType(m_name, m_pragmaConfig->m_fieldAlignment);
			break;

		case TypeKind_Union:
			type = m_module->m_typeMgr.createUnionType(m_name, m_pragmaConfig->m_fieldAlignment);
			break;

		case TypeKind_Class:
			type = m_module->m_typeMgr.createClassType(m_name, m_pragmaConfig->m_fieldAlignment);
			break;

		default:
			ASSERT(false);
			return instance->failInstantiation();
		}

		TemplateNamespace* nspace = (TemplateNamespace*)m_module->m_namespaceMgr.getCurrentNamespace();
		ASSERT(nspace->getNamespaceKind() == NamespaceKind_TemplateInstantiation);

		// prepare decl info, link, and make it findable right away
		copyDecl(type);
		instance->m_item = type;
		type->m_templateInstance = instance;
		nspace->m_instanceType = type;

		for (size_t i = 0; i < argCount; i++) {
			const sl::StringRef& name = m_argArray[i]->getName();
			Typedef* tdef = m_module->m_typeMgr.createTypedef(name, argArray[i]);
			bool result = type->addItem(tdef);
			ASSERT(result); // should have been checked in parser
		}

		size_t baseCount = m_baseTypeArray.getCount();
		for (size_t i = 0; i < baseCount; i++) {
			Type* baseType = m_baseTypeArray[i]->instantiate(argArray);
			bool result = baseType && type->addBaseType(baseType);
			if (!result)
				return instance->failInstantiation();
		}

		size_t orphanCount = m_orphanArray.getCount();
		for (size_t i = 0; i < orphanCount; i++) {
			Orphan* orphan = m_module->m_namespaceMgr.cloneOrphan(m_orphanArray[i]);
			if (orphan->getOrphanKind() != OrphanKind_Template) {
				err::setError(
					"incompatible orphan '%s' in '%s'",
					orphan->getItemName().sz(),
					getItemName().sz()
				);

				orphan->pushSrcPosError();
				return instance->failInstantiation();
			}

			orphan->addTemplateInstantiation(argArray);
			type->addOrphan(orphan);
		}
	}

	return instance->m_item;
}

bool
Template::deduceArgs(
	sl::Array<Type*>* templateArgArray,
	const sl::ArrayRef<Type*>& argTypeArray,
	const sl::ConstBoxList<Value>& argValueList
) {
	ASSERT(m_declType);

	FunctionType* deductionType = (FunctionType*)m_declType->ensureDeductionType();
	if (!deductionType)
		return false;

	if (deductionType->getTypeKind() != TypeKind_Function)
		return err::fail("cannot deduce arguments of template '%s' (not a function)", getItemName().sz());

	const sl::Array<FunctionArg*>& functionArgArray = deductionType->getArgArray();
	size_t functionArgCount = functionArgArray.getCount();
	if (functionArgCount != argValueList.getCount())
		return err::fail("'%s' does not take %d argument(s)", getItemName().sz(), argValueList.getCount());

	size_t templateArgCount = m_argArray.getCount();
	templateArgArray->setCountZeroConstruct(templateArgCount);

	if (!argTypeArray.isEmpty()) {
		sl::Array<Type*>::Rwi rwi = templateArgArray->rwi();
		size_t j = 0;
		size_t argTypeCount = argTypeArray.getCount();
		for (size_t i = 0; i < templateArgCount && j < argTypeCount; i++, j++) {
			Type* type = argTypeArray[j];
			if (type)
				rwi[i] = type;
		}
	}

	sl::ConstBoxIterator<Value> it = argValueList.getHead();
	for (size_t i = 0; i < functionArgCount; i++, it++) {
		if (it->getValueKind() == ValueKind_Null) // null is not deducible to a type
			continue;

		Value argTypeValue;
		bool result = m_module->m_operatorMgr.prepareOperandType(*it, &argTypeValue);
		if (!result)
			return false;

		result = functionArgArray[i]->getType()->deduceTemplateArgs(
			templateArgArray,
			decayPtrType(argTypeValue.getType())
		);

		if (!result)
			return false;
	}

	for (size_t i = 0; i < templateArgCount; i++)
		if (!(*templateArgArray)[i])
			return err::fail(
				"cannot deduce argument '%s' of template '%s'",
				m_argArray[i]->getName().sz(),
				getItemName().sz()
			);

	return true;
}

sl::StringRef
Template::createItemString(size_t index) {
	static const sl::StringRef derivableTypeKindPrefixTable[] = {
		"struct ",          // TypeKind_Struct,
		"union ",           // TypeKind_Union,
		"class ",           // TypeKind_Class,
	};

	switch (index) {
	case ModuleItemStringKind_QualifiedName:
		break;

	case ModuleItemStringKind_Synopsis: {
		sl::String string;
		if (m_flags & PtrTypeFlag_ConstKindMask)
			return getItemName();

		if (m_derivableTypeKind != TypeKind_Void) {
			string = derivableTypeKindPrefixTable[m_derivableTypeKind - TypeKind_Struct];
			string += getItemName();
			return string;
		}

		ASSERT(m_declType);
		Type* deductionType = m_declType->ensureDeductionType();
		if (!deductionType) {
			string = m_storageKind == StorageKind_Typedef ? "typedef " : "template ";
			string += getItemName();
			return string;
		}

		if (m_storageKind == StorageKind_Typedef)
			string = "typedef ";

		string += deductionType->getTypeStringPrefix();
		string.appendCu(' ');
		string += getItemName();
		string += deductionType->getTypeStringSuffix();
		return string;
		}

	default:
		return sl::StringRef();
	}

	sl::String string = createQualifiedNameImpl();
	string.appendCu('<');

	size_t count = m_argArray.getCount();
	ASSERT(count);

	string += m_argArray[0]->getName();
	for (size_t i = 1; i < count; i++) {
		string += ", ";
		string += m_argArray[i]->getName();
	}

	string.appendCu('>');
	return string;
}

//..............................................................................

} // namespace ct
} // namespace jnc
