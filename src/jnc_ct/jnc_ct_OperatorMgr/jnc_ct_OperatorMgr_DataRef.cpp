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
#include "jnc_ct_LeanDataPtrValidator.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace rtl {

bool
tryCheckDataPtrRangeIndirect(
	const void* p,
	size_t size,
	DataPtrValidator* validator
);

} // namespace rtl

namespace ct {

//..............................................................................

bool
OperatorMgr::prepareDataPtr(
	const Value& value,
	Value* resultValue
) {
	ASSERT(value.getType()->getTypeKind() == TypeKind_DataPtr || value.getType()->getTypeKind() == TypeKind_DataRef);

	bool result = checkDataPtrRange(value);
	if (!result)
		return false;

	DataPtrType* type = (DataPtrType*)value.getType();
	DataPtrKind ptrKind = type->getPtrKind();
	DataPtrType* resultType = type->getTargetType()->getDataPtrType(DataPtrKind_Thin);

	switch (ptrKind) {
	case DataPtrKind_Thin:
	case DataPtrKind_Lean:
		resultValue->overrideType(value, resultType);
		break;

	case DataPtrKind_Normal:
		if (value.getValueKind() == ValueKind_Const) {
			void* p = ((DataPtr*)value.getConstData())->m_p;
			resultValue->createConst(&p, resultType);
		} else {
			m_module->m_llvmIrBuilder.createExtractValue(value, 0, NULL, resultValue);
			m_module->m_llvmIrBuilder.createBitCast(*resultValue, resultType, resultValue);
		}
		break;

	default:
		ASSERT(false);
	}

	return true;
}

bool
OperatorMgr::loadDataRef(
	const Value& opValue,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_DataPtr);

	bool result;

	DataPtrType* type = (DataPtrType*)opValue.getType();
	Type* targetType = type->getTargetType();
	uint_t typeFlags = type->getFlags();

	if (opValue.getValueKind() != ValueKind_Const) {
		Value ptrValue;
		result = prepareDataPtr(opValue, &ptrValue);
		if (!result)
			return false;

		m_module->m_llvmIrBuilder.createLoad(
			ptrValue,
			targetType,
			resultValue,
			(typeFlags & PtrTypeFlag_Volatile) != 0
		);
	} else {
		const void* p;

		DataPtrKind ptrKind = type->getPtrKind();
		if (ptrKind != DataPtrKind_Normal)
			p = *(void**)opValue.getConstData();
		else {
			DataPtr* ptr = (DataPtr*)opValue.getConstData();
			result = rtl::tryCheckDataPtrRangeIndirect(ptr->m_p, targetType->getSize(), ptr->m_validator);
			if (!result)
				return false;

			p = ptr->m_p;
		}

		resultValue->createConst(p, targetType);
	}

	if ((typeFlags & PtrTypeFlag_BigEndian) && targetType->getSize() >= 2)
		swapByteOrder(resultValue);

	if (typeFlags & PtrTypeFlag_BitField) {
		result = extractBitField(
			*resultValue,
			targetType,
			type->getBitOffset(),
			type->getBitCount(),
			resultValue
		);

		if (!result)
			return false;
	}

	return true;
}

bool
OperatorMgr::storeDataRef(
	const Value& dstValue,
	const Value& rawSrcValue
) {
	ASSERT(dstValue.getType()->getTypeKindFlags() & TypeKindFlag_DataPtr);

	bool result;

	DataPtrType* dstType = (DataPtrType*)dstValue.getType();
	uint_t dstTypeFlags = dstType->getFlags();

	if (dstType->getFlags() & PtrTypeFlag_ConstKindMask)
		return err::fail(
			dstType->getConstKind() == ConstKind_Const ?
				"cannot store into const location" :
				"cannot store into possibly const location"
		);

	Type* targetType = dstType->getTargetType();
	Value srcValue;
	Value bfShadowValue;

	result =
		checkCastKind(rawSrcValue, targetType) &&
		castOperator(rawSrcValue, targetType, &srcValue);

	if (!result)
		return false;

	if (!m_module->hasCodeGen())
		return true;

	bool isSwapByteOrderNeeded = (dstTypeFlags & PtrTypeFlag_BigEndian) && targetType->getSize() >= 2;

	if (srcValue.getValueKind() != ValueKind_Const ||
		dstValue.getValueKind() != ValueKind_Const) {
		Value ptrValue;
		result = prepareDataPtr(dstValue, &ptrValue);
		if (!result)
			return false;

		if (dstTypeFlags & PtrTypeFlag_BitField) {
			m_module->m_llvmIrBuilder.createLoad(
				ptrValue,
				targetType,
				&bfShadowValue,
				(dstType->getFlags() & PtrTypeFlag_Volatile) != 0
			);

			if (isSwapByteOrderNeeded)
				swapByteOrder(&bfShadowValue);

			result = mergeBitField(
				srcValue,
				bfShadowValue,
				targetType,
				dstType->getBitOffset(),
				dstType->getBitCount(),
				&srcValue
			);

			if (!result)
				return false;
		}

		if (isSwapByteOrderNeeded)
			swapByteOrder(&srcValue);

		m_module->m_llvmIrBuilder.createStore(
			srcValue,
			ptrValue,
			(dstType->getFlags() & PtrTypeFlag_Volatile) != 0
		);
	} else {
		void* p;

		DataPtrKind ptrKind = dstType->getPtrKind();
		if (ptrKind != DataPtrKind_Normal)
			p = *(void**)dstValue.getConstData();
		else {
			DataPtr* ptr = (DataPtr*)dstValue.getConstData();
			result = rtl::tryCheckDataPtrRangeIndirect(ptr->m_p, targetType->getSize(), ptr->m_validator);
			if (!result)
				return false;

			p = ptr->m_p;
		}

		if (dstTypeFlags & PtrTypeFlag_BitField) {
			bfShadowValue.createConst(p, targetType);
			if (isSwapByteOrderNeeded)
				swapByteOrder(&bfShadowValue);

			result = mergeBitField(
				srcValue,
				bfShadowValue,
				targetType,
				dstType->getBitOffset(),
				dstType->getBitCount(),
				&srcValue
			);

			if (!result)
				return false;
		}

		if (isSwapByteOrderNeeded)
			swapByteOrder(&srcValue);

		memcpy(p, srcValue.getConstData(), targetType->getSize());
	}

	return true;
}

// for bit fields, a unit is a sequence of bits -- casts to bool or enum must not be applied to the whole of it

Type*
OperatorMgr::getBitFieldUnitType(Type* baseType) {
	switch (baseType->getSize()) {
	case 1:
		return m_module->m_typeMgr.getPrimitiveType(TypeKind_Int8_u);
	case 2:
		return m_module->m_typeMgr.getPrimitiveType(TypeKind_Int16_u);
	case 4:
		return m_module->m_typeMgr.getPrimitiveType(TypeKind_Int32_u);
	default:
		ASSERT(baseType->getSize() == 8);
		return m_module->m_typeMgr.getPrimitiveType(TypeKind_Int64_u);
	}
}

bool
OperatorMgr::extractBitField(
	const Value& rawValue,
	Type* baseType,
	uint_t bitOffset,
	uint_t bitCount,
	Value* resultValue
) {
	Value bitOffsetValue(
		bitOffset,
		m_module->m_typeMgr.getPrimitiveType(
			baseType->getSize() <= 4 ?
			TypeKind_Int32_u :
			TypeKind_Int64_u
		)
	);

	return extractBitField(rawValue, baseType, bitOffsetValue, bitCount, resultValue);
}

bool
OperatorMgr::extractBitField(
	const Value& rawValue,
	Type* baseType,
	const Value& bitOffsetValue,
	uint_t bitCount,
	Value* resultValue
) {
	bool result;

	TypeKind typeKind = baseType->getSize() <= 4 ? TypeKind_Int32_u : TypeKind_Int64_u;
	Type* type = m_module->m_typeMgr.getPrimitiveType(typeKind);
	int64_t mask = (uint64_t)-1 >> (64 - bitCount);

	Value value(rawValue, getBitFieldUnitType(baseType));
	Value maskValue(mask, type);

	result =
		binaryOperator(BinOpKind_Shr, &value, bitOffsetValue) &&
		binaryOperator(BinOpKind_BwAnd, &value, maskValue);

	if (!result)
		return false;

	if (!(baseType->getTypeKindFlags() & TypeKindFlag_Unsigned)) { // extend with sign bit
		int64_t signBit = (int64_t) 1 << (bitCount - 1);

		Value signBitValue(signBit, type);
		Value oneValue(1, type);

		Value signExtValue;
		result =
			binaryOperator(BinOpKind_BwAnd, &signBitValue, value) &&
			binaryOperator(BinOpKind_Sub, signBitValue, oneValue, &signExtValue) &&
			unaryOperator(UnOpKind_BwNot, &signExtValue) &&
			binaryOperator(BinOpKind_BwOr, &value, signExtValue);

		if (!result)
			return false;
	}

	return castOperator(value, baseType, resultValue);
}

bool
OperatorMgr::mergeBitField(
	const Value& rawValue,
	const Value& rawShadowValue,
	Type* baseType,
	uint_t bitOffset,
	uint_t bitCount,
	Value* resultValue
) {
	bool result;

	TypeKind typeKind = baseType->getSize() <= 4 ? TypeKind_Int32_u : TypeKind_Int64_u;
	Type* type = m_module->m_typeMgr.getPrimitiveType(typeKind);
	int64_t mask = (uint64_t)-1 >> (64 - bitCount) << bitOffset;

	Type* unitType = getBitFieldUnitType(baseType);
	Value value(rawValue, unitType);
	Value shadowValue(rawShadowValue, unitType);
	Value maskValue(mask, type);
	Value offsetValue(bitOffset, type);

	result =
		binaryOperator(BinOpKind_Shl, &value, offsetValue) &&
		binaryOperator(BinOpKind_BwAnd, value, maskValue, resultValue);

	if (!result)
		return false;

	mask = ~mask;
	maskValue.setConstInt64(mask, type);

	result =
		binaryOperator(BinOpKind_BwAnd, &shadowValue, maskValue) &&
		binaryOperator(BinOpKind_BwOr, &value, shadowValue) &&
		castOperator(value, unitType, resultValue);

	if (!result)
		return false;

	resultValue->overrideType(baseType);
	return true;
}

void
OperatorMgr::makeLeanDataPtr(
	const Value& value,
	Value* resultValue
) {
	ASSERT(
		value.getType()->getTypeKindFlags() & TypeKindFlag_DataPtr &&
		((DataPtrType*)value.getType())->getPtrKind() == DataPtrKind_Normal);

	DataPtrType* ptrType = ((DataPtrType*)value.getType());
	uint_t flags = ptrType->getFlags() & PtrTypeFlag_All & ~PtrTypeFlag_PtrKindMask | DataPtrKind_Lean;
	ptrType = ptrType->getTargetType()->getDataPtrType(flags);
	Type* validatorType = m_module->m_typeMgr.getStdType(StdType_DataPtrValidatorPtr);

	Value ptrValue;
	Value validatorValue;
	m_module->m_llvmIrBuilder.createExtractValue(value, 0, NULL, &ptrValue);
	m_module->m_llvmIrBuilder.createExtractValue(value, 1, validatorType, &validatorValue);
	m_module->m_llvmIrBuilder.createBitCast(ptrValue, ptrType, &ptrValue);
	resultValue->setLeanDataPtr(ptrValue.getLlvmValue(), ptrType, validatorValue);
}

//..............................................................................

} // namespace ct
} // namespace jnc
