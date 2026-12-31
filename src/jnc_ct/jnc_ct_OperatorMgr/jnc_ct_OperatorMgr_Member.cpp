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
#include "jnc_ct_OperatorMgr.h"
#include "jnc_ct_ReactorClassType.h"
#include "jnc_ct_UnionType.h"
#include "jnc_ct_DynamicLibNamespace.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

Namespace*
OperatorMgr::getValueNamespace(const Value& rawOpValue) {
	if (rawOpValue.getValueKind() == ValueKind_Namespace)
		return rawOpValue.getNamespace();

	Value opValue;
	prepareOperandType(rawOpValue, &opValue, OpFlag_KeepEnum);

	Type* type = opValue.getType();
	TypeKind typeKind = type->getTypeKind();
	switch (typeKind) {
	case TypeKind_DataPtr:
	case TypeKind_DataRef:
		do {
			type = ((DataPtrType*)type)->getTargetType();
		} while (type->getTypeKindFlags() & TypeKindFlag_DataPtr);
		break;

	case TypeKind_ClassPtr:
	case TypeKind_ClassRef:
		type = ((ClassPtrType*)type)->getTargetType();
		break;
	}

	return
		(type->getTypeKindFlags() & TypeKindFlag_Named) ? (NamedType*)type :
		type->getTypeKind() == TypeKind_String ? (StructType*)m_module->m_typeMgr.getStdType(StdType_StringStruct) :
		NULL;
}

bool
OperatorMgr::memberOperator(
	const Value& rawOpValue,
	const sl::StringRef& name,
	Value* resultValue
) {
	bool result;
	Namespace* nspace;
	Field* field;

	ValueKind valueKind = rawOpValue.getValueKind();
	switch (valueKind) {
	case ValueKind_Namespace:
		nspace = rawOpValue.getNamespace();
		return nspace->getNamespaceKind() == NamespaceKind_DynamicLib ?
			getLibraryMember(static_cast<DynamicLibNamespace*>(nspace), rawOpValue.getClosure(), name, resultValue) :
			getNamespaceMember(nspace, name, 0, resultValue);

	case ValueKind_Field:
		field = rawOpValue.getField();
		result = field->getType()->ensureLayout();
		if (!result)
			return false;

		if (!(field->getType()->getTypeKindFlags() & TypeKindFlag_Named))
			return err::fail("member operator cannot be applied to '%s'", field->getType()->getTypeString().sz());

		nspace = (NamedType*)field->getType();
		return getNamespaceMember(nspace, name, rawOpValue.getFieldOffset(), resultValue);
	}

	Value opValue;
	result = prepareOperand(rawOpValue, &opValue, OpFlag_KeepDataRef | OpFlag_KeepEnum);
	if (!result)
		return false;

	Type* type = opValue.getType();
	if (type->getTypeKind() == TypeKind_DataRef)
		type = ((DataPtrType*)type)->getTargetType();

	if (type->getTypeKind() == TypeKind_DataPtr) {
		for (;;) {
			ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_DataPtr);
			type = ((DataPtrType*)opValue.getType())->getTargetType();
			if (type->getTypeKind() != TypeKind_DataPtr)
				break;

			if (!m_module->hasCodeGen())
				opValue.setType(type);
			else {
				result = loadDataRef(&opValue);
				if (!result)
					return false;
			}
		}

		result = type->ensureLayout();
		if (!result)
			return false;
	}

	TypeKind typeKind = type->getTypeKind();
	switch (typeKind) {
	case TypeKind_Struct:
	case TypeKind_Union:
		return getNamedTypeMember(opValue, (NamedType*)type, name, resultValue);

	case TypeKind_ClassPtr:
		return
			prepareOperand(&opValue) &&
			getNamedTypeMember(opValue, ((ClassPtrType*)type)->getTargetType(), name, resultValue);

	case TypeKind_Enum:
		return
			prepareOperand(&opValue) &&
			getEnumTypeMember(opValue, (EnumType*)type, name, resultValue);

	case TypeKind_Variant:
		return getVariantMember(opValue, name, resultValue);

	case TypeKind_String:
		return getStringMember(opValue, name, resultValue);

	default:
		return err::fail("member operator cannot be applied to '%s'", type->getTypeString().sz());
	}
}

bool
OperatorMgr::baseTypeOperator(
	const Value& rawOpValue,
	size_t baseTypeIdx,
	Value* resultValue
) {
	Value opValue;
	prepareOperand(rawOpValue, &opValue, OpFlag_KeepEnum);

	Type* opType = opValue.getType();
	uint_t opTypeKindFlags = opType->getTypeKindFlags();
	Type* targetType =
		(opTypeKindFlags & TypeKindFlag_DataPtr) ? ((DataPtrType*)opType)->getTargetType() :
		(opTypeKindFlags & TypeKindFlag_ClassPtr) ? ((DataPtrType*)opType)->getTargetType() :
		opType;

	if (!(targetType->getTypeKindFlags() & TypeKindFlag_Derivable))
		return err::fail("basetype operator cannot be applied to '%s'", opType->getTypeString().sz());

	DerivableType* derivableType = (DerivableType*)targetType;
	BaseTypeSlot* slot = derivableType->getBaseTypeByIndex(baseTypeIdx);
	if (!slot)
		return false;

	uint_t ptrTypeFlags = opType->getFlags() & PtrTypeFlag_All;

	DerivableType* baseType = slot->getType();
	Type* castType = (opTypeKindFlags & TypeKindFlag_Ptr) ?
		baseType->getTypeKind() == TypeKind_Class ?
			(Type*)((ClassType*)baseType)->getClassPtrType(
				opType->getTypeKind(),
				ptrTypeFlags
			) :
			baseType->getDataPtrType(
				TypeKind_DataPtr,
				ptrTypeFlags & ~jnc_PtrTypeFlag_PtrKindMask | DataPtrKind_Lean
			) :
		baseType;

	return castOperator(opValue, castType, resultValue);
}

bool
OperatorMgr::createMemberClosure(Value* value) {
	Value thisValue;

	bool result;
	ValueKind valueKind = value->getValueKind();
	switch (valueKind) {
	case ValueKind_Type: {
		Type* type = getThisValueType();
		if (!type)
			return false;

		thisValue.setType(type);
		break;
		}

	case ValueKind_Property:
		result = getPropertyThisValue(value->getProperty(), &thisValue);
		if (!result)
			return false;

		break;

	default:
		result = getThisValue(&thisValue);
		if (!result)
			return false;
	}

	createMemberClosure(value, thisValue);
	return true;
}

bool
OperatorMgr::getPropertyThisValue(
	Property* prop,
	Value* thisValue
) {
	if (prop->getStorageKind() != StorageKind_Reactor)
		return getThisValue(thisValue);

	*thisValue = m_module->m_functionMgr.getThisValue();
	ASSERT(*thisValue); // we are inside a reactor function
	return true;
}

bool
OperatorMgr::getThisValue(Value* value) {
	Function* function = m_module->m_functionMgr.getCurrentFunction();
	if (function->getFunctionKind() == FunctionKind_Lambda) {
		return ((LambdaFunction*)function)->getOuterThisType() ?
			value->trySetVariable(((LambdaFunction*)function)->getOuterThisVariable()) &&
			prepareOperand(value) : // load the captured pointer
			err::fail("function '%s' has no 'this' pointer", function->getItemName().sz());
	}

	Value thisValue = m_module->m_functionMgr.getThisValue();
	if (!thisValue)
		return err::fail("function '%s' has no 'this' pointer", function->getItemName().sz());

	if (isClassPtrType(thisValue.getType(), ClassTypeKind_Reactor)) {
		ClassType* classType = ((ClassPtrType*)thisValue.getType())->getTargetType();
		ReactorClassType* reactorType = (ReactorClassType*)classType;
		ClassType* parentType = reactorType->getParentType();

		if (parentType)
			if (!m_module->hasCodeGen()) {
				thisValue.setType(parentType->getClassPtrType());
			} else {
				size_t parentOffset = reactorType->getParentOffset();
				ASSERT(parentOffset);

				Type* byteType = m_module->m_typeMgr.getPrimitiveType(TypeKind_Byte);
				m_module->m_llvmIrBuilder.createBitCast(thisValue, byteType->getDataPtrType(DataPtrKind_Thin), &thisValue);
				m_module->m_llvmIrBuilder.createGep(thisValue, byteType, -parentOffset, NULL, &thisValue);
				m_module->m_llvmIrBuilder.createBitCast(thisValue, parentType->getClassPtrType(), &thisValue);
			}
	}

	*value = std::move(thisValue);
	return true;
}

Type*
OperatorMgr::getThisValueType() {
	Function* function = m_module->m_functionMgr.getCurrentFunction();
	Type* thisType = function->getFunctionKind() == FunctionKind_Lambda ?
		((LambdaFunction*)function)->getOuterThisType() :
		function->getThisType();

	if (!thisType)
		return err::fail<Type*>(NULL, "function '%s' has no 'this' pointer", function->getItemName().sz());

	if (isClassPtrType(thisType, ClassTypeKind_Reactor)) {
		ClassType* classType = ((ClassPtrType*)thisType)->getTargetType();
		ReactorClassType* reactorType = (ReactorClassType*)classType;
		ClassType* parentType = reactorType->getParentType();

		if (parentType)
			thisType = parentType->getClassPtrType();
	}

	return thisType;
}

AccessKind
OperatorMgr::getMemberAccessKind(
	ModuleItemDecl* decl,
	Namespace* viaNamespace
) {
	Namespace* parentNamespace = decl->getParentNamespace();
	ASSERT(parentNamespace && viaNamespace);

	AccessKind accessKind = m_module->m_namespaceMgr.getAccessKind(parentNamespace);
	if (accessKind == AccessKind_Public && viaNamespace != parentNamespace)
		accessKind = m_module->m_namespaceMgr.getAccessKind(viaNamespace);

	return accessKind;
}

Type*
OperatorMgr::foldDualType(Type* type) {
	ASSERT(type->getFlags() & TypeFlag_Dual);

	Function* function = m_module->m_functionMgr.getCurrentFunction();
	Type* thisType =
		!function ? NULL :
		function->getFunctionKind() == FunctionKind_Lambda ? ((LambdaFunction*)function)->getOuterThisType() :
		function->getThisType();

	ConstKind constKind = getMemberConstKind(thisType);
	ASSERT(constKind != ConstKind_MaybeConst); // inside const? bodies, 'this' is __autoconst
	return m_module->m_typeMgr.foldDualType(type, AccessKind_Protected, constKind);
}

Type*
OperatorMgr::foldDualType(
	Type* type,
	Type* objectType,
	ModuleItemDecl* decl,
	Namespace* viaNamespace
) {
	uint_t flags = type->getFlags();
	ASSERT(flags & TypeFlag_Dual);

	return m_module->m_typeMgr.foldDualType(
		type,
		(flags & TypeFlag_DualByAccess) ? getMemberAccessKind(decl, viaNamespace) : AccessKind_Protected,
		(flags & TypeFlag_DualByConst) && decl->getStorageKind() != StorageKind_Mutable ? // mutable members ignore the object's const-ness
			getMemberConstKind(objectType) :
			ConstKind_None
	);
}

const FunctionTypeOverload*
OperatorMgr::foldDualFunctionTypeOverload(
	const FunctionTypeOverload& typeOverload,
	Type* objectType,
	ModuleItemDecl* decl,
	Namespace* viaNamespace,
	FunctionTypeOverload* typeOverloadBuffer
) {
	uint_t flags = typeOverload.getFlags();
	ASSERT((flags & TypeFlag_Dual) && typeOverloadBuffer->isEmpty());

	AccessKind accessKind = (flags & TypeFlag_DualByAccess) ? getMemberAccessKind(decl, viaNamespace) : AccessKind_Protected;
	ConstKind constKind = (flags & TypeFlag_DualByConst) ? getMemberConstKind(objectType) : ConstKind_None;

	size_t count = typeOverload.getOverloadCount();
	for (size_t i = 0; i < count; i++)
		typeOverloadBuffer->forceAddOverload(m_module->m_typeMgr.getFoldedTypeIfDual(typeOverload.getOverload(i), accessKind, constKind));

	return typeOverloadBuffer;
}

bool
OperatorMgr::getNamespaceMember(
	Namespace* nspace,
	const sl::StringRef& name,
	size_t baseFieldOffset,
	Value* resultValue
) {
	bool result;

	FindModuleItemResult findResult = nspace->findDirectChildItemTraverse(name, NULL, TraverseFlag_NoParentNamespace);
	if (!findResult.m_result)
		return false;

	if (!findResult.m_item)
		return err::fail("'%s' is not a member of '%s'", name.sz(), nspace->getDeclItem()->getItemName().sz());

	ModuleItemDecl* decl = NULL;
	ModuleItem* item = findResult.m_item;
	ModuleItemKind itemKind = item->getItemKind();

	switch (itemKind) {
	case ModuleItemKind_Namespace:
		resultValue->setNamespace((GlobalNamespace*)item);
		decl = (GlobalNamespace*)item;
		break;

	case ModuleItemKind_Typedef:
		result = checkAccess((Typedef*)item, nspace);
		if (!result)
			return false;

		item = ((Typedef*)item)->getType();

		// and fall through

	case ModuleItemKind_Type:
		if (!(((Type*)item)->getTypeKindFlags() & TypeKindFlag_Named))
			return err::fail("'%s' cannot be used as expression", ((Type*)item)->getTypeString().sz());

		resultValue->setNamespace((NamedType*)item);
		decl = (NamedType*)item;
		break;

	case ModuleItemKind_Variable:
		result = resultValue->trySetVariable((Variable*)item, nspace);
		if (!result)
			return false;

		decl = (Variable*)item;
		break;

	case ModuleItemKind_Function:
		Function* function;
		function = (Function*)item;
		if (function->isVirtual()) {
			if (function->getStorageKind() == StorageKind_Abstract)
				return err::fail("'%s' is abstract", function->getItemName().sz());

			result = function->getType()->ensureLayout();
			if (!result)
				return false;

			Value thisValue;
			result = getThisValue(&thisValue);
			if (!result)
				return false;

			FunctionType* functionType = getFoldedTypeIfDual(function->getType(), thisValue.getType(), function, nspace);
			FunctionPtrType* resultType = functionType->getFunctionPtrType(
				TypeKind_FunctionRef,
				FunctionPtrKind_Thin | PtrTypeFlag_Safe
			);

			if (m_module->hasCodeGen())
				resultValue->setLlvmValue(function->getLlvmFunction(), resultType);
			else
				resultValue->setType(resultType);

			createMemberClosure(resultValue, thisValue);
		} else if (!function->isMember()) {
			result = resultValue->trySetFunction(function, NULL, nspace);
			if (!result)
				return false;
		} else {
			Value thisValue;
			result =
				getThisValue(&thisValue) &&
				resultValue->trySetFunction(function, thisValue.getType(), nspace);

			if (!result)
				return false;

			createMemberClosure(resultValue, thisValue);
		}

		decl = function;
		break;

	case ModuleItemKind_FunctionOverload:
		result = resultValue->trySetFunctionOverload((FunctionOverload*)item, nspace);
		if (!result)
			return false;

		if (((FunctionOverload*)item)->getFlags() & FunctionOverloadFlag_HasMembers) {
			result = createMemberClosure(resultValue);
			if (!result)
				return false;
		}

		decl = (FunctionOverload*)item;
		break;

	case ModuleItemKind_Property: {
		Property* prop = (Property*)item;
		if (!prop->isMember()) {
			result = resultValue->trySetProperty(prop, NULL, nspace);
			if (!result)
				return false;
		} else {
			Value thisValue;
			result =
				getPropertyThisValue(prop, &thisValue) &&
				resultValue->trySetProperty(prop, thisValue.getType(), nspace);

			if (!result)
				return false;

			createMemberClosure(resultValue, thisValue);
		}

		decl = prop;
		break;
		}

	case ModuleItemKind_EnumConst:
		result = resultValue->trySetEnumConst((EnumConst*)item);
		if (!result)
			return false;

		decl = (EnumConst*)item;
		break;

	case ModuleItemKind_Field:
		if (nspace->getNamespaceKind() != NamespaceKind_Type)
			return err::fail(
				"'%s.%s' cannot be used as expression",
				nspace->getDeclItem()->getItemName().sz(),
				name.sz()
			);

		result = static_cast<NamedType*>(nspace)->ensureLayout();
		if (!result)
			return false;

		resultValue->setField((Field*)item, baseFieldOffset);
		decl = (Field*)item;
		break;

	case ModuleItemKind_Template:
		resultValue->setTemplate((Template*)item, nspace);
		if (((Template*)item)->getStorageKind() == StorageKind_Member) {
			result = createMemberClosure(resultValue);
			if (!result)
				return false;
		}

		decl = (Template*)item;
		break;

	default:
		return err::fail(
			"'%s.%s' cannot be used as expression",
			nspace->getDeclItem()->getItemName().sz(),
			name.sz()
		);
	};

	return checkAccess(decl, nspace);
}

bool
OperatorMgr::getNamedTypeMember(
	const Value& opValue,
	NamedType* namedType,
	const sl::StringRef& name,
	Value* resultValue
) {
	bool result = namedType->ensureLayout();
	if (!result)
		return false;

	MemberCoord coord;
	FindModuleItemResult findResult = namedType->findDirectChildItemTraverse(name, &coord, TraverseFlag_NoParentNamespace);
	if (!findResult.m_result)
		return false;

	if (!findResult.m_item)
		return err::fail("'%s' is not a member of '%s'", name.sz(), namedType->getTypeString().sz());

	ModuleItemDecl* decl = NULL;
	ModuleItem* member = findResult.m_item;
	ModuleItemKind memberKind = member->getItemKind();

	switch (memberKind) {
	case ModuleItemKind_Namespace:
		resultValue->setNamespace((GlobalNamespace*)member);
		decl = (GlobalNamespace*)member;
		break;

	case ModuleItemKind_Template:
		resultValue->setTemplate((Template*)member, namedType);
		decl = (Template*)member;
		break;

	case ModuleItemKind_Field:
		if (m_module->m_controlFlowMgr.isEmissionLocked()) { // sizeof/countof/offsetof/typeof operators, keep Field
			resultValue->setField((Field*)member, coord.m_offset);
			return true;
		}

		return
			getField(opValue, namedType, (Field*)member, &coord, namedType, resultValue) &&
			checkAccess((Field*)member, namedType) && (
				!((Field*)member)->isBitArray() ||
				getBitArrayProperty(*resultValue, (Field*)member, resultValue)
			);

	case ModuleItemKind_Variable:
		result = resultValue->trySetVariable((Variable*)member, namedType);
		if (!result)
			return false;

		decl = (Variable*)member;
		break;

	case ModuleItemKind_Function:
		result = resultValue->trySetFunction((Function*)member, opValue.getType(), namedType);
		if (!result)
			return false;

		decl = (Function*)member;
		break;

	case ModuleItemKind_FunctionOverload:
		result = resultValue->trySetFunctionOverload((FunctionOverload*)member, namedType);
		if (!result)
			return false;

		decl = (FunctionOverload*)member;
		break;

	case ModuleItemKind_Property:
		result = resultValue->trySetProperty((Property*)member, opValue.getType(), namedType);
		if (!result)
			return false;

		decl = (Property*)member;
		break;

	default:
		return err::fail("invalid member '%s'", member->getItemName().sz());
	}

	result = checkAccess(decl, namedType);
	if (!result)
		return false;

	if (decl->getStorageKind() == StorageKind_Static)
		return true;

	if (isClassType(namedType, ClassTypeKind_Multicast)) {
		ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_ClassPtr);
		if ((member->getFlags() & MulticastMethodFlag_InaccessibleViaEventPtr) &&
			(opValue.getType()->getFlags() & PtrTypeFlag_Event)) {
			return err::fail("'%s' is inaccessible via 'event' pointer", name.sz());
		}
	}

	Closure* closure = resultValue->createClosure();
	closure->insertThisArgValue(opValue);
	return true;
}

bool
OperatorMgr::getEnumTypeMember(
	const Value& opValue,
	EnumType* enumType,
	const sl::StringRef& name,
	Value* resultValue
) {
	FindModuleItemResult findResult = enumType->findDirectChildItemTraverse(name, NULL, TraverseFlag_NoParentNamespace);
	if (!findResult.m_result)
		return false;

	if (!findResult.m_item)
		return err::fail("'%s' is not a member of '%s'", name.sz(), enumType->getTypeString().sz());

	ASSERT(findResult.m_item->getItemKind() == ModuleItemKind_EnumConst);
	EnumConst* enumConst = (EnumConst*)findResult.m_item;
	Value memberValue(enumConst->getValue(), enumType);
	BinOpKind binOpKind = (enumType->getFlags() & EnumTypeFlag_BitFlag) ? BinOpKind_BwAnd : BinOpKind_Eq;

	return binaryOperator(
		binOpKind,
		opValue,
		memberValue,
		resultValue
	);
}

bool
OperatorMgr::getVariantMember(
	const Value& opValue,
	size_t index,
	Value* resultValue
) {
	Property* prop = m_module->m_functionMgr.getStdProperty(StdProp_VariantIndex);
	Value variantValue;
	Value indexValue(index, m_module->m_typeMgr.getPrimitiveType(TypeKind_SizeT));

	bool result =
		resultValue->trySetProperty(prop) &&
		unaryOperator(UnOpKind_Addr, opValue, &variantValue);

	if (!result)
		return false;

	Closure* closure = resultValue->createClosure();
	closure->append(variantValue);
	closure->append(indexValue);
	return true;
}

bool
OperatorMgr::getVariantMember(
	const Value& opValue,
	const sl::StringRef& name,
	Value* resultValue
) {
	Property* prop = m_module->m_functionMgr.getStdProperty(StdProp_VariantMember);
	Value variantValue;

	bool result =
		resultValue->trySetProperty(prop) &&
		unaryOperator(UnOpKind_Addr, opValue, &variantValue);

	if (!result)
		return false;

	Variable* nameVar = m_module->m_variableMgr.getStaticLiteralVariable(name);
	Closure* closure = resultValue->createClosure();
	closure->append(variantValue);
	closure->append(nameVar);
	return true;
}

bool
OperatorMgr::getStringMember(
	const Value& opValue,
	const sl::StringRef& name,
	Value* resultValue
) {
	StructType* type = (StructType*)m_module->m_typeMgr.getStdType(StdType_StringStruct);
	return getNamedTypeMember(opValue, type, name, resultValue);
}

bool
OperatorMgr::memberOperator(
	const Value& rawOpValue,
	size_t index,
	Value* resultValue
) {
	Type* rawType = rawOpValue.getType();
	if (rawType->getTypeKind() == TypeKind_PropertyRef) {
		Closure* closure = rawOpValue.getClosure();
		size_t closureArgCount = closure ? closure->getArgValueList()->getCount() : 0;
		PropertyType* propertyType = ((PropertyPtrType*)rawType)->getTargetType();
		if (closureArgCount < propertyType->getGetterType()->getArgArray().getCount()) // still needs an index
			return binaryOperator(
				BinOpKind_Idx,
				rawOpValue,
				Value(index, m_module->m_typeMgr.getPrimitiveType(TypeKind_SizeT)),
				resultValue
			);
	}

	Value opValue;

	bool result = prepareOperand(
		rawOpValue,
		&opValue,
		OpFlag_KeepDataRef |
		OpFlag_KeepClassRef |
		OpFlag_EnsurePtrTargetLayout
	);

	if (!result)
		return false;

	Type* type = opValue.getType();
	TypeKind typeKind = type->getTypeKind();

	Field* field;

	switch (typeKind) {
	case TypeKind_DataPtr:
	case TypeKind_DataRef:
		type = ((DataPtrType*)type)->getTargetType();
		typeKind = type->getTypeKind();
		switch (typeKind) {
		case TypeKind_Array:
			return binaryOperator(
				BinOpKind_Idx,
				opValue,
				Value(index, m_module->m_typeMgr.getPrimitiveType(TypeKind_SizeT)),
				resultValue
			);

		case TypeKind_Struct:
			field = ((StructType*)type)->getFieldByIndex(index);
			break;

		case TypeKind_Union:
			field = ((UnionType*)type)->getFieldByIndex(index);
			break;

		case TypeKind_Variant:
			return getVariantMember(opValue, index, resultValue);

		default:
			return err::fail("indexed member operator cannot be applied to '%s'", type->getTypeString().sz());
		}

		break;

	case TypeKind_ClassPtr:
	case TypeKind_ClassRef:
		type = ((ClassPtrType*)type)->getTargetType();
		field = ((ClassType*)type)->getFieldByIndex(index);
		break;

	default:
		return err::fail("indexed member operator cannot be applied to '%s'", type->getTypeString().sz());
	}

	return
		field &&
		getField(opValue, type, field, resultValue) && (
			!field->isBitArray() ||
			getBitArrayProperty(*resultValue, field, resultValue)
		);
}

bool
OperatorMgr::getLibraryMember(
	DynamicLibNamespace* library,
	Closure* closure,
	const sl::StringRef& name,
	Value* resultValue
) {
	ASSERT(closure && closure->isMemberClosure());

	Value memberValue;
	bool result = getNamespaceMember(library, name, 0, &memberValue);
	if (!result)
		return false;

	if (memberValue.getValueKind() != ValueKind_Function) {
		*resultValue = std::move(memberValue);
		return true;
	}

	Function* function = memberValue.getFunction();
	size_t index = function->getLibraryTableIndex();
	const char* namePtr = function->getName().sz();

	Value argValueArray[] = {
		closure->getThisArgValue(),
		Value(index, m_module->m_typeMgr.getPrimitiveType(TypeKind_SizeT)),
		Value(&namePtr, m_module->m_typeMgr.getStdType(StdType_CharConstThinPtr)),
	};

	m_module->m_llvmIrBuilder.createBitCast(
		argValueArray[0],
		((ClassType*)m_module->m_typeMgr.getStdType(StdType_DynamicLib))->getClassPtrType(),
		&argValueArray[0]
	);

	Scope* scope = m_module->m_namespaceMgr.getCurrentScope();
	ASSERT(scope);

	Value ptrValue;

	Function* getterFunction = m_module->m_functionMgr.getStdFunction(StdFunc_TryLazyGetDynamicLibFunction);
	FunctionType* getterFunctionType = getterFunction->getType();

	m_module->m_llvmIrBuilder.createCall(
		getterFunction,
		getterFunctionType,
		argValueArray,
		countof(argValueArray),
		getterFunctionType->getReturnType(),
		&ptrValue
	);

	m_module->m_controlFlowMgr.checkErrorCode(ptrValue, getterFunctionType->getReturnType());

	Type* resultType = function->getType()->getFunctionPtrType(FunctionPtrKind_Thin | PtrTypeFlag_Safe);
	m_module->m_llvmIrBuilder.createBitCast(ptrValue, resultType, resultValue);
	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
