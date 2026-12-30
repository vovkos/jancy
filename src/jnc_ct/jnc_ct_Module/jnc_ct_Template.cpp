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

	sl::SmallArray<Type*> argArray;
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
	for (size_t i = 0; i < count; i++) {
		if ((*argArray)[i])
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

		(*argArray)[i] = type;
		bool result = nspace->addItem(m_argArray[i]->getName(), type);
		ASSERT(result); // should have been checked in parser
	}

	return true;
}

ModuleItem*
Template::instantiateImpl(const sl::ArrayRef<Type*>& argArray) {
	size_t argCount = argArray.getCount();
	ASSERT(argCount == m_argArray.getCount());

	sl::SmallString signature;
	for (size_t i = 0; i < argCount; i++) {
		Type* arg = argArray[i];
		if (arg->getFlags() & TypeFlag_Dual) // an instance would fold duals relative to itself, not its user
			return err::fail<ModuleItem*>(NULL, "'%s' cannot be a template argument", arg->getTypeString().sz());

		signature += arg->getSignature();
	}

	sl::StringHashTableIterator<TemplateInstance> mapIt = m_instanceMap.visit(signature);
	TemplateInstance* instance = &mapIt->m_value;
	if (instance->m_item)
		return instance->m_item;

	if (instance->m_error)
		return err::fail<ModuleItem*>(NULL, instance->m_error);

	if (instance->m_template)
		return err::fail<ModuleItem*>(NULL, "recursive instantiation of template '%s'", getItemName().sz());

	instance->m_template = this;
	instance->m_argArray = argArray;

	if (m_flags & PtrTypeFlag_ConstKindMask) {
		ASSERT(argArray.getCount() == 2);

		ModuleItem* item = argArray[0]->getDualConstType(argArray[1], getConstKindFromFlags(m_flags));
		if (!item)
			return instance->failInstantiation();

		instance->m_item = item;
	} else if (m_typeKind == TypeKind_Property) {
		Property* prop = instantiateProperty(instance);
		if (!prop)
			return instance->failInstantiation();

		instance->m_item = prop;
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
			tdef->m_flags |= m_flags & ModuleItemFlag_User;
			instance->m_item = tdef;
		} else {
			if (type->getTypeKind() != TypeKind_Function) {
				err::setError("cannot instantiate template '%s' (not a function)", getItemName().sz());
				return instance->failInstantiation();
			}

			Function* function = m_module->m_functionMgr.createFunction((FunctionType*)type);
			function->m_templateInstance = instance;
			copyDecl(function);
			function->m_flags |= m_flags & ModuleItemFlag_User;
			function->addUsingSet(m_usingSet);
			instance->m_item = function;

			if (parentType) {
				function->m_thisArgTypeFlags = thisArgTypeFlags;
				function->convertToMemberMethod(parentType);
			}
		}
	} else {
		DerivableType* type;
		switch (m_typeKind) {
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
		type->m_flags |= m_flags & ModuleItemFlag_User;
		type->addUsingSet(m_usingSet);
		instance->m_item = type;
		type->m_templateInstance = instance;
		nspace->m_instanceType = type;

		addArgTypedefs(type, argArray);

		size_t baseCount = m_baseTypeArray.getCount();
		for (size_t i = 0; i < baseCount; i++) {
			Type* baseType = m_baseTypeArray[i]->instantiate(argArray);
			bool result = baseType && type->addBaseType(baseType);
			if (!result)
				return instance->failInstantiation();
		}

		if (!cloneOrphans(type, argArray))
			return instance->failInstantiation();
	}

	return instance->m_item;
}

Property*
Template::instantiateProperty(TemplateInstance* instance) {
	FunctionType* getterType = NULL;
	uint_t thisArgTypeFlags = 0;
	if (!m_declType->getDeclarator()->isVoid()) {
		getterType = (FunctionType*)m_declType->instantiate(instance->m_argArray, &thisArgTypeFlags);
		if (!getterType)
			return NULL;

		ASSERT(getterType->getTypeKind() == TypeKind_Function);
	}

	sl::ConstIterator<Variable> lastVariableIt = m_module->m_variableMgr.getVariableList().getTail();
	sl::ConstIterator<Property> lastPropertyIt = m_module->m_functionMgr.getPropertyList().getTail();

	Property* prop = m_module->m_functionMgr.createProperty(m_name);
	prop->copyDecl(this);
	prop->addUsingSet(m_usingSet);
	prop->m_flags |= m_flags & ModuleItemFlag_User;
	prop->m_parentType = m_declType->getParentType();
	prop->m_templateInstance = instance;
	addArgTypedefs(prop, instance->m_argArray);

	ParseContext parseContext(ParseContextKind_Body, m_module, m_parentUnit, m_parentNamespace);
	Parser parser(m_module, m_pragmaConfig, Parser::Mode_Parse);

	bool result =
		cloneOrphans(prop, instance->m_argArray) &&
		parser.parseTemplateProperty(this, prop, getterType, thisArgTypeFlags) &&
		prop->resolveOrphans() &&
		m_module->m_variableMgr.allocateNamespaceVariables(lastVariableIt) &&
		m_module->m_functionMgr.finalizeNamespaceProperties(lastPropertyIt);

	return result ? prop : NULL;
}

void
Template::addArgTypedefs(
	Namespace* nspace,
	const sl::ArrayRef<Type*>& argArray
) {
	size_t count = argArray.getCount();
	for (size_t i = 0; i < count; i++) {
		Typedef* tdef = m_module->m_typeMgr.createTypedef(m_argArray[i]->getName(), argArray[i]);
		bool result = nspace->addItem(tdef);
		ASSERT(result); // should have been checked in parser
	}
}

bool
Template::cloneOrphans(
	Namespace* nspace,
	const sl::ArrayRef<Type*>& argArray
) {
	size_t count = m_orphanArray.getCount();
	for (size_t i = 0; i < count; i++) {
		Orphan* orphan = m_module->m_namespaceMgr.cloneOrphan(m_orphanArray[i]);
		if (orphan->getOrphanKind() != OrphanKind_Template) {
			err::setError(
				"incompatible orphan '%s' in '%s'",
				orphan->getItemName().sz(),
				getItemName().sz()
			);

			orphan->pushSrcPosError();
			return false;
		}

		orphan->addTemplateInstantiation(argArray);
		nspace->addOrphan(orphan);
	}

	return true;
}

bool
Template::deduceArgs(
	sl::Array<Type*>* templateArgArray,
	const sl::ArrayRef<Type*>& argTypeArray,
	const sl::ConstBoxList<Value>& argValueList
) {
	if (m_typeKind != TypeKind_Function)
		return err::fail("cannot deduce arguments of template '%s' (not a function)", getItemName().sz());

	FunctionType* deductionType = (FunctionType*)m_declType->ensureDeductionType();
	if (!deductionType)
		return false;

	if (deductionType->getTypeKind() != TypeKind_Function)
		return err::fail("cannot deduce arguments of template '%s' (not a function)", getItemName().sz());

	const sl::RcArray<FunctionArg*>& functionArgArray = deductionType->getArgArray();
	size_t functionArgCount = functionArgArray.getCount();
	if (functionArgCount != argValueList.getCount())
		return err::fail("'%s' does not take %d argument(s)", getItemName().sz(), argValueList.getCount());

	size_t templateArgCount = m_argArray.getCount();
	templateArgArray->setCountZeroConstruct(templateArgCount);

	if (!argTypeArray.isEmpty()) {
		size_t j = 0;
		size_t argTypeCount = argTypeArray.getCount();
		for (size_t i = 0; i < templateArgCount && j < argTypeCount; i++, j++) {
			Type* type = argTypeArray[j];
			if (type)
				(*templateArgArray)[i] = type;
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
	static const sl::StringRef typeKindPrefixTable[] = {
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

		if (getTypeKindFlags() & TypeKindFlag_Derivable) {
			string = typeKindPrefixTable[m_typeKind - TypeKind_Struct];
			string += getItemName();
			return string;
		}

		ASSERT(m_declType);
		if (m_typeKind == TypeKind_Property && m_declType->getDeclarator()->isVoid()) {
			string = "property ";
			string += getItemName();
			return string;
		}

		Type* deductionType = m_declType->ensureDeductionType();
		if (!deductionType) {
			string = m_storageKind == StorageKind_Typedef ? "typedef " : "template ";
			string += getItemName();
			return string;
		}

		if (m_storageKind == StorageKind_Typedef)
			string = "typedef ";

		string += deductionType->getTypeStringPrefix();
		string += m_typeKind == TypeKind_Property ? " property " : " ";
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
