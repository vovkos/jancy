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
#include "jnc_ct_Function.h"
#include "jnc_ct_FunctionOverload.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_ClassType.h"
#include "jnc_ct_Parser.llk.h"

namespace jnc {
namespace ct {

//..............................................................................

sl::StringRef
Function::createLinkId() {
	if (!m_name.isEmpty())
		return createLinkIdImpl(m_module);

	sl::StringRef name = getFunctionKindString(m_functionKind);
	sl::StringRef parentLinkId;
	if (m_parentNamespace)
		parentLinkId = m_parentNamespace->getDeclItem()->getLinkId();

	if (parentLinkId.isEmpty())
		return name;

	sl::String linkId = parentLinkId;
	linkId.appendCu('.');
	linkId += name;
	return linkId;
}

sl::StringRef
Function::createItemString(size_t index) {
	if (index != ModuleItemStringKind_Synopsis || !isMember())
		return createItemStringImpl(index, this, m_type, 0);

	m_type->ensureNoImports();

	sl::String synopsis = m_type->getReturnType()->getTypeStringPrefix();
	synopsis.appendCu(' ');
	synopsis += getItemName();
	synopsis += m_type->getShortType()->getTypeStringSuffix();
	m_type->getReturnType()->getTypeStringSuffix();

	ConstKind thisConstKind = getConstKindFromFlags(m_type->getThisArgType()->getFlags());
	if (thisConstKind) {
		synopsis.appendCu(' ');
		synopsis += getConstKindString(thisConstKind);
	}

	return synopsis;
}

void
Function::prepareLlvmFunction() {
	ASSERT(!m_llvmFunction);

	sl::String llvmName = '?' + getLinkId(); // as to avoid linking conflicts
	m_llvmFunction = m_type->getCallConv()->createLlvmFunction(m_type, llvmName);

	if (canCompile())
		m_module->markForCompile(this);
	else if (m_type->getReturnType()->getTypeKind() == TypeKind_ClassPtr)
		m_module->m_typeMgr.addExternalReturnType(((ClassPtrType*)m_type->getReturnType())->getTargetType());
	else if (isDerivableTypePtrType(m_type->getReturnType()))
		m_module->m_typeMgr.addExternalReturnType((DerivableType*)((DataPtrType*)m_type->getReturnType())->getTargetType());
}

void
Function::prepareLlvmDiSubprogram() {
	ASSERT(!m_llvmDiSubprogram);
	m_llvmDiSubprogram = m_module->m_llvmDiBuilder.createFunction(this);
}

void
Function::convertToMemberMethod(DerivableType* parentType) {
	m_parentNamespace = parentType;
	m_type = parentType->getMemberMethodType(m_type, m_thisArgTypeFlags);

	ASSERT(!m_type->getArgArray().isEmpty());
	m_thisArgType = m_type->getArgArray()[0]->getType();
	m_thisType = getInnerArgType(m_thisArgType); // const? -> __autoconst inside the body
}

void
Function::prepareInnerType() {
	ASSERT(!m_innerType);

	if (!(m_type->getFlags() & TypeFlag_Dual)) {
		m_innerType = m_type;
		return;
	}

	// inside the body, we are insiders; the object is 'this' (already __autoconst if const?)

	ConstKind constKind = m_thisType ? getConstKindFromFlags(m_thisType->getFlags()) : ConstKind_None;
	m_innerType = (FunctionType*)m_module->m_typeMgr.foldDualType(m_type, AccessKind_Protected, constKind);
	bool result = m_innerType->ensureLayout();
	ASSERT(result); // the declared type is laid out, so is its fold

	if (m_module->hasCodeGen())
		m_innerType->getLlvmType(); // call conventions fill arg ABI flags when preparing the (identical) LLVM type
}

bool
Function::require() {
	if (canCompile())
		m_module->markForCompile(this);
	else
		m_module->m_functionMgr.m_requiredExternalFunctionArray.append(this);

	return true;
}

bool
Function::compile() {
	ASSERT(hasBody() || hasInitializer()); // otherwise, what are we doing here?
	ASSERT(!m_prologueBlock); // otherwise, already compiled

	bool result = m_type->ensureLayout();
	if (!result)
		return false;

	if (m_parentUnit)
		m_module->m_unitMgr.setCurrentUnit(m_parentUnit);

	if (hasBody()) { // a function with a body
		m_module->m_functionMgr.prologue(this, m_bodyPos);
		Scope* scope = m_module->m_namespaceMgr.getCurrentScope();

		if (m_templateInstance) {
			const sl::RcArray<TemplateArgType*>& templateArgArray = m_templateInstance->m_template->getArgArray();
			size_t argCount = templateArgArray.getCount();
			ASSERT(argCount == m_templateInstance->m_argArray.getCount());
			for (size_t i = 0; i < argCount; i++)
				scope->addItem(templateArgArray[i]->getName(), m_templateInstance->m_argArray[i]);
		}

		scope->addUsingSet(m_usingSet);

		Parser parser(m_module, m_pragmaConfig, Parser::Mode_Compile);
		SymbolKind symbolKind = SymbolKind_compound_stmt;

		if (m_functionKind == FunctionKind_Constructor ||
			m_functionKind == FunctionKind_StaticConstructor
		) {
			NamespaceKind namespaceKind = m_parentNamespace->getNamespaceKind();
			switch (namespaceKind) {
			case NamespaceKind_Type:
				parser.m_constructorType = static_cast<DerivableType*>(m_parentNamespace);
				symbolKind = SymbolKind_constructor_compound_stmt;
				break;

			case NamespaceKind_Property:
				parser.m_constructorProperty = static_cast<Property*>(m_parentNamespace);
				symbolKind = SymbolKind_constructor_compound_stmt;
				break;
			}
		}

		if (m_bodyTokenList.isEmpty()) {
			bool result = parser.tokenizeBody(&m_bodyTokenList, m_bodyPos, m_body);
			if (!result)
				return false;
		}

		return
			parser.parseTokenList(symbolKind, &m_bodyTokenList) &&
			m_module->m_functionMgr.epilogue();
	}

	// otherwise, a redirected function

	Parser parser(m_module, m_pragmaConfig, Parser::Mode_Parse);
	result = parser.parseTokenList(SymbolKind_qualified_name_save, &m_initializer);
	if (!result)
		return false;

	FindModuleItemResult findResult = m_parentNamespace->findItemTraverse(*this, parser.getLastQualifiedName());
	if (!findResult.m_result)
		return false;

	if (!findResult.m_item)
		return err::fail("'%s' not found", parser.getLastQualifiedName().getFullName().sz());

	// ctors/dtors require special prologues/epiloges

	bool isCtorDtor =
		m_functionKind >= FunctionKind_StaticConstructor &&
		m_functionKind <= FunctionKind_Destructor;

	Value targetValue;
	ModuleItemKind itemKind = findResult.m_item->getItemKind();
	Function* targetFunction = NULL;
	switch (itemKind) {
	case ModuleItemKind_Function:
		targetFunction = (Function*)findResult.m_item;
		if (isCtorDtor || targetFunction->getType()->isEqual(m_type)) {
			targetValue = targetFunction;
			targetFunction = NULL;
		}

		break;

	case ModuleItemKind_FunctionOverload:
		if (!isCtorDtor)
			targetFunction = ((FunctionOverload*)findResult.m_item)->findOverload(m_type);

		if (!targetFunction)
			targetValue = (FunctionOverload*)findResult.m_item;
		break;

	default:
		return err::fail("'%s' is not function", parser.getLastQualifiedName().getFullName().sz());
	}

	if (targetFunction) { // can re-use target function directly
		llvm::Function* llvmFunction = targetFunction->getLlvmFunction();
		if (m_llvmFunction) // otherwise, required but not referenced yet
			m_llvmFunction->replaceAllUsesWith(llvmFunction);

		m_llvmFunction = llvmFunction;
		return true;
	}

	// have to make a call because of either conversion or extra prologue/epilogue actions (such as in constructor)

	size_t argCount = m_type->getArgArray().getCount();

	sl::SmallArray<Value> argValueArray;
	argValueArray.setCount(argCount);

	m_module->m_functionMgr.internalPrologue(this, argValueArray.p(), argCount);

	sl::BoxList<Value> argValueList;
	for (size_t i = 0; i < argCount; i++)
		argValueList.insertTail(argValueArray[i]);

	Value resultValue;
	result = m_module->m_operatorMgr.callOperator(targetValue, &argValueList, &resultValue);
	if (!result)
		return false;

	if (m_type->getTypeKind() != TypeKind_Void) {
		result = m_module->m_controlFlowMgr.ret(resultValue);
		if (!result)
			return false;
	}

	m_module->m_functionMgr.internalEpilogue();
	return true;
}

bool
Function::generateDocumentation(
	const sl::StringRef& outputDir,
	sl::String* itemXml,
	sl::String* indexXml
) {
	bool result = m_type->ensureNoImports();
	if (!result)
		return false;

	dox::Block* doxyBlock = m_module->m_doxyHost.getItemBlock(this);

	itemXml->format("<memberdef kind='function' id='%s'", doxyBlock->getRefId ().sz());

	if (m_accessKind != AccessKind_Public)
		itemXml->appendFormat(" prot='%s'", getAccessKindString(m_accessKind));

	if (m_storageKind == StorageKind_Static && m_parentNamespace && m_parentNamespace->getNamespaceKind() == NamespaceKind_Type)
		itemXml->append(" static='yes'");

	if (isMember() && getConstKindFromFlags(m_thisArgTypeFlags) == ConstKind_Const)
		itemXml->append(" const='yes'");

	if (isVirtual())
		itemXml->appendFormat(" virt='%s'", getStorageKindString(m_storageKind));

	itemXml->appendFormat(">\n<functionkind>%s</functionkind>\n", getFunctionKindString(m_functionKind));
	itemXml->appendFormat("<name>%s</name>\n", !m_name.isEmpty () ? m_name.sz() : getFunctionKindString(m_functionKind));

	itemXml->append(m_type->getDoxyTypeString());
	itemXml->append(doxyBlock->getImportString());
	itemXml->append(doxyBlock->getDescriptionString());
	itemXml->append(getDoxyLocationString());
	itemXml->append("</memberdef>\n");

	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
