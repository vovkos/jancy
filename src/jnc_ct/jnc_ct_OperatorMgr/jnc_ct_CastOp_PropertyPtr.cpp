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
#include "jnc_ct_CastOp_PropertyPtr.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_ClosureClassType.h"

namespace jnc {
namespace ct {

//..............................................................................

CastKind
Cast_PropertyPtr_FromDataPtr::getCastKind(
	const Value& opValue,
	Type* type
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_DataPtr && type->getTypeKind() == TypeKind_PropertyPtr);

	DataPtrType* srcPtrType = (DataPtrType*)opValue.getType();
	PropertyPtrType* dstPtrType = (PropertyPtrType*)type;
	PropertyType* propertyType = dstPtrType->getTargetType();

	return !propertyType->isIndexed()  ?
		m_module->m_operatorMgr.getCastKind(srcPtrType->getTargetType(), propertyType->getReturnType()) :
		CastKind_None;
}

bool
Cast_PropertyPtr_FromDataPtr::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_DataPtr && type->getTypeKind() == TypeKind_PropertyPtr);

	PropertyPtrType* dstPtrType = (PropertyPtrType*)type;

	if (opValue.getValueKind() == ValueKind_Variable &&
		opValue.getVariable()->getStorageKind() == StorageKind_Static &&
		opValue.getLlvmValue() == opValue.getVariable()->getLlvmValue()) {
		return llvmCast_DirectThunk(opValue.getVariable(), dstPtrType, resultValue);
	}

	if (dstPtrType->getPtrKind() == PropertyPtrKind_Thin) {
		setCastError(opValue, type);
		return false;
	}

	return llvmCast_FullClosure(opValue, dstPtrType, resultValue);
}

bool
Cast_PropertyPtr_FromDataPtr::llvmCast_DirectThunk(
	Variable* variable,
	PropertyPtrType* dstPtrType,
	Value* resultValue
) {
	Property* thunkProperty = m_module->m_functionMgr.getDirectDataThunkProperty(
		variable,
		dstPtrType->getTargetType(),
		dstPtrType->hasClosure()
	);

	Value propertyValue = thunkProperty;
	m_module->m_operatorMgr.unaryOperator(UnOpKind_Addr, &propertyValue);

	Value closureValue;

	if (dstPtrType->hasClosure()) {
		closureValue = m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr)->getZeroValue();

		Closure* closure = propertyValue.createClosure();
		closure->insertThisArgValue(closureValue);
	}

	return m_module->m_operatorMgr.castOperator(propertyValue, dstPtrType, resultValue);
}

bool
Cast_PropertyPtr_FromDataPtr::llvmCast_FullClosure(
	const Value& opValue,
	PropertyPtrType* dstPtrType,
	Value* resultValue
) {
	Value closureValue;
	bool result = m_module->m_operatorMgr.createDataClosureObject(
		opValue,
		dstPtrType->getTargetType(),
		&closureValue
	);

	if (!result)
		return false;

	ASSERT(isClassPtrType(closureValue.getType(), ClassTypeKind_PropertyClosure));

	PropertyClosureClassType* closureType = (PropertyClosureClassType*)((ClassPtrType*)closureValue.getType())->getTargetType();
	m_module->m_llvmIrBuilder.createClosurePropertyPtr(closureType->getThunkProperty(), closureValue, dstPtrType, resultValue);
	return true;
}

//..............................................................................

CastKind
Cast_PropertyPtr_Base::getCastKind(
	const Value& opValue,
	Type* type
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_PropertyPtr && type->getTypeKind() == TypeKind_PropertyPtr);

	PropertyPtrType* srcPtrType = (PropertyPtrType*)opValue.getClosureAwareType();
	if (!srcPtrType)
		return CastKind_None;

	PropertyType* dstPropertyType = ((PropertyPtrType*)type)->getTargetType();
	ConstKind srcConstKind = getConstKindFromFlags(opValue.getType()->getFlags());
	ConstKind dstConstKind = getConstKindFromFlags(type->getFlags());

	// setters are inaccessible via const property pointers -- const can only be dropped if there is no setter

	if (!dstPropertyType->isConst() && calcCastKindFromConstCast(srcConstKind, dstConstKind) == CastKind_None)
		return CastKind_None;

	return m_module->m_operatorMgr.getPropertyPtrCastKind(srcPtrType->getTargetType(), dstPropertyType);
}

//..............................................................................

bool
Cast_PropertyPtr_FromFat::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_PropertyPtr && type->getTypeKind() == TypeKind_PropertyPtr);

	PropertyPtrType* srcPtrType = (PropertyPtrType*)opValue.getType();
	PropertyType* srcPropertyType = srcPtrType->getTargetType();

	PropertyPtrType* thinPtrType = srcPropertyType->getStdObjectMemberPropertyType()->getPropertyPtrType(PropertyPtrKind_Thin);

	Value pfnValue;
	Value closureValue;
	m_module->m_llvmIrBuilder.createExtractValue(opValue, 0, thinPtrType, &pfnValue);
	m_module->m_llvmIrBuilder.createExtractValue(opValue, 1, m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr), &closureValue);

	Closure* closure = opValue.getClosure();
	if (closure)
		pfnValue.setClosure(closure);
	else
		closure = pfnValue.createClosure();

	closure->insertThisArgValue(closureValue);

	return m_module->m_operatorMgr.castOperator(pfnValue, type, resultValue);
}

//..............................................................................

bool
Cast_PropertyPtr_Thin2Fat::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_PropertyPtr && type->getTypeKind() == TypeKind_PropertyPtr);

	PropertyPtrType* srcPtrType = (PropertyPtrType*)opValue.getType();
	PropertyPtrType* dstPtrType = (PropertyPtrType*)type;

	PropertyType* srcPropertyType = srcPtrType->getTargetType();
	PropertyType* dstPropertyType = dstPtrType->getTargetType();

	Closure* closure = opValue.getClosure();

	Value simpleClosureObjValue;

	bool isSimpleClosure = closure && closure->isSimpleClosure();
	if (isSimpleClosure)
		simpleClosureObjValue = *closure->getArgValueList()->getHead();

	// case 1: no conversion required, no closure object needs to be created

	if (isSimpleClosure &&
		srcPropertyType->isMemberPropertyType() &&
		srcPropertyType->getShortType()->isEqual(dstPropertyType)
	) {
		return llvmCast_NoThunkSimpleClosure(
			opValue,
			simpleClosureObjValue,
			srcPropertyType,
			dstPtrType,
			resultValue
		);
	}

	if (opValue.getValueKind() == ValueKind_Property) {
		Property* prop = opValue.getProperty();

		// case 2.1: conversion is required, but no closure object needs to be created (closure arg is null)

		if (!closure)
			return llvmCast_DirectThunkNoClosure(
				prop,
				srcPropertyType,
				dstPtrType,
				resultValue
			);

		// case 2.2: same as above, but simple closure is passed as closure arg

		if (isSimpleClosure && srcPropertyType->isMemberPropertyType())
			return llvmCast_DirectThunkSimpleClosure(
				prop,
				simpleClosureObjValue,
				srcPropertyType,
				dstPtrType,
				resultValue
			);
	}

	// case 3: closure object needs to be created (so conversion is required even if Property signatures match)

	return llvmCast_FullClosure(
		opValue,
		srcPropertyType,
		dstPtrType,
		resultValue
	);
}

bool
Cast_PropertyPtr_Thin2Fat::llvmCast_NoThunkSimpleClosure(
	const Value& opValue,
	const Value& simpleClosureObjValue,
	PropertyType* srcPropertyType,
	PropertyPtrType* dstPtrType,
	Value* resultValue
) {
	Type* thisArgType = srcPropertyType->getThisArgType();

	Value thisArgValue;
	bool result = m_module->m_operatorMgr.castOperator(simpleClosureObjValue, thisArgType, &thisArgValue);
	if (!result)
		return false;

	if (opValue.getValueKind() == ValueKind_Property)
		return createClosurePropertyPtr(opValue.getProperty(), srcPropertyType, thisArgValue, dstPtrType, resultValue);

	m_module->m_llvmIrBuilder.createClosurePropertyPtr(opValue, thisArgValue, dstPtrType, resultValue);
	return true;
}

bool
Cast_PropertyPtr_Thin2Fat::llvmCast_DirectThunkNoClosure(
	Property* prop,
	PropertyType* srcPropertyType,
	PropertyPtrType* dstPtrType,
	Value* resultValue
) {
	Property* thunkProperty = m_module->m_functionMgr.getDirectThunkProperty(
		prop,
		srcPropertyType,
		dstPtrType->getTargetType(),
		true
	);

	Value nullValue = m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr)->getZeroValue();

	return createClosurePropertyPtr(thunkProperty, thunkProperty->getType(), nullValue, dstPtrType, resultValue);
}

bool
Cast_PropertyPtr_Thin2Fat::llvmCast_DirectThunkSimpleClosure(
	Property* prop,
	const Value& simpleClosureObjValue,
	PropertyType* srcPropertyType,
	PropertyPtrType* dstPtrType,
	Value* resultValue
) {
	Type* thisArgType = srcPropertyType->getThisArgType();
	DerivableType* thisTargetType = srcPropertyType->getThisTargetType();

	Value thisArgValue;
	bool result = m_module->m_operatorMgr.castOperator(simpleClosureObjValue, thisArgType, &thisArgValue);
	if (!result)
		return false;

	PropertyType* thunkPropertyType = m_module->m_typeMgr.getMemberPropertyType(thisTargetType, dstPtrType->getTargetType());
	Property* thunkProperty = m_module->m_functionMgr.getDirectThunkProperty(prop, srcPropertyType, thunkPropertyType);
	return createClosurePropertyPtr(thunkProperty, thunkPropertyType, thisArgValue, dstPtrType, resultValue);
}

bool
Cast_PropertyPtr_Thin2Fat::llvmCast_FullClosure(
	const Value& opValue,
	PropertyType* srcPropertyType,
	PropertyPtrType* dstPtrType,
	Value* resultValue
) {
	Value closureValue;
	bool result = m_module->m_operatorMgr.createClosureObject(
		opValue,
		dstPtrType->getTargetType(),
		dstPtrType->getPtrKind() == PropertyPtrKind_Weak,
		&closureValue
	);

	if (!result)
		return false;

	ASSERT(isClassPtrType(closureValue.getType(), ClassTypeKind_PropertyClosure));

	PropertyClosureClassType* closureType = (PropertyClosureClassType*)((ClassPtrType*)closureValue.getType())->getTargetType();
	Property* thunkProperty = closureType->getThunkProperty();
	return createClosurePropertyPtr(thunkProperty, thunkProperty->getType(), closureValue, dstPtrType, resultValue);
}

bool
Cast_PropertyPtr_Thin2Fat::createClosurePropertyPtr(
	Property* prop,
	PropertyType* propertyType,
	const Value& closureValue,
	PropertyPtrType* ptrType,
	Value* resultValue
) {
	Value thinPtrValue;
	bool result = m_module->m_operatorMgr.getPropertyThinPtr(
		prop,
		NULL,
		propertyType->getPropertyPtrType(PropertyPtrKind_Thin),
		&thinPtrValue
	);
	if (!result)
		return false;

	m_module->m_llvmIrBuilder.createClosurePropertyPtr(thinPtrValue, closureValue, ptrType, resultValue);
	return true;
}

//..............................................................................

bool
Cast_PropertyPtr_Weak2Normal::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_PropertyPtr);
	ASSERT(type->getTypeKind() == TypeKind_PropertyPtr && ((PropertyPtrType*)type)->getPtrKind() == PropertyPtrKind_Normal);

	BasicBlock* initialBlock = m_module->m_controlFlowMgr.getCurrentBlock();
	BasicBlock* strengthenBlock = m_module->m_controlFlowMgr.createBlock("strengthen");
	BasicBlock* aliveBlock = m_module->m_controlFlowMgr.createBlock("alive");
	BasicBlock* deadBlock = m_module->m_controlFlowMgr.createBlock("dead");
	BasicBlock* phiBlock = m_module->m_controlFlowMgr.createBlock("phi");

	Type* closureType = m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr);
	Value nullClosureValue = closureType->getZeroValue();

	Value closureValue;
	m_module->m_llvmIrBuilder.createExtractValue(opValue, 1, closureType, &closureValue);

	Value cmpValue;
	m_module->m_operatorMgr.binaryOperator(BinOpKind_Ne, closureValue, nullClosureValue, &cmpValue);
	m_module->m_controlFlowMgr.conditionalJump(cmpValue, strengthenBlock, phiBlock);

	Function* strengthenFunction = m_module->m_functionMgr.getStdFunction(StdFunc_StrengthenClassPtr);

	Value strengthenedClosureValue;
	m_module->m_llvmIrBuilder.createCall(
		strengthenFunction,
		strengthenFunction->getType(),
		closureValue,
		&strengthenedClosureValue
	);

	m_module->m_operatorMgr.binaryOperator(BinOpKind_Ne, strengthenedClosureValue, nullClosureValue, &cmpValue);
	m_module->m_controlFlowMgr.conditionalJump(cmpValue, aliveBlock, deadBlock);
	m_module->m_controlFlowMgr.follow(phiBlock);

	m_module->m_controlFlowMgr.setCurrentBlock(deadBlock);
	m_module->m_controlFlowMgr.follow(phiBlock);

	Value valueArray[3] = {
		opValue,
		opValue,
		opValue.getType()->getZeroValue()
	};

	BasicBlock* blockArray[3] = {
		initialBlock,
		aliveBlock,
		deadBlock
	};

	Value intermediateValue;
	m_module->m_llvmIrBuilder.createPhi(valueArray, blockArray, 3, &intermediateValue);

	PropertyPtrType* intermediateType = ((PropertyPtrType*)opValue.getType())->getNonWeakPtrType();
	intermediateValue.overrideType(intermediateType);
	return m_module->m_operatorMgr.castOperator(intermediateValue, type, resultValue);}

//..............................................................................

bool
Cast_PropertyPtr_Thin2Thin::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_PropertyPtr);
	ASSERT(type->getTypeKind() == TypeKind_PropertyPtr);

	if (opValue.getClosure())
		return err::fail("cannot create thin property pointer to a closure");

	if (opValue.getValueKind() != ValueKind_Property)
		return err::fail("can only create thin pointer thunk to a property, not a property pointer");

	PropertyType* srcType = ((PropertyPtrType*)opValue.getType())->getTargetType();
	PropertyPtrType* ptrType = (PropertyPtrType*)type;
	PropertyType* targetType = ptrType->getTargetType();
	Property* prop = opValue.getProperty();

	if (srcType->isEqual(targetType))
		return m_module->m_operatorMgr.getPropertyThinPtr(prop, NULL, ptrType, resultValue);

	if (prop->getFlags() & PropertyTypeFlag_Bindable)
		return err::fail("bindable properties are not supported yet");

	Property* thunkProperty = m_module->m_functionMgr.getDirectThunkProperty(prop, srcType, targetType);
	return m_module->m_operatorMgr.getPropertyThinPtr(thunkProperty, NULL, ptrType, resultValue);
}

//..............................................................................
/*
bool
Cast_PropertyPtr_Thin2Weak::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	AXL_TODO("will only work for simple closures. redesign Thin2Normal to support 'weak'")

	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_PropertyPtr);
	ASSERT(type->getTypeKind() == TypeKind_PropertyPtr);

	if (opValue.getClosure() && !opValue.getClosure()->isSimpleClosure())
		return err::fail("full weak closures are not implemented yet");

	PropertyPtrType* intermediateType = ((PropertyPtrType*)type)->getTargetType()->getPropertyPtrType(PropertyPtrKind_Normal);
	bool result = m_module->m_operatorMgr.castOperator(opValue, intermediateType, resultValue);
	if (!result)
		return false;

	resultValue->overrideType(type);
	return true;
}
*/

//..............................................................................

Cast_PropertyPtr::Cast_PropertyPtr() {
	memset(m_operatorTable, 0, sizeof(m_operatorTable));

	// PropertyPtrKind_Normal - [0]
	// PropertyPtrKind_Weak   - [1]
	// PropertyPtrKind_Thin   - [2]

	m_operatorTable[0][0] = &m_fromFat;
	m_operatorTable[0][1] = &m_fromFat;
	m_operatorTable[1][0] = &m_weak2Normal;
	m_operatorTable[1][1] = &m_fromFat;
	m_operatorTable[2][0] = &m_thin2Fat;
	m_operatorTable[2][1] = &m_thin2Fat;
	m_operatorTable[2][2] = &m_thin2Thin;
}

bool
Cast_PropertyPtr::cast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(type->getTypeKind() == TypeKind_PropertyPtr);

	if ((opValue.getType()->getTypeKindFlags() & TypeKindFlag_PropertyPtr) &&
		!((PropertyPtrType*)type)->getTargetType()->isConst() && // no setter to protect
		!checkConstCast(opValue.getType(), type)
	)
		return false;

	if (opValue.getValueKind() == ValueKind_Const) { // e.g. from variants
		if (constCastImpl(opValue, type, resultValue))
			return true;

		if (m_module->getCompileState() >= ModuleCompileState_Compiled) { // no code generation at runtime
			setCastError(opValue, type);
			return false;
		}
	}

	return Cast_Master::cast(opValue, type, resultValue);
}

bool
Cast_PropertyPtr::constCast(
	const Value& opValue,
	Type* type,
	void* dst
) {
	ASSERT(type->getTypeKind() == TypeKind_PropertyPtr);

	TypeKind typeKind = opValue.getType()->getTypeKind();
	if (typeKind != TypeKind_PropertyPtr &&
		typeKind != TypeKind_PropertyRef)
		return false;

	PropertyPtrType* dstType = (PropertyPtrType*)type;
	PropertyPtrType* srcType = (PropertyPtrType*)opValue.getType();

	if (dstType->getPtrKind() != srcType->getPtrKind() ||
		!dstType->getTargetType()->isEqual(srcType->getTargetType()) ||
		(dstType->getFlags() & PtrTypeFlag_Safe) &&
		!(srcType->getFlags() & PtrTypeFlag_Safe))
		return false;

	ASSERT(dstType->getSize() == srcType->getSize());
	memcpy(dst, opValue.getConstData(), dstType->getSize());
	return true;
}

CastOperator*
Cast_PropertyPtr::getCastOperator(
	const Value& opValue,
	Type* type
) {
	ASSERT(type->getTypeKind() == TypeKind_PropertyPtr);

	PropertyPtrType* dstPtrType = (PropertyPtrType*)type;

	TypeKind srcTypeKind = opValue.getType()->getTypeKind();
	switch (srcTypeKind) {
	case TypeKind_DataPtr:
		return &m_fromDataPtr;

	case TypeKind_PropertyPtr: {
		size_t i = ((PropertyPtrType*)opValue.getType())->getPtrKind() >> PtrTypeFlag__PtrKindBit;
		size_t j = dstPtrType->getPtrKind() >> PtrTypeFlag__PtrKindBit;
		ASSERT(i < PropertyPtrKind__Count && j < PropertyPtrKind__Count);

		return m_operatorTable[i][j];
		}

	default:
		return NULL;
	};
}

//..............................................................................

CastKind
Cast_PropertyRef::getCastKind(
	const Value& opValue,
	Type* type
) {
	ASSERT(type->getTypeKind() == TypeKind_PropertyRef);

	Type* intermediateSrcType = UnOp_Addr::getResultType(opValue);
	if (!intermediateSrcType)
		return CastKind_None;

	PropertyPtrType* ptrType = (PropertyPtrType*)type;
	PropertyPtrType* intermediateDstType = ptrType->getTargetType()->getPropertyPtrType(ptrType->getFlags() & PtrTypeFlag_All);
	return m_module->m_operatorMgr.getCastKind(intermediateSrcType, intermediateDstType);
}

bool
Cast_PropertyRef::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(type->getTypeKind() == TypeKind_PropertyRef);

	PropertyPtrType* ptrType = (PropertyPtrType*)type;
	PropertyPtrType* intermediateType = ptrType->getTargetType()->getPropertyPtrType(ptrType->getFlags() & PtrTypeFlag_All);
	Value intermediateValue;

	return
		m_module->m_operatorMgr.unaryOperator(UnOpKind_Addr, opValue, &intermediateValue) &&
		m_module->m_operatorMgr.castOperator(&intermediateValue, intermediateType) &&
		m_module->m_operatorMgr.unaryOperator(UnOpKind_Indir, intermediateValue, resultValue);
}

//..............................................................................

} // namespace ct
} // namespace jnc
