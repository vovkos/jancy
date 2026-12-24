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
#include "jnc_ct_Property.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_ParseContext.h"

namespace jnc {
namespace ct {

//..............................................................................

bool
Property::create(PropertyType* type) {
	bool result;

	uint_t getterFlags = 0;
	uint_t setterFlags = 0;

	if (m_flags & ModuleItemFlag_User) {
		if (!(m_flags & PropertyFlag_AutoGet))
			getterFlags |= ModuleItemFlag_User;

		if (!(m_flags & PropertyFlag_AutoSet))
			setterFlags |= ModuleItemFlag_User;
	}

	if (type->getFlags() & PropertyTypeFlag_Bindable) {
		result = createOnChanged();
		if (!result)
			return false;
	}

	FunctionType* getterType = type->getGetterType();

	if (m_flags & PropertyFlag_AutoGet) {
		result = createAutoGetValue(getterType->getReturnType());
		if (!result)
			return false;
	} else {
		Function* getter = createAccessor(FunctionKind_Getter, getterType);
		getter->m_flags |= getterFlags;

		if (m_parentType)
			getter->m_thisArgTypeFlags = ConstKind_Const;

		result = addMethod(getter);
		if (!result)
			return false;
	}

	FunctionTypeOverload* setterTypeOverload = type->getSetterType();

	if (m_flags & PropertyFlag_AutoSet) {
		Function* setter = m_module->m_functionMgr.createFunction<AutoSetter>(*setterTypeOverload);
		setter->m_functionKind = FunctionKind_Setter;
		setter->m_storageKind = getAccessorStorageKind();
		setter->m_flags |= setterFlags;

		result = addMethod(setter);
		if (!result)
			return false;
	} else {
		size_t setterTypeOverloadCount = setterTypeOverload->getOverloadCount();
		for (size_t i = 0; i < setterTypeOverloadCount; i++) {
			FunctionType* setterType = setterTypeOverload->getOverload(i);
			Function* setter = createAccessor(FunctionKind_Setter, setterType);
			setter->m_flags |= setterFlags;

			result = addMethod(setter);
			if (!result)
				return false;
		}
	}

	m_type = m_parentType ? m_parentType->getMemberPropertyType(type) : type;
	return true;
}

bool
Property::setOnChanged(
	ModuleItem* item,
	bool isForced
) {
	if (m_onChanged && !isForced)
		return err::fail(
			"'%s' already has bindable event '%s'",
			getItemName().sz(),
			m_onChanged->getItemName().sz()
		);

	m_onChanged = item;
	m_flags |= PropertyFlag_Bindable;

	if (item->getItemKind() == ModuleItemKind_Alias)
		return true; // will be fixed up later

	Type* type = item->getItemType();
	if (!type)
		return err::fail("invalid bindable item");

	FunctionType* binderType = (FunctionType*)m_module->m_typeMgr.getStdType(StdType_Binder);
	Function* binder = createAccessor(FunctionKind_Binder, binderType);

	if (m_parentType)
		binder->m_thisArgTypeFlags = ConstKind_Const;

	return addMethod(binder);
}

bool
Property::createOnChanged() {
	const sl::StringRef name = "m_onChanged";

	Type* type = m_module->m_typeMgr.getStdType(StdType_SimpleMulticast);

	if (m_parentType && m_storageKind != StorageKind_Reactor) {
		Field* field = createField(name, type);
		return
			field != NULL &&
			setOnChanged(field);
	} else {
		ASSERT(m_storageKind == StorageKind_Static || m_storageKind == StorageKind_Reactor);

		Variable* variable = m_module->m_variableMgr.createVariable(m_storageKind, name, type);
		variable->m_parentNamespace = this;
		m_staticVariableArray.append(variable);

		return
			addItem(variable) &&
			setOnChanged(variable);
	}
}

bool
Property::setAutoGetValue(
	ModuleItem* item,
	bool isForced
) {
	if (m_autoGetValue && !isForced)
		return err::fail(
			"'%s' already has autoget '%s'",
			getItemName().sz(),
			m_autoGetValue->getItemName().sz()
		);

	m_autoGetValue = item;
	m_flags |= PropertyFlag_AutoGet;

	if (item->getItemKind() == ModuleItemKind_Alias)
		return true; // will be fixed up later

	Type* type = item->getItemType();
	if (!type)
		return err::fail("invalid autoget item");

	FunctionType* getterType = m_module->m_typeMgr.getFunctionType(type, NULL, 0);

	if (m_getter) {
		if (!m_getter->getType()->getReturnType()->isEqual(type))
			return err::fail("'autoget %s' does not match property declaration", type->getTypeString().sz());

		return true;
	}

	Function* getter = m_module->m_functionMgr.createFunction<AutoGetter>(getterType);
	getter->m_storageKind = getAccessorStorageKind();

	if (m_parentType)
		getter->m_thisArgTypeFlags = ConstKind_Const;

	return addMethod(getter);
}

bool
Property::createAutoGetValue(
	Type* type,
	uint_t ptrTypeFlags
) {
	const sl::StringRef name = "m_value";

	if (m_parentType && m_storageKind != StorageKind_Reactor) {
		Field* field = createField(name, type, 0, ptrTypeFlags);
		return
			field != NULL &&
			setAutoGetValue(field);
	} else {
		ASSERT(m_storageKind == StorageKind_Static || m_storageKind == StorageKind_Reactor);

		Variable* variable = m_module->m_variableMgr.createVariable(
			m_storageKind,
			name,
			type,
			ptrTypeFlags
		);

		variable->m_parentNamespace = this;
		m_staticVariableArray.append(variable);

		return
			addItem(variable) &&
			setAutoGetValue(variable);
	}
}

Field*
Property::createFieldImpl(
	const sl::StringRef& name,
	Type* type,
	size_t bitCount,
	uint_t ptrTypeFlags,
	sl::List<Token>* constructor,
	sl::List<Token>* initializer
) {
	ASSERT(m_parentType);

	if (isTemplateMember())
		return err::fail<Field*>(NULL, "non-static template property cannot have field members");

	if (!(m_parentType->getTypeKindFlags() & TypeKindFlag_Derivable))
		return err::fail<Field*>(NULL, "'%s' cannot have field members", m_parentType->getTypeString().sz());

	DerivableType* parentType = (DerivableType*)m_parentType;

	bool result;

	// don't add field to parent namespace

	Field* field = parentType->createField("!", type, bitCount, ptrTypeFlags, constructor, initializer);
	if (!field)
		return NULL;

	// re-parent

	field->m_parentNamespace = this;
	field->m_name = name;

	if (!name.isEmpty()) {
		result = addItem(field);
		if (!result)
			return NULL;
	}

	m_fieldArray.append(field);
	return field;
}

Function*
Property::createAccessor(
	FunctionKind functionKind,
	FunctionType* type
) {
	Function* function = functionKind == FunctionKind_Binder ?
		m_module->m_functionMgr.createFunction<Binder>(functionKind, type) :
		m_module->m_functionMgr.createFunction(functionKind, type);

	function->m_storageKind = getAccessorStorageKind();
	return function;
}

bool
Property::addMethod(Function* function) {
	bool result;

	StorageKind storageKind = function->getStorageKind();
	FunctionKind functionKind = function->getFunctionKind();
	uint_t functionKindFlags = getFunctionKindFlags(functionKind);
	uint_t thisArgTypeFlags = function->m_thisArgTypeFlags;
	bool hasArgs = !function->getType()->getArgArray().isEmpty();

	if (m_parentType) {
		switch (storageKind) {
		case StorageKind_Static:
			if (thisArgTypeFlags)
				return err::fail("static method cannot be '%s'", getPtrTypeFlagString(thisArgTypeFlags).sz());

			break;

		case StorageKind_Undefined:
			function->m_storageKind = StorageKind_Member;
			// and fall through

		case StorageKind_Member:
			function->convertToMemberMethod(m_parentType);
			break;

		case StorageKind_Abstract:
		case StorageKind_Virtual:
		case StorageKind_Override:
			if (m_parentType->getTypeKind() != TypeKind_Class)
				return err::fail("virtual method cannot be added to '%s'", m_parentType->getTypeString().sz());

			if (!function->isAccessor())
				((ClassType*)m_parentType)->m_virtualMethodArray.append(function); // otherwise we are already on VirtualPropertyArray

			function->convertToMemberMethod(m_parentType);
			break;

		default:
			return err::fail("invalid storage specifier '%s' for method member", getStorageKindString(storageKind));
		}
	} else {
		switch (storageKind) {
		case StorageKind_Undefined:
			function->m_storageKind = StorageKind_Static;
			// and fall through

		case StorageKind_Static:
			break;

		case StorageKind_Reactor:
			return err::fail("in-reactor properties not implemented yet");

		default:
			return err::fail("invalid storage specifier '%s' for static property member", getStorageKindString(storageKind));
		}

		if (thisArgTypeFlags)
			return err::fail("global property methods cannot be '%s'", getPtrTypeFlagString(thisArgTypeFlags).sz());

	}

	function->m_parentNamespace = this;
	function->m_property = this;
	function->m_extensionNamespace = m_extensionNamespace;

	Function** targetFunction = NULL;
	OverloadableFunction* targetOverloadableFunction = NULL;

	switch (functionKind) {
	case FunctionKind_Constructor:
	case FunctionKind_StaticConstructor:
	case FunctionKind_Destructor:
		if (isTemplateMember()) // the layout of the parent type is already final
			return err::fail("non-static template property cannot have constructors or destructors");
	}

	switch (functionKind) {
	case FunctionKind_Constructor:
		if (hasArgs)
			return err::fail("property constructor cannot have arguments");

		if (storageKind != StorageKind_Static) {
			targetOverloadableFunction = &m_constructor;
			break;
		}

		functionKind = FunctionKind_StaticConstructor;
		function->m_functionKind = FunctionKind_StaticConstructor;

		// and fall through

	case FunctionKind_StaticConstructor:
		targetFunction = &m_staticConstructor;
		break;

	case FunctionKind_Destructor:
		targetFunction = &m_destructor;
		break;

	case FunctionKind_Getter:
		targetFunction = &m_getter;
		break;

	case FunctionKind_Setter:
		if (m_flags & PropertyFlag_Const)
			return err::fail("const property '%s' cannot have setters", getItemName().sz());

		targetOverloadableFunction = &m_setter;
		break;

	case FunctionKind_Binder:
		targetFunction = &m_binder;
		break;

	case FunctionKind_Normal:
		return addFunction(function) != -1;

	default:
		return err::fail(
			"invalid %s in '%s'",
			getFunctionKindString(functionKind),
			getItemName().sz()
		);
	}

	return addUnnamedMethod(function, targetFunction, targetOverloadableFunction);
}

bool
Property::addProperty(Property* prop) {
	ASSERT(prop->isNamed());
	bool result = addItem(prop);
	if (!result)
		return false;

	prop->m_parentNamespace = this;

	StorageKind storageKind = prop->getStorageKind();
	if (!m_parentType) {
		switch (storageKind) {
		case StorageKind_Undefined:
			prop->m_storageKind = StorageKind_Static;
			// and fall through

		case StorageKind_Static:
			return true;

		default:
			return err::fail("invalid storage specifier '%s' for member of global property", getStorageKindString(storageKind));
		}
	}

	switch (storageKind) {
	case StorageKind_Static:
		break;

	case StorageKind_Undefined:
		prop->m_storageKind = StorageKind_Member;
		// and fall through

	case StorageKind_Member:
		prop->m_parentType = m_parentType;
		break;

	case StorageKind_Abstract:
	case StorageKind_Virtual:
	case StorageKind_Override:
		if (m_parentType->getTypeKind() != TypeKind_Class)
			return err::fail(
				"'%s' property cannot be part of '%s'",
				getStorageKindString(storageKind),
				m_parentType->getTypeString().sz()
			);

		((ClassType*)m_parentType)->m_virtualPropertyArray.append(prop);
		prop->m_parentType = m_parentType;
		break;

	default:
		return err::fail("invalid storage specifier '%s' for property member", getStorageKindString(storageKind));
	}

	return true;
}

bool
Property::finalize() {
	if (m_flags & PropertyFlag_Finalized)
		return true; // already

	ASSERT(m_storageKind);

	bool result;

	// resolve aliases

	if (m_autoGetValue && m_autoGetValue->getItemKind() == ModuleItemKind_Alias) {
		Alias* alias = (Alias*)m_autoGetValue;
		result = alias->ensureResolved() && setAutoGetValue(alias->getTargetItem(), true);
		if (!result)
			return false;

		ASSERT(m_autoGetValue->getItemKind() != ModuleItemKind_Alias);
	}

	if (m_onChanged && m_onChanged->getItemKind() == ModuleItemKind_Alias) {
		Alias* alias = (Alias*)m_onChanged;
		result = alias->ensureResolved() && setOnChanged(alias->getTargetItem(), true);
		if (!result)
			return false;

		ASSERT(m_onChanged->getItemKind() != ModuleItemKind_Alias);
	}

	if (!m_getter)
		return err::fail("incomplete property: no 'get' method or 'autoget' field");

	if (!m_type && !createType())
		return false;

	// scan members for constructors

	scanStaticVariables();
	scanPropertyCtorDtors();

	size_t count = m_fieldArray.getCount();
	for (size_t i = 0; i < count; i++) {
		Field* field = m_fieldArray[i];
		result = field->m_type->ensureLayout();
		if (!result)
			return false;

		if (isConstructibleType(field->m_type)) {
			m_fieldInitializeArray.append(field);
			m_constructorThinThisFlag &= ((DerivableType*)field->m_type)->getConstructorThinThisFlag();
		} else if (!field->m_initializer.isEmpty())
			m_fieldInitializeArray.append(field);
	}

	if (isTemplateMember() && (
		!m_staticVariablePrimeArray.isEmpty() ||
		!m_staticVariableInitializeArray.isEmpty() ||
		!m_propertyStaticConstructArray.isEmpty()
	))
		return err::fail("non-static template property cannot have static variables that need construction");

	// create default constructors/destructors

	if (!m_staticConstructor &&
		(!m_staticVariableInitializeArray.isEmpty() ||
		!m_propertyStaticConstructArray.isEmpty())
	)
		createDefaultMethod<DefaultStaticConstructor>();

	if (m_parentType &&
		!m_constructor &&
		(!m_fieldInitializeArray.isEmpty() ||
		!m_propertyConstructArray.isEmpty())
	)
		createDefaultMethod<DefaultConstructor>(m_parentType->getTypeKind() != TypeKind_Class ? m_constructorThinThisFlag : 0);

	if (!m_destructor && !m_propertyDestructArray.isEmpty())
		createDefaultMethod<DefaultDestructor>();

	if (!m_parentType) {
		m_module->m_variableMgr.appendGlobalVariablePrimeArray(m_staticVariablePrimeArray);

		if (m_staticConstructor)
			m_module->m_functionMgr.addGlobalCtorDtor(GlobalCtorDtorKind_Constructor, m_staticConstructor);

		if (m_destructor)
			m_module->m_functionMgr.addGlobalCtorDtor(GlobalCtorDtorKind_Destructor, m_destructor);
	}

	m_flags |= PropertyFlag_Finalized;
	return true;
}

bool
Property::deepRequire() {
	bool result = ModuleItemWithNamespace<>::deepRequire();
	if (!result)
		return false;

	requireIfCanCompile(m_staticConstructor);
	requireIfCanCompile(m_constructor);
	requireIfCanCompile(m_destructor);
	requireIfCanCompile(m_getter);
	requireIfCanCompile(m_setter);
	requireIfCanCompile(m_binder);
	return true;
}

PropertyType*
Property::createType() {
	ASSERT(!m_type);

	uint_t typeFlags = 0;
	if (m_onChanged)
		typeFlags |= PropertyTypeFlag_Bindable;

	if (!m_setter)
		m_type = m_module->m_typeMgr.getPropertyType(
			m_getter->getType(),
			NULL,
			typeFlags
		);
	else if (m_setter->getItemKind() == ModuleItemKind_Function)
		m_type = m_module->m_typeMgr.getPropertyType(
			m_getter->getType(),
			m_setter.getFunction()->getType(),
			typeFlags
		);
	else
		m_type = m_module->m_typeMgr.getPropertyType(
			m_getter->getType(),
			m_setter.getFunctionOverload()->getTypeOverload(),
			typeFlags
		);

	if (m_setter) {
		bool result = checkPropertyAccessorTypes(
			m_getter->getType(),
			m_setter->getItemKind() == ModuleItemKind_FunctionOverload ?
				m_setter.getFunctionOverload()->getTypeOverload() :
				m_setter.getFunction()->getType()
		);

		if (!result)
			return NULL;
	}

	return m_type;
}

bool
Property::prepareVtable() {
	bool result;

	size_t setterCount =
		!m_setter ? 0 :
		m_setter->getItemKind() == ModuleItemKind_Function ? 1 :
		m_setter.getFunctionOverload()->getOverloadCount();

	m_vtable.reserve(2 + setterCount);

	if (m_binder) {
		result = appendVtableMethod(m_binder);
		if (!result)
			return false;
	}

	result = appendVtableMethod(m_getter);
	if (!result)
		return false;

	if (!m_setter)
		return true;

	if (m_setter->getItemKind() == ModuleItemKind_Function)
		return appendVtableMethod(m_setter.getFunction());

	FunctionOverload* setter = m_setter.getFunctionOverload();
	for (size_t i = 0; i < setterCount; i++) {
		result = appendVtableMethod(setter->getOverload(i));
		if (!result)
			return false;
	}

	return true;
}

bool
Property::createVtableVariable() {
	bool result = ensureVtable();
	if (!result)
		return false;

	size_t count = m_vtable.getCount();

	sl::SmallArray<llvm::Constant*> llvmVtable;
	llvmVtable.setCount(count);


	for (size_t i = 0; i < count; i++) {
		Function* function = m_vtable[i];
		ASSERT(function->getStorageKind() != StorageKind_Abstract); // virtual property (we shouldn't request vtable variable)
		llvmVtable[i] = function->getLlvmFunction();
	}

	StructType* vtableStructType = m_type->getVtableStructType();

	llvm::Constant* llvmVtableConst = llvm::ConstantStruct::get(
		(llvm::StructType*)vtableStructType->getLlvmType(),
		llvm::ArrayRef<llvm::Constant*>(llvmVtable, count)
	);

	m_vtableVariable = m_module->m_variableMgr.createSimpleStaticVariable(
		getLinkId() + "!m_vtable",
		vtableStructType,
		Value(llvmVtableConst, vtableStructType)
	);

	return true;
}

Value
Property::getAutoAccessorPropertyValue() {
	if (!isMember())
		return this;

	Value thisValue = m_module->m_functionMgr.getThisValue();
	Value propertyValue = this;
	Closure* closure = propertyValue.createClosure();
	closure->insertThisArgValue(thisValue);
	return propertyValue;
}

bool
Property::generateDocumentation(
	const sl::StringRef& outputDir,
	sl::String* itemXml,
	sl::String* indexXml
) {
	bool result = m_type->ensureNoImports();
	if (!result)
		return false;

	dox::Block* doxyBlock = m_module->m_doxyHost.getItemBlock(this);

	itemXml->format("<memberdef kind='property' id='%s'", doxyBlock->getRefId ().sz());

	if (m_accessKind != AccessKind_Public)
		itemXml->appendFormat(" prot='%s'", getAccessKindString(m_accessKind));

	if (m_storageKind == StorageKind_Static)
		itemXml->append(" static='yes'");

	if (isVirtual())
		itemXml->appendFormat(" virt='%s'", getStorageKindString(m_storageKind));

	itemXml->appendFormat(">\n<name>%s</name>\n", m_name.sz());
	itemXml->append(m_type->getDoxyTypeString());

	sl::String modifierString; // type modifiers are already encoded in <type>

	if (m_flags & PropertyFlag_AutoGet)
		modifierString.append(" autoget");

	if (m_flags & PropertyFlag_AutoSet)
		modifierString.append(" autoset");

	if (!modifierString.isEmpty())
		itemXml->appendFormat("<modifiers>%s</modifiers>\n", modifierString.getTrimmedString().sz());

	itemXml->append(doxyBlock->getImportString());
	itemXml->append(doxyBlock->getDescriptionString());
	itemXml->append(getDoxyLocationString());
	itemXml->append("</memberdef>\n");

	return true;
}

bool
Property::compileDefaultStaticConstructor(Function* function) {
	ASSERT(function == m_staticConstructor);

	ParseContext parseContext(ParseContextKind_Body, m_module, *this);
	m_module->m_functionMgr.internalPrologue(function);

	primeStaticVariables();

	return
		initializeStaticVariables() &&
		callPropertyStaticConstructors() &&
		(m_module->m_functionMgr.internalEpilogue(), true);
}

bool
Property::compileDefaultConstructor(Function* function) {
	ParseContext parseContext(ParseContextKind_Body, m_module, *this);

	Value thisValue;
	m_module->m_functionMgr.internalPrologue(function, &thisValue, 1);

	// don't call static constructor here -- as to avoid unnecessary nested once-stmt

	return
		initializeFields(thisValue) &&
		callPropertyConstructors(thisValue) &&
		(m_module->m_functionMgr.internalEpilogue(), true);
}

bool
Property::compileDefaultDestructor(Function* function) {
	ASSERT(function == m_destructor);

	bool result;

	Value argValue;
	m_module->m_functionMgr.internalPrologue(function, &argValue, 1);

	result = callPropertyDestructors(argValue);
	if (!result)
		return false;

	m_module->m_functionMgr.internalEpilogue();
	return true;
}

bool
Property::compileAutoGetter(Function* function) {
	ASSERT(function == m_getter);

	bool result;

	m_module->m_functionMgr.internalPrologue(function);

	Value autoGetValue;
	result =
		m_module->m_operatorMgr.getPropertyAutoGetValue(getAutoAccessorPropertyValue(), &autoGetValue) &&
		m_module->m_controlFlowMgr.ret(autoGetValue);

	if (!result)
		return false;

	m_module->m_functionMgr.internalEpilogue();
	return true;
}

bool
Property::compileAutoSetter(Function* function) {
	ASSERT(m_type->getFlags() & PropertyTypeFlag_Bindable);

	bool result;

	Value srcValue;
	if (isMember()) {
		Value argValueArray[2];
		m_module->m_functionMgr.internalPrologue(function, argValueArray, 2);
		srcValue = argValueArray[1];
	} else {
		m_module->m_functionMgr.internalPrologue(function, &srcValue, 1);
	}

	BasicBlock* assignBlock = m_module->m_controlFlowMgr.createBlock("assign_block");
	BasicBlock* returnBlock = m_module->m_controlFlowMgr.createBlock("return_block");

	Value autoGetValue;
	Value cmpValue;

	result =
		m_module->m_operatorMgr.getPropertyAutoGetValue(getAutoAccessorPropertyValue(), &autoGetValue) &&
		m_module->m_operatorMgr.binaryOperator(BinOpKind_Ne, autoGetValue, srcValue, &cmpValue) &&
		m_module->m_controlFlowMgr.conditionalJump(cmpValue, assignBlock, returnBlock) &&
		m_module->m_operatorMgr.storeDataRef(autoGetValue, srcValue) &&
		m_module->m_functionMgr.fireOnChanged();

	if (!result)
		return false;

	m_module->m_controlFlowMgr.follow(returnBlock);
	m_module->m_functionMgr.internalEpilogue();
	return true;
}

bool
Property::compileBinder(Function* function) {
	ASSERT(function == m_binder);

	bool result;

	m_module->m_functionMgr.internalPrologue(function);

	Value onChangedValue;
	result =
		m_module->m_operatorMgr.getPropertyOnChanged(getAutoAccessorPropertyValue(), &onChangedValue) &&
		m_module->m_controlFlowMgr.ret(onChangedValue);

	if (!result)
		return false;

	m_module->m_functionMgr.internalEpilogue();
	return true;
}

bool
Property::isTemplateMember() {
	if (!m_parentType)
		return false;

	Property* prop = this;
	while (!prop->m_templateInstance) { // could be nested in a template property
		Namespace* nspace = prop->m_parentNamespace;
		if (nspace->getNamespaceKind() != NamespaceKind_Property)
			return false;

		prop = static_cast<Property*>(nspace);
	}

	return true;
}

sl::StringRef
Property::createLinkId() {
	if (!m_templateInstance)
		return createLinkIdImpl(m_module);

	sl::String linkId = createLinkIdImpl(m_module);
	m_templateInstance->appendArgLinkId(&linkId);
	return linkId;
}

sl::StringRef
Property::createItemString(size_t index) {
	if (index == ModuleItemStringKind_QualifiedName && m_templateInstance) {
		sl::String string = createQualifiedNameImpl();
		m_templateInstance->appendArgString(&string);
		return string;
	}

	if (index != ModuleItemStringKind_Synopsis || !isMember())
		return createItemStringImpl(index, this, m_type, 0);

	m_type->ensureNoImports();

	sl::String synopsis = m_type->getReturnType()->getTypeStringPrefix();
	sl::StringRef typeModifierString = m_type->getShortType()->getTypeModifierString();
	if (!typeModifierString.isEmpty()) {
		synopsis.appendCu(' ');
		synopsis += typeModifierString;
	}

	synopsis += " property ";
	synopsis += getItemName();
	synopsis += m_type->getShortType()->getTypeStringSuffix();
	synopsis += m_type->getReturnType()->getTypeStringSuffix();
	return synopsis;
}

//..............................................................................

} // namespace ct
} // namespace jnc
