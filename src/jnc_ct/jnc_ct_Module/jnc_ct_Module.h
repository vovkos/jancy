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

#pragma once

#include "jnc_Module.h"
#include "jnc_ct_TypeMgr.h"
#include "jnc_ct_AttributeMgr.h"
#include "jnc_ct_NamespaceMgr.h"
#include "jnc_ct_FunctionMgr.h"
#include "jnc_ct_VariableMgr.h"
#include "jnc_ct_ConstMgr.h"
#include "jnc_ct_DynamicLayoutMgr.h"
#include "jnc_ct_ControlFlowMgr.h"
#include "jnc_ct_OperatorMgr.h"
#include "jnc_ct_GcShadowStackMgr.h"
#include "jnc_ct_UnitMgr.h"
#include "jnc_ct_ImportMgr.h"
#include "jnc_ct_PragmaMgr.h"
#include "jnc_ct_TemplateMgr.h"
#include "jnc_ct_ExtensionLibMgr.h"
#include "jnc_ct_CodeAssistMgr.h"
#include "jnc_ct_DoxyHost.h"
#include "jnc_ct_LlvmIrBuilder.h"
#include "jnc_ct_LlvmDiBuilder.h"
#include "jnc_ct_Jit.h"
#include "jnc_ct_LeanDataPtrValidator.h"

namespace jnc {
namespace ct {

class Jit;

//..............................................................................

// makes it convenient to initialize childs (especially operators)

class PreModule {
protected:
	PreModule() {
		Module* prevModule = sys::setTlsPtrSlotValue<Module>((Module*)this);
		ASSERT(prevModule == NULL);
	}

public:
	static
	Module*
	getCurrentConstructedModule() {
		return sys::getTlsPtrSlotValue<Module>();
	}

protected:
	void
	finalizeConstruction() {
		sys::setTlsPtrSlotValue<Module>(NULL);
	}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class Module: public PreModule {
	friend class Jit;  // JITters take ownership of llvm::Module & llvm::LLVMContext
	friend class Parser;

protected:
	enum AuxCompileFlag {
		AuxCompileFlag_IntrospectionLib  = 0x80000000,
		AuxCompileFlag_DynamicLayout     = 0x40000000,
		AuxCompileFlag_ConstOperatorOnly = 0x20000000,
	};

	enum AsyncFlag {
		AsyncFlag_CancelCodeAssist = 0x01,
	};

	enum {
		DefaultErrorCountLimit = 100,
	};

	struct RequiredItem {
		ModuleItemKind m_itemKind;
		TypeKind m_typeKind;
		uint_t m_flags;

		RequiredItem();

		RequiredItem(
			ModuleItemKind itemKind,
			uint_t flags
		);

		RequiredItem(
			TypeKind typeKind,
			uint_t flags
		);
	};

protected:
	sl::String m_name;
	ModuleConfig m_config;
	uint_t m_compileFlags;
	ModuleCompileState m_compileState;
	size_t m_uniqueLinkId;
	size_t m_tryCompileLevel;
	size_t m_disableAccessCheckLevel;
	size_t m_compileErrorCount;
	ModuleCompileErrorHandlerFunc* m_compileErrorHandler;
	void* m_compileErrorHandlerContext;
	AttributeObserverFunc* m_attributeObserver;
	void* m_attributeObserverContext;
	uint_t m_attributeObserverItemKindMask;
	volatile int32_t m_asyncFlags;

	sl::Array<Function*> m_compileArray;
	sl::Array<ModuleItem*> m_deepRequireArray;
	sl::BoxList<sl::String> m_sourceList; // need to keep all sources in-memory during compilation
	sl::StringHashTable<bool> m_filePathSet;
	sl::StringHashTable<RequiredItem> m_requireSet;

	Function* m_constructor;

	// codegen-only

	llvm::LLVMContext* m_llvmContext;
	llvm::Module* m_llvmModule;

public:
	TypeMgr m_typeMgr;
	AttributeMgr m_attributeMgr;
	NamespaceMgr m_namespaceMgr;
	FunctionMgr m_functionMgr;
	VariableMgr m_variableMgr;
	ConstMgr m_constMgr;
	DynamicLayoutMgr m_dynamicLayoutMgr;
	ControlFlowMgr m_controlFlowMgr;
	OperatorMgr m_operatorMgr;
	GcShadowStackMgr m_gcShadowStackMgr;
	UnitMgr m_unitMgr;
	ImportMgr m_importMgr;
	PragmaMgr m_pragmaMgr;
	TemplateMgr m_templateMgr;
	ExtensionLibMgr m_extensionLibMgr;
	CodeAssistMgr m_codeAssistMgr;
	DoxyHost m_doxyHost;
	dox::Module m_doxyModule;
	Jit* m_jit;

	// codegen-only

	LlvmIrBuilder m_llvmIrBuilder;
	LlvmDiBuilder m_llvmDiBuilder;

	size_t m_compileErrorCountLimit; // freely adjustible

public:
	Module();
	~Module();

	bool
	hasCodeGen() {
		return !(m_compileFlags & ModuleCompileFlag_DisableCodeGen);
	}

	bool
	hasAccessChecks() {
		return m_disableAccessCheckLevel == 0;
	}

	void
	disableAccessChecks() {
		m_disableAccessCheckLevel++;
	}

	void
	enableAccessChecks() {
		m_disableAccessCheckLevel--;
	}

	bool
	isConstOperatorOnly() {
		return (m_compileFlags & AuxCompileFlag_ConstOperatorOnly) != 0;
	}

	uint_t
	setConstOperatorOnly();

	void
	restoreConstOperatorOnly(uint_t prevFlags) {
		m_compileFlags &= ~AuxCompileFlag_ConstOperatorOnly;
		m_compileFlags |= prevFlags & AuxCompileFlag_ConstOperatorOnly;
	}

	const sl::String&
	getName() {
		return m_name;
	}

	JitKind
	getJitKind() {
		return m_config.m_jitKind;
	}

	uint_t
	getCompileFlags() {
		return m_compileFlags;
	}

	ModuleCompileState
	getCompileState() {
		return m_compileState;
	}

	size_t
	getCompileErrorCount() {
		return m_compileErrorCount;
	}

	void
	enterTryCompile() {
		m_tryCompileLevel++;
	}

	void
	leaveTryCompile() {
		m_tryCompileLevel--;
	}

	size_t
	createUniqueLinkId() {
		return m_uniqueLinkId++;
	}

	sl::String
	createUniqueName(const sl::StringRef& prefix) {
		return sl::formatString("%s-%d", prefix.sz(), createUniqueLinkId());
	}

	bool
	processCompileError(ModuleCompileErrorKind errorKind);

	void
	setCompileErrorHandler(
		ModuleCompileErrorHandlerFunc* handler,
		void* context
	) {
		m_compileErrorHandler = handler;
		m_compileErrorHandlerContext = context;
	}

	void
	setAttributeObserver(
		AttributeObserverFunc* observer,
		void* context,
		uint_t itemKindMask
	);

	void
	notifyAttributeObserver(
		ModuleItem* item,
		AttributeBlock* attributeBlock
	) {
		if (m_attributeObserver && (m_attributeObserverItemKindMask & (1 << item->getItemKind())))
			m_attributeObserver(m_attributeObserverContext, item, attributeBlock);
	}

	llvm::LLVMContext*
	getLlvmContext() {
		ASSERT(m_llvmModule);
		return &m_llvmModule->getContext();
	}

	llvm::Module*
	getLlvmModule() {
		ASSERT(m_llvmModule);
		return m_llvmModule;
	}

	Function*
	getConstructor() {
		return m_constructor;
	}

	void
	markForCompile(Function* function);

	void
	markForDeepRequire(ModuleItem* item); // item must have a namespace

	void
	clear();

	void
	initialize(
		const sl::StringRef& name,
		const ModuleConfig* config
	);

	CodeAssist*
	generateCodeAssist(
		const sl::StringRef& fileName,
		jnc_CodeAssistKind kind,
		size_t offset,
		const sl::StringRef& source
	);

	void
	cancelCodeAssist() {
		setAsyncFlag(AsyncFlag_CancelCodeAssist);
	}

	bool
	parse(
		const sl::StringRef& fileName,
		const sl::StringRef& source
	);

	bool
	parseFile(const sl::StringRef& fileName);

	bool
	parseImports();

	void
	require(
		ModuleItemKind itemKind,
		const sl::StringRef& name,
		uint_t flags = jnc_ModuleRequireFlag_Essential
	) {
		m_requireSet[name] = RequiredItem(itemKind, flags);
	}

	void
	require(
		TypeKind typeKind,
		const sl::StringRef& name,
		uint_t flags = jnc_ModuleRequireFlag_Essential
	) {
		m_requireSet[name] = RequiredItem(typeKind, flags);
	}

	bool
	compile();

	bool
	optimize(uint_t level);

	bool
	createJit();

	bool
	ensureJitCreated() {
		return m_jit || createJit();
	}

	bool
	jit();

	bool
	ensureIntrospectionLibRequired() {
		return (m_compileFlags & AuxCompileFlag_IntrospectionLib) || requireIntrospectionLib();
	}

	bool
	ensureDynamicLayoutRequired() {
		return (m_compileFlags & AuxCompileFlag_DynamicLayout) || requireDynamicLayout();
	}

	sl::String
	getLlvmIrString();

protected:
	void
	setAsyncFlag(AsyncFlag flag);

	void
	clearLlvm();

	void
	disableCodeGen();

	bool
	parseImpl(
		ExtensionLib* lib,
		const sl::StringRef& fileName,
		const sl::StringRef& source
	);

	bool
	compileImpl();

	bool
	requireIntrospectionLib();

	bool
	requireDynamicLayout();

	bool
	processRequireSet();

	bool
	processCompileArray();

	void
	createConstructor();

	Function*
	createGlobalPrimerFunction();

	Function*
	createGlobalInitializerFunction();
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
Module::RequiredItem::RequiredItem() {
	m_itemKind = ModuleItemKind_Undefined;
	m_typeKind = TypeKind_Void;
	m_flags = 0;
}

inline
Module::RequiredItem::RequiredItem(
	ModuleItemKind itemKind,
	uint_t flags
) {
	m_itemKind = itemKind;
	m_typeKind = TypeKind_Void;
	m_flags = flags;
}

inline
Module::RequiredItem::RequiredItem(
	TypeKind typeKind,
	uint_t flags
) {
	m_itemKind = ModuleItemKind_Type;
	m_typeKind = typeKind;
	m_flags = flags;
}

inline
uint_t
Module::setConstOperatorOnly() {
	uint_t prevFlags = m_compileFlags;
	m_compileFlags |= AuxCompileFlag_ConstOperatorOnly;
	return prevFlags;
}

inline
void
Module::setAttributeObserver(
	AttributeObserverFunc* observer,
	void* context,
	uint_t itemKindMask
) {
	m_attributeObserver = observer;
	m_attributeObserverContext = context;
	m_attributeObserverItemKindMask = itemKindMask;
}

inline
void
Module::markForCompile(Function* function) {
	if (function->m_flags & FunctionFlag_CompilePending)
		return;

	function->m_flags |= FunctionFlag_CompilePending;
	m_compileArray.append(function);
}

inline
void
Module::markForDeepRequire(ModuleItem* item) {
	ASSERT(item->getNamespace());

	if (item->m_flags & ModuleItemFlag_DeepRequirePending)
		return;

	item->m_flags |= ModuleItemFlag_DeepRequirePending;
	m_deepRequireArray.append(item);
}

//..............................................................................

inline
void
ModuleItemContext::captureContext(Module* module) {
	setupContext(module->m_unitMgr.getCurrentUnit(), module->m_namespaceMgr.getCurrentNamespace());
}

//..............................................................................

inline
ImportTypeNameAnchor*
TypeMgr::createImportTypeNameAnchor() {
	ImportTypeNameAnchor* anchor = new ImportTypeNameAnchor;
	anchor->m_linkId = m_module->createUniqueLinkId();
	m_importTypeNameAnchorArray.append(anchor);
	return anchor;
}

inline
TemplateDeclType*
TypeMgr::createTemplateDeclType(Declarator* declarator) {
	return createTemplateDeclType(m_module->m_namespaceMgr.getCurrentNamespace(), declarator);
}

//..............................................................................

inline
Type*
TypeName::lookupType(Namespace* nspace) const {
	return lookupTypeImpl(
		ModuleItemContext(m_parentUnit, nspace),
		nspace,
		m_parentUnit->getModule()->getCompileFlags(),
		false
	);
}

//..............................................................................

template <typename T>
T*
MemberBlock::createMethod(
	const sl::StringRef& name,
	FunctionType* shortType
) {
	T* function = m_parent->getModule()->m_functionMgr.createFunction<T>(name, shortType);
	bool result = addMethod(function);
	ASSERT(result);
	return function;
}

template <typename T>
T*
MemberBlock::createUnnamedMethod(
	FunctionKind functionKind,
	FunctionType* shortType
) {
	T* function = m_parent->getModule()->m_functionMgr.createFunction<T>(shortType);
	function->m_functionKind = functionKind;
	bool result = addMethod(function);
	ASSERT(result);
	return function;
}

template <typename T>
T*
MemberBlock::createDefaultMethod(uint_t thisArgTypeFlags) {
	Module* module = m_parent->getModule();
	FunctionType* type = (FunctionType*)module->m_typeMgr.getStdType(StdType_SimpleFunction);
	T* function = module->m_functionMgr.createFunction<T>(sl::StringRef(), type);
	function->m_thisArgTypeFlags = thisArgTypeFlags;
	bool result = addMethod(function);
	ASSERT(result);
	return function;
}

//..............................................................................

inline
ArrayType*
Type::getArrayType(size_t elementCount) {
	return m_module->m_typeMgr.getArrayType(this, elementCount);
}

inline
DataPtrType*
Type::getDataPtrType(
	uint_t bitOffset,
	uint_t bitCount,
	TypeKind typeKind,
	uint_t flags
) {
	return m_module->m_typeMgr.getDataPtrType(this, bitOffset, bitCount, typeKind, flags);
}

inline
DataPtrType*
Type::getDataPtrType(
	TypeKind typeKind,
	uint_t flags
) {
	return m_module->m_typeMgr.getDataPtrType(this, typeKind, flags);
}

inline
Type*
Type::getFoldedTypeIfDual() {
	return (m_flags & TypeFlag_Dual) ? m_module->m_operatorMgr.foldDualType(this) : this;
}

inline
FunctionArg*
Type::getSimpleFunctionArg(uint_t ptrTypeFlags) {
	return m_module->m_typeMgr.getSimpleFunctionArg(this, ptrTypeFlags);
}

inline
void
Type::prepareSimpleTypeVariable(StdType stdType) {
	ASSERT(!m_typeVariable);
	m_typeVariable = m_module->m_variableMgr.createRtlItemVariable(
		stdType,
		"jnc.g_type_" + getSignature(),
		this
	);
}

//..............................................................................

inline
FunctionPtrType*
FunctionType::getFunctionPtrType(
	TypeKind typeKind,
	uint_t flags
) {
	return m_module->m_typeMgr.getFunctionPtrType(this, typeKind, flags);
}

inline
ClassType*
FunctionType::getMulticastType() {
	return m_module->m_typeMgr.getMulticastType(this);
}

inline
FunctionType*
FunctionType::getMemberMethodType(
	DerivableType* parentType,
	uint_t thisArgTypeFlags
) {
	return m_module->m_typeMgr.getMemberMethodType(parentType, this, thisArgTypeFlags);
}

inline
FunctionType*
FunctionType::getStdObjectMemberMethodType() {
	return m_module->m_typeMgr.getStdObjectMemberMethodType(this);
}

//..............................................................................

inline
ClassType*
FunctionPtrType::getMulticastType() {
	return m_module->m_typeMgr.getMulticastType(this);
}

//..............................................................................

inline
PropertyPtrType*
PropertyType::getPropertyPtrType(
	TypeKind typeKind,
	uint_t flags
) {
	return m_module->m_typeMgr.getPropertyPtrType(this, typeKind, flags);
}

inline
PropertyType*
PropertyType::getMemberPropertyType(ClassType* classType) {
	return m_module->m_typeMgr.getMemberPropertyType(classType, this);
}

inline
PropertyType*
PropertyType::getStdObjectMemberPropertyType() {
	return m_module->m_typeMgr.getStdObjectMemberPropertyType(this);
}

inline
PropertyType*
PropertyType::getShortType() {
	return m_module->m_typeMgr.getShortPropertyType(this);
}

inline
StructType*
PropertyType::getVtableStructType() {
	return m_module->m_typeMgr.getPropertyVtableStructType(this);
}

//..............................................................................

inline
FunctionType*
DerivableType::getMemberMethodType(
	FunctionType* shortType,
	uint_t thisArgTypeFlags
) {
	return m_module->m_typeMgr.getMemberMethodType(this, shortType, thisArgTypeFlags);
}

inline
PropertyType*
DerivableType::getMemberPropertyType(PropertyType* shortType) {
	return m_module->m_typeMgr.getMemberPropertyType(this, shortType);
}

//..............................................................................

inline
ClassPtrType*
ClassType::getClassPtrType(
	TypeKind typeKind,
	uint_t flags
) {
	return m_module->m_typeMgr.getClassPtrType(this, typeKind, flags);
}

//..............................................................................

inline
void
Typedef::prepareShadowType() {
	ASSERT(!m_shadowType);
	m_shadowType = m_module->m_typeMgr.createTypedefShadowType(this);
}

//..............................................................................

inline
Variable*
Variable::getDeclVariable() {
	if (!m_declVariable)
		m_declVariable = m_module->m_variableMgr.createRtlItemVariable(
			StdType_Variable,
			"jnc.g_decl." + getLinkId(),
			this
		);

	return m_declVariable;
}

//..............................................................................

inline
Variable*
Function::getDeclVariable() {
	if (!m_declVariable)
		m_declVariable = m_module->m_variableMgr.createRtlItemVariable(
			StdType_Function,
			"jnc.g_decl." + getLinkId(),
			this
		);

	return m_declVariable;
}

//..............................................................................

inline
Variable*
Property::getDeclVariable() {
	if (!m_declVariable)
		m_declVariable = m_module->m_variableMgr.createRtlItemVariable(
			StdType_Property,
			"jnc.g_decl." + getLinkId(),
			this
		);

	return m_declVariable;
}

//..............................................................................

inline
Variable*
EnumConst::getDeclVariable() {
	if (!m_declVariable)
		m_declVariable = m_module->m_variableMgr.createRtlItemVariable(
			StdType_EnumConst,
			"jnc.g_decl." + getLinkId(),
			this
		);

	return m_declVariable;
}

//..............................................................................

inline
bool
Unit::isRootUnit() {
	return this == m_module->m_unitMgr.getRootUnit();
}

//..............................................................................

inline
void
Jit::clearLlvmModule() {
	m_module->m_llvmModule = NULL;
}

inline
void
Jit::clearLlvmContext() {
	m_module->m_llvmContext = NULL;
}

inline
llvm::Function*
Jit::getLlvmFunction(Function* function) {
	return
		!function->hasLlvmFunction() ? NULL : // never used
		!function->getLlvmFunctionName().isEmpty() ?
			m_module->getLlvmModule()->getFunction(function->getLlvmFunctionName() >> toLlvm) :
			function->getLlvmFunction();
}

inline
llvm::GlobalVariable*
Jit::getLlvmGlobalVariable(Variable* variable) {
	return !variable->getLlvmGlobalVariableName().isEmpty() ?
		m_module->getLlvmModule()->getGlobalVariable(variable->getLlvmGlobalVariableName() >> toLlvm) :
		variable->getLlvmGlobalVariable();
}

//..............................................................................

inline
void
CodeAssistMgr::prepareQualifiedNameFallback(
	const QualifiedName& namePrefix,
	const Token& token
) {
	m_fallbackMode = FallbackMode_QualifiedName;
	m_fallbackContext.captureContext(m_module);
	m_fallbackNamePrefix.copy(namePrefix);
	m_fallbackToken = token;
}

inline
void
CodeAssistMgr::prepareExpressionFallback(const sl::List<Token>& expression) {
	ASSERT(!expression.isEmpty());
	m_fallbackMode = FallbackMode_Expression;
	m_fallbackContext.captureContext(m_module);
	cloneTokenList(&m_fallbackExpression, expression);
}

inline
void
CodeAssistMgr::prepareIdentifierFallback(const Token& token) {
	if (m_fallbackMode <= FallbackMode_Identifier) { // only if no better fallbacks
		m_fallbackMode = FallbackMode_Identifier;
		m_fallbackContext.captureContext(m_module);
		m_fallbackToken = token;
	}
}

inline
void
CodeAssistMgr::prepareNamespaceFallback() {
	if (m_fallbackMode <= FallbackMode_Namespace) { // only if no better fallbacks
		m_fallbackMode = FallbackMode_Namespace;
		m_fallbackContext.captureContext(m_module);
	}
}

//..............................................................................

inline
bool
OperatorMgr::checkAccess(
	ModuleItemDecl* decl,
	Namespace* viaNamespace
) {
	ASSERT(viaNamespace);

	if (!m_module->hasAccessChecks() || decl->getAccessKind() == AccessKind_Public)
		return true;

	Namespace* parentNamespace = decl->getParentNamespace();
	if (m_module->m_namespaceMgr.getAccessKind(parentNamespace) == AccessKind_Protected)
		return true;

	if (viaNamespace != parentNamespace &&
		m_module->m_namespaceMgr.getAccessKind(viaNamespace) == AccessKind_Protected
	)
		return true;

	return err::fail("'%s' is protected", decl->getDeclItem()->getItemName().sz());
}

inline
bool
OperatorMgr::getField(
	const Value& opValue,
	Type* type,
	Field* field,
	Value* resultValue
) {
	return getField(opValue, type, field, NULL, m_module->m_namespaceMgr.getCurrentNamespace(), resultValue);
}

inline
bool
OperatorMgr::getField(
	const Value& opValue,
	Field* field,
	Value* resultValue
) {
	return getField(opValue, field, NULL, m_module->m_namespaceMgr.getCurrentNamespace(), resultValue);
}

inline
bool
OperatorMgr::getClassField(
	const Value& opValue,
	ClassType* classType,
	Field* field,
	Value* resultValue
) {
	return getClassField(opValue, classType, field, NULL, m_module->m_namespaceMgr.getCurrentNamespace(), resultValue);
}

//..............................................................................

inline
void
ControlFlowMgr::enterReactiveExpression() {
	if (!isReactor())
		return;

	m_reactorBody->m_reactionBlock = m_currentBlock;
	m_reactorBody->m_reactionBindingCount = 0;

	if (m_module->hasCodeGen() && !m_currentBlock->getLlvmBlock()->empty())
		m_reactorBody->m_llvmReactionInst = &m_currentBlock->getLlvmBlock()->back();
}

//..............................................................................

inline
const Value&
ConstMgr::saveValue(const Value& value) {
	ASSERT(m_module->getCompileState() < ModuleCompileState_Compiled);
	sl::BoxIterator<Value> it = m_valueList.insertTail(value);
	return *it;
}

//..............................................................................

inline
void
LlvmIrBuilder::addTypedAttribute(
	llvm::Function* llvmFunction,
	unsigned i,
	llvm::Attribute::AttrKind attrKind,
	Type* type
) {
#if (LLVM_VERSION_MAJOR < 9)
	llvmFunction->addAttribute(i, attrKind);
#elif (LLVM_VERSION_MAJOR < 14)
	llvm::Attribute llvmAttr = llvm::Attribute::get(*m_module->getLlvmContext(), attrKind, type->getLlvmType());
	llvmFunction->addAttribute(i, llvmAttr);
#else
	llvm::Attribute llvmAttr = llvm::Attribute::get(*m_module->getLlvmContext(), attrKind, type->getLlvmType());
	llvmFunction->addAttributeAtIndex(i, llvmAttr);
#endif
}

inline
void
LlvmIrBuilder::addTypedAttribute(
	llvm::CallInst* llvmCallInst,
	unsigned i,
	llvm::Attribute::AttrKind attrKind,
	Type* type
) {
#if (LLVM_VERSION_MAJOR < 9)
	llvmCallInst->addAttribute(i, attrKind);
#elif (LLVM_VERSION_MAJOR < 14)
	llvm::Attribute llvmAttr = llvm::Attribute::get(*m_module->getLlvmContext(), attrKind, type->getLlvmType());
	llvmCallInst->addAttribute(i, llvmAttr);
#else
	llvm::Attribute llvmAttr = llvm::Attribute::get(*m_module->getLlvmContext(), attrKind, type->getLlvmType());
	llvmCallInst->addAttributeAtIndex(i, llvmAttr);
#endif
}

//..............................................................................

inline
ConstBool
Value::getConstBool() const {
	return m_type->getModule()->m_operatorMgr.getConstBool(*this);
}

inline
void
Value::setVoid(Module* module) {
	clear();
	m_valueKind = ValueKind_Void;
	m_type = module->m_typeMgr.getPrimitiveType(TypeKind_Void);
}

inline
void
Value::setNull(Module* module) {
	clear();
	m_valueKind = ValueKind_Null;
	m_type = module->m_typeMgr.getPrimitiveType(TypeKind_Void);
}

inline
void
Value::setType(Type* type) {
	ASSERT(isValidValueType(type));
	clear();
	m_valueKind = type->getTypeKind() != TypeKind_Void ? ValueKind_Type : ValueKind_Void;
	m_type = type;
}

inline
void
Value::setNamespace(
	Namespace* nspace,
	Module* module
) {
	clear();
	m_valueKind = ValueKind_Namespace;
	m_namespace = nspace;
	m_type = module->m_typeMgr.getPrimitiveType(TypeKind_Void);
}

inline
void
Value::setTemplate(Template* templ) {
	setTemplate(templ, templ->getParentNamespace());
}

inline
void
Value::setTemplate(
	Template* templ,
	Namespace* viaNamespace
) {
	clear();
	m_valueKind = ValueKind_Template;
	m_template = templ;
	m_type = templ->getModule()->m_typeMgr.getPrimitiveType(TypeKind_Void);
	setViaNamespace(viaNamespace);
}

inline
bool
Value::trySetVariable(Variable* variable) {
	return trySetVariable(variable, variable->getModule()->m_namespaceMgr.getCurrentNamespace());
}

inline
bool
Value::trySetFunction(
	Function* function,
	Type* objectType
) {
	return trySetFunction(function, objectType, function->getModule()->m_namespaceMgr.getCurrentNamespace());
}

inline
bool
Value::trySetFunction(
	Function* function,
	Type* objectType,
	Namespace* viaNamespace
) {
	bool result = function->getType()->ensureLayout(); // folding needs the dual flags
	if (!result)
		return false;

	FunctionType* type = function->getModule()->m_operatorMgr.getFoldedTypeIfDual(
		function->getType(),
		objectType,
		function,
		viaNamespace
	);

	result = type->ensureLayout();
	if (!result)
		return false;

	setFunction(function, type);
	return true;
}

inline
bool
Value::trySetFunctionOverload(FunctionOverload* functionOverload) {
	return trySetFunctionOverload(functionOverload, functionOverload->getParentNamespace());
}

inline
bool
Value::trySetProperty(
	Property* prop,
	Type* objectType
) {
	return trySetProperty(prop, objectType, prop->getModule()->m_namespaceMgr.getCurrentNamespace());
}

inline
bool
Value::trySetProperty(
	Property* prop,
	Type* objectType,
	Namespace* viaNamespace
) {
	bool result = prop->getType()->ensureLayout(); // folding needs the dual flags
	if (!result)
		return false;

	OperatorMgr* operatorMgr = &prop->getModule()->m_operatorMgr;
	PropertyType* type = operatorMgr->getFoldedTypeIfDual(
		prop->getType(),
		objectType,
		prop,
		viaNamespace
	);

	result = type->ensureLayout();
	if (!result)
		return false;

	bool isConst = // a readonly property is const for outsiders
		(prop->getFlags() & PropertyFlag_ReadOnly) &&
		operatorMgr->getMemberAccessKind(prop, viaNamespace) == AccessKind_Public;

	setProperty(prop, type, isConst ? ConstKind_Const : ConstKind_None);
	return true;
}

inline
void
Value::setOverloadableFunction(
	OverloadableFunction function,
	const FunctionTypeOverload& typeOverload
) {
	if (function->getItemKind() == ModuleItemKind_Function) {
		setFunction(function.getFunction(), typeOverload.getOverload(0));
		return;
	}

	setFunctionOverload(function.getFunctionOverload());
}

inline
void
Value::setField(
	Field* field,
	size_t baseOffset
) {
	clear();
	m_valueKind = ValueKind_Field;
	m_field = field;
	m_type = field->getModule()->m_typeMgr.getPrimitiveType(TypeKind_Void);
	m_data.createBuffer(sizeof(size_t));
	*(size_t*)m_data.p() = baseOffset + field->getOffset();
}

inline
void
Value::setLlvmValue(
	llvm::Value* llvmValue,
	Type* type,
	ValueKind valueKind
) {
	ASSERT(isValidValueType(type));
	clear();
	m_valueKind = valueKind;
	m_type = type;
	m_llvmValue = llvmValue;
}

inline
void
Value::setLeanDataPtrValidator(LeanDataPtrValidator* validator) {
	ASSERT(isDataPtrType(m_type, DataPtrKind_Lean));
	m_leanDataPtrValidator = validator;
}

inline
void
Value::setLeanDataPtrValidator(const Value& originValue) {
	ASSERT(isDataPtrType(m_type, DataPtrKind_Lean));

	if (originValue.m_leanDataPtrValidator)
		m_leanDataPtrValidator = originValue.m_leanDataPtrValidator;
	else if (originValue.m_valueKind == ValueKind_Variable)
		m_leanDataPtrValidator = originValue.m_variable->getLeanDataPtrValidator();
	else {
		m_leanDataPtrValidator = AXL_RC_NEW(LeanDataPtrValidator);
		m_leanDataPtrValidator->m_originValue = originValue;
	}
}

inline
void
Value::setLeanDataPtrValidator(
	const Value& originValue,
	const Value& rangeBeginValue,
	size_t rangeLength
) {
	ASSERT(isDataPtrType(m_type, DataPtrKind_Lean));

	rc::Ptr<LeanDataPtrValidator> validator = AXL_RC_NEW(LeanDataPtrValidator);
	validator->m_originValue = originValue;
	validator->m_rangeBeginValue = rangeBeginValue;
	validator->m_rangeLength = rangeLength;
	m_leanDataPtrValidator = validator;
}

//..............................................................................

inline
Type*
getSimpleType(
	TypeKind typeKind,
	Module* module
) {
	return module->m_typeMgr.getPrimitiveType(typeKind);
}

inline
Type*
getSimpleType(
	StdType stdType,
	Module* module
) {
	return module->m_typeMgr.getStdType(stdType);
}

inline
bool
isImplicitCast(
	Type* srcType,
	Type* dstType
) {
	Module* module = srcType->getModule();
	CastKind castKind = module->m_operatorMgr.getCastKind(srcType, dstType);
	return castKind >= CastKind_Implicit;
}

//..............................................................................

} // namespace ct
} // namespace jnc
