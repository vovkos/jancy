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
#include "jnc_ct_CastOp_Struct.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

CastKind
Cast_Struct::getCastKind(
	const Value& opValue,
	Type* type
) {
	if (opValue.getType()->getTypeKind() == TypeKind_Struct) {
		StructType* srcStructType = (StructType*)opValue.getType();
		if (srcStructType->findBaseTypeTraverse(type))
			return CastKind_Implicit;
	}

	ASSERT(type->getTypeKind() == TypeKind_Struct);
	StructType* structType = (StructType*)type;
	if (structType->isAdapter()) // adapters have no constructors; reinterpret the origin or cast to the adapted type
		return opValue.getType()->isEqual(structType->getAdapterOriginType()) ?
			CastKind_Implicit :
			m_module->m_operatorMgr.getCastKind(opValue, structType->getBaseTypeArray()[0]->getType());

	OverloadableFunction constructor = structType->getConstructor();
	if (!constructor || m_recursionStopper)
		return CastKind_None;

	CastKind castKind = CastKind_None;
	Value argValueArray[2];
	argValueArray[0].setType(structType->getDataPtrType());
	argValueArray[1] = opValue;

	m_recursionStopper = true;

	if (constructor->getItemKind() == ModuleItemKind_FunctionOverload)
		constructor.getFunctionOverload()->chooseOverload(argValueArray, 2, &castKind);
	else
		castKind = m_module->m_operatorMgr.getArgCastKind(constructor.getFunction()->getType(), argValueArray, 2);

	m_recursionStopper = false;
	return AXL_MIN(castKind, CastKind_ImplicitCrossFamily);
}

bool
Cast_Struct::constCast(
	const Value& opValue,
	Type* type,
	void* dst
) {
	if (opValue.getType()->getTypeKind() != TypeKind_Struct)
		return false;

	StructType* srcStructType = (StructType*)opValue.getType();
	if (((StructType*)type)->isAdapter()) { // same layout as the adapted type
		if (srcStructType->isEqual(((StructType*)type)->getAdapterOriginType())) {
			memcpy(dst, opValue.getConstData(), type->getSize());
			return true;
		}

		type = ((StructType*)type)->getBaseTypeArray()[0]->getType();
	}

	BaseTypeCoord coord;
	bool result = srcStructType->findBaseTypeTraverse(type, &coord);
	if (!result)
		return false;

	memcpy(dst, (char*)opValue.getConstData() + coord.m_offset, type->getSize());
	return true;
}

bool
Cast_Struct::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	bool result;

	if (opValue.getType()->getTypeKind() == TypeKind_Struct) {
		StructType* srcStructType = (StructType*)opValue.getType();

		BaseTypeCoord coord;
		result = srcStructType->findBaseTypeTraverse(type, &coord);
		if (result) {
			Value structValue = opValue;
			if (srcStructType->isAdapter()) { // LLVM type of an adapter may be nested differently
				Type* baseType = srcStructType->getBaseTypeArray()[0]->getType();
				Value tmpValue;
				Value tmpValue2;
				m_module->m_llvmIrBuilder.createAlloca(baseType, NULL, &tmpValue);
				m_module->m_llvmIrBuilder.createBitCast(tmpValue, srcStructType->getDataPtrType(DataPtrKind_Thin), &tmpValue2);
				m_module->m_llvmIrBuilder.createStore(opValue, tmpValue2);
				m_module->m_llvmIrBuilder.createLoad(tmpValue, baseType, &structValue);
			}

			if (coord.m_llvmIndexArray.isEmpty())
				*resultValue = std::move(structValue);
			else
				m_module->m_llvmIrBuilder.createExtractValue(
					structValue,
					coord.m_llvmIndexArray,
					coord.m_llvmIndexArray.getCount(),
					type,
					resultValue
				);

			return true;
		}
	}

	ASSERT(type->getTypeKind() == TypeKind_Struct);
	StructType* structType = (StructType*)type;
	if (structType->isAdapter()) { // reinterpret the origin or cast to the adapted type; then reinterpret via memory
		Type* srcType;
		Value srcValue;

		if (opValue.getType()->isEqual(structType->getAdapterOriginType())) {
			srcType = opValue.getType();
			srcValue = opValue;
		} else {
			srcType = structType->getBaseTypeArray()[0]->getType();
			result = m_module->m_operatorMgr.castOperator(opValue, srcType, &srcValue);
			if (!result)
				return false;
		}

		Value tmpValue;
		Value srcPtrValue;
		m_module->m_llvmIrBuilder.createAlloca(type, NULL, &tmpValue);
		m_module->m_llvmIrBuilder.createBitCast(tmpValue, srcType->getDataPtrType(DataPtrKind_Thin), &srcPtrValue);
		m_module->m_llvmIrBuilder.createStore(srcValue, srcPtrValue);
		m_module->m_llvmIrBuilder.createLoad(tmpValue, type, resultValue);
		return true;
	}

	OverloadableFunction constructor = structType->getConstructor();
	if (!constructor) {
		setCastError(opValue, type);
		return false;
	}

	if (m_recursionStopper) {
		setCastError(opValue, type);
		return false;
	}

	m_recursionStopper = true;

	Variable* tmpVariable = m_module->m_variableMgr.createSimpleStackVariable("tmpStruct", type);

	result =
		m_module->m_operatorMgr.callOperator(constructor, tmpVariable, opValue) &&
		m_module->m_operatorMgr.loadDataRef(tmpVariable, resultValue);

	m_recursionStopper = false;
	return result;
}

//..............................................................................

} // namespace ct
} // namespace jnc
