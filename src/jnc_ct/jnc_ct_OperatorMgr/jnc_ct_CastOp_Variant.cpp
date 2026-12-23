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
#include "jnc_ct_CastOp_Variant.h"
#include "jnc_Variant.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

bool
Cast_Variant::cast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	if (opValue.getValueKind() != ValueKind_Const)
		return llvmCast(opValue, type, resultValue);

	if (opValue.getType()->getSize() <= Variant::DataSize || m_module->isConstOperatorOnly())
		return constCastImpl(opValue, type, resultValue);

	Variable* constVar = m_module->m_variableMgr.createSimpleStaticVariable("const", opValue.getType(), opValue, ConstKind_Const);
	return llvmCast(constVar, type, resultValue);
}

bool
Cast_Variant::constCast(
	const Value& opValue,
	Type* type,
	void* dst
) {
	ASSERT(type->getTypeKind() == TypeKind_Variant);

	Variant* variant = (Variant*)dst;
	memset(variant, 0, sizeof(Variant));

	Type* opType = opValue.getType();
	if (opType->getSize() <= Variant::DataSize)
		memcpy(variant, opValue.getConstData(), opType->getSize());
	else { // store it as reference
		variant->m_dataPtr = m_module->m_operatorMgr.createDataPtrToConst(opValue);
		if (!variant->m_dataPtr.m_p)
			return false;

		opType = opType->getDataPtrType(TypeKind_DataRef, ConstKind_Const | PtrTypeFlag_Safe);
	}

	variant->m_type = opType;
	return true;
}

bool
Cast_Variant::llvmCast(
	const Value& rawOpValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(type->getTypeKind() == TypeKind_Variant);

	bool result;

	Value opValue;

	Type* opType = rawOpValue.getType();
	Closure* closure = rawOpValue.getClosure();
	if (closure) {
		opType = closure->getClosureType(opType);
		if (!opType)
			return false;

		result = m_module->m_operatorMgr.castOperator(rawOpValue, opType, &opValue);
		if (!result)
			return false;
	} else if (
		(opType->getTypeKindFlags() & TypeKindFlag_DataPtr) &&
		((DataPtrType*)opType)->getPtrKind() == DataPtrKind_Lean
	) {
		opType = ((DataPtrType*)opType)->getTargetType()->getDataPtrType(
			opType->getTypeKind(),
			opType->getFlags() & PtrTypeFlag_All & ~PtrTypeFlag_PtrKindMask
		);

		m_module->m_operatorMgr.castOperator(rawOpValue, opType, &opValue);
	} else if (opType->getSize() <= Variant::DataSize) {
		opValue = rawOpValue;
	} else { // store it as reference
		result = m_module->m_operatorMgr.gcHeapAllocate(opType, &opValue);
		if (!result)
			return false;

		Value ptrValue;
		m_module->m_llvmIrBuilder.createExtractValue(opValue, 0, NULL, &ptrValue);
		m_module->m_llvmIrBuilder.createBitCast(ptrValue, opType->getDataPtrType(DataPtrKind_Thin), &ptrValue);
		m_module->m_llvmIrBuilder.createStore(rawOpValue, ptrValue);
		opType = opType->getDataPtrType(TypeKind_DataRef, ConstKind_Const | PtrTypeFlag_Safe);
	}

	Value opTypeValue(&opType, m_module->m_typeMgr.getStdType(StdType_ByteThinPtr));
	Value variantValue;
	Value castValue;

	m_module->m_llvmIrBuilder.createAlloca(type, NULL, &variantValue);
	m_module->m_llvmIrBuilder.createBitCast(variantValue, opType->getDataPtrType(DataPtrKind_Thin), &castValue);
	m_module->m_llvmIrBuilder.createStore(opValue, castValue);
	m_module->m_llvmIrBuilder.createLoad(variantValue, type, &variantValue);
	m_module->m_llvmIrBuilder.createInsertValue(variantValue, opTypeValue, VariantField_Type, type, resultValue);
	return true;
}

//..............................................................................

bool
Cast_FromVariant::constCast(
	const Value& opValue,
	Type* type,
	void* dst
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_Variant);
	Variant* variant = (Variant*)opValue.getConstData();

	if (!variant->m_type) {
		memset(dst, 0, type->getSize());
		return true;
	}

	if (variant->m_type->getSize() > Variant::DataSize)
		return err::fail("invalid variant type '%s'", variant->m_type->getTypeString().sz());

	// special case: jnc.Function -> FunctionPtrType

	if ((variant->m_type->getTypeKindFlags() & TypeKindFlag_ClassPtr) &&
		(type->getTypeKindFlags() & TypeKindFlag_FunctionPtr) &&
		(((ClassPtrType*)variant->m_type)->getTargetType()->getStdType() == StdType_Function)
	) {
		struct RtlFunction: jnc::IfaceHdr {
			Function* m_function;
		};

		RtlFunction* function = (RtlFunction*)variant->m_p;
		FunctionType* functionType1 = function->m_function->getType();
		FunctionType* functionType2 = ((FunctionPtrType*)type)->getTargetType();
		if (!functionType1->isEqual(functionType2)) { // not an exact match, bail
			setCastError(function->m_function, type);
			return false;
		}

		void* pfn = function->m_function->getMachineCode();
		if (((FunctionPtrType*)type)->getPtrKind() == FunctionPtrKind_Thin) {
			*(void**)dst = pfn;
			return true;
		}

		Value thinPtrValue(&pfn, functionType2->getFunctionPtrType(FunctionPtrKind_Thin));
		Value fatPtrValue;
		if (!m_module->m_operatorMgr.castOperator(thinPtrValue, type, &fatPtrValue))
			return false;

		ASSERT(fatPtrValue.getValueKind() == ValueKind_Const);
		memcpy(dst, fatPtrValue.getConstData(), type->getSize());
		return true;
	}

	Value tmpValue;
	tmpValue.createConst(variant, variant->m_type);

	bool result = m_module->m_operatorMgr.castOperator(&tmpValue, type);
	if (!result)
		return false;

	ASSERT(tmpValue.getValueKind() == ValueKind_Const);
	memcpy(dst, tmpValue.getConstData(), type->getSize());
	return true;
}

bool
Cast_FromVariant::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_Variant);

	if (type->getTypeKind() == TypeKind_FunctionPtr &&
		((FunctionPtrType*)type)->getPtrKind() != FunctionPtrKind_Thin
	) {
		bool result = ((FunctionPtrType*)type)->getTargetType()->ensureThin2FatClosureType(); // prepare for thin->fat at runtime
		if (!result)
			return false;
	}

	Value typeValue(&type, m_module->m_typeMgr.getStdType(StdType_ByteThinPtr));
	Value tmpValue;

	m_module->m_llvmIrBuilder.createAlloca(type, type->getDataPtrType(DataPtrKind_Thin), &tmpValue);
	Function* function = m_module->m_functionMgr.getStdFunction(StdFunc_DynamicCastVariant);
	bool result = m_module->m_operatorMgr.callOperator(function, opValue, typeValue, tmpValue);
	if (!result)
		return false;

	m_module->m_llvmIrBuilder.createLoad(tmpValue, type, resultValue);
	if (type->getFlags() & TypeFlag_GcRoot)
		m_module->m_gcShadowStackMgr.markGcRoot(tmpValue, type);

	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
