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
#include "jnc_ct_CastOp.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

CastKind
calcCastKindFromConstCast(
	ConstKind srcConstKind,
	ConstKind dstConstKind
) {
	static CastKind castKindTable[ConstKind__Count][ConstKind__Count] = {
		{	// ConstKind_None
			CastKind_Implicit,            // ConstKind_None
			CastKind_ImplicitCrossConst,  // ConstKind_Const
			CastKind_ImplicitCrossConst,  // ConstKind_MaybeConst
			CastKind_ImplicitCrossConst,  // ConstKind_AutoConstX
			CastKind_Implicit,            // ConstKind_ReadOnlyX
		},
		{	// ConstKind_Const
			CastKind_None,                // ConstKind_None
			CastKind_Implicit,            // ConstKind_Const
			CastKind_Implicit,            // ConstKind_MaybeConst
			CastKind_None,                // ConstKind_AutoConstX
			CastKind_None,                // ConstKind_ReadOnlyX
		},
		{	// ConstKind_MaybeConst
			CastKind_None,                // ConstKind_None
			CastKind_Implicit,            // ConstKind_Const
			CastKind_Implicit,            // ConstKind_MaybeConst
			CastKind_Implicit,            // ConstKind_AutoConstX
			CastKind_None,                // ConstKind_ReadOnlyX
		},
		{	// ConstKind_AutoConstX
			CastKind_None,                // ConstKind_None
			CastKind_Implicit,            // ConstKind_Const
			CastKind_Implicit,            // ConstKind_MaybeConst
			CastKind_Implicit,            // ConstKind_AutoConstX
			CastKind_None,                // ConstKind_ReadOnlyX
		},
		{	// ConstKind_ReadOnlyX
			CastKind_Implicit,            // ConstKind_None
			CastKind_ImplicitCrossConst,  // ConstKind_Const
			CastKind_ImplicitCrossConst,  // ConstKind_MaybeConst
			CastKind_ImplicitCrossConst,  // ConstKind_AutoConstX
			CastKind_Implicit,            // ConstKind_ReadOnlyX
		},
	};

	size_t srcIdx = srcConstKind >> PtrTypeFlag__ConstKindBit;
	size_t dstIdx = dstConstKind >> PtrTypeFlag__ConstKindBit;
	ASSERT(srcIdx < ConstKind__Count && dstIdx < ConstKind__Count);
	return castKindTable[srcIdx][dstIdx];
}

static
inline
sl::String
getConstTypeString(Type* type) {
	sl::String string = type->getTypeStringPrefix() + " const";

	const sl::String& suffix = type->getTypeStringSuffix();
	if (!suffix.isEmpty()) {
		string.appendCu(' ');
		string += suffix;
	}

	return string;
}

void
setCastError(
	const Value& opValue,
	Type* dstType,
	CastKind castKind
) {
	const char* format;

	switch (castKind) {
	case CastKind_Explicit:
		format = "explicit cast is needed to convert from '%s' to '%s'";
		break;

	case CastKind_Dynamic:
		format = "dynamic cast is needed to convert from '%s' to '%s'";
		break;

	default:
		format = "cannot convert from '%s' to '%s'";
		break;
	}

	sl::StringRef opValueString;
	ValueKind valueKind = opValue.getValueKind();
	switch (valueKind) {
	case ValueKind_Void:
		opValueString = "void";
		break;

	case ValueKind_Null:
		opValueString = "null";
		break;

	case ValueKind_FunctionOverload:
		opValueString = opValue.getFunctionOverload()->getItemName();
		break;

	default:
		opValueString = opValue.getValueKind() == ValueKind_Const ?
			getConstTypeString(opValue.getType()) :
			opValue.getClosureAwareType()->getTypeString();
	}

	err::setError(format, opValueString.sz(), dstType->getTypeString().sz());
}

void
setUnsafeCastError(
	Type* srcType,
	Type* dstType
) {
	err::setError(
		"'%s' to '%s' cast is only permitted in unsafe regions",
		srcType->getTypeString().sz(),
		dstType->getTypeString().sz()
	);
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

bool
castOperator(
	Module* module,
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	return module->m_operatorMgr.castOperator(opValue, type, resultValue);
}

//..............................................................................

CastOperator::CastOperator() {
	m_module = Module::getCurrentConstructedModule();
	ASSERT(m_module);

	m_opFlags = 0;
}

bool
CastOperator::cast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	if (opValue.getValueKind() != ValueKind_Const)
		return llvmCast(opValue, type, resultValue);

	if (type->getTypeKind() == TypeKind_Void) {
		resultValue->setVoid(m_module);
		return true;
	}

	return constCastImpl(opValue, type, resultValue);
}

bool
CastOperator::checkConstCast(
	Type* srcType,
	Type* dstType
) {
	uint_t typeKindFlags = srcType->getTypeKindFlags() & dstType->getTypeKindFlags();
	ASSERT((typeKindFlags & TypeKindFlag_DataPtr) || (typeKindFlags & TypeKindFlag_ClassPtr));

	ConstKind srcConstKind = getConstKindFromFlags(srcType->getFlags());
	ConstKind dstConstKind = getConstKindFromFlags(dstType->getFlags());

	if (calcCastKindFromConstCast(srcConstKind, dstConstKind) ||
		m_module->m_operatorMgr.isUnsafeRgn()
	)
		return true;

	setUnsafeCastError(srcType, dstType);
	return false;
}

//..............................................................................

CastKind
Cast_Typedef::getCastKind(
	const Value& opValue,
	Type* type
) {
	ASSERT(type->getTypeKind() == TypeKind_TypedefShadow);
	TypedefShadowType* shadowType = (TypedefShadowType*)type;
	return m_module->m_operatorMgr.getCastKind(opValue, shadowType->getActualType());
}

bool
Cast_Typedef::constCast(
	const Value& opValue,
	Type* type,
	void* dst
) {
	ASSERT(type->getTypeKind() == TypeKind_TypedefShadow);
	TypedefShadowType* shadowType = (TypedefShadowType*)type;

	Value value;
	bool result = m_module->m_operatorMgr.castOperator(opValue, shadowType->getActualType(), &value);
	if (!result)
		return false;

	if (value.getValueKind() == ValueKind_Const) {
		ASSERT(type->getSize() == value.getType()->getSize());
		memcpy(dst, value.getConstData(), type->getSize());
	}

	return true;
}

bool
Cast_Typedef::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(type->getTypeKind() == TypeKind_TypedefShadow);
	TypedefShadowType* shadowType = (TypedefShadowType*)type;
	return m_module->m_operatorMgr.castOperator(opValue, shadowType->getActualType(), resultValue);
}

//..............................................................................

bool
Cast_Copy::constCast(
	const Value& opValue,
	Type* type,
	void* dst
) {
	ASSERT(opValue.getType()->getSize() == type->getSize());
	memcpy(dst, opValue.getConstData(), type->getSize());
	return true;
}

bool
Cast_Copy::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	m_module->m_llvmIrBuilder.createBitCast(opValue, type, resultValue);
	return true;
}

//..............................................................................

CastKind
Cast_Master::getCastKind(
	const Value& rawOpValue,
	Type* type
) {
	if (!rawOpValue.getType())
		return CastKind_None;

	CastOperator* op = getCastOperator(rawOpValue, type);
	if (!op)
		return CastKind_None;

	Value opValue = rawOpValue;

	uint_t opFlags = op->getOpFlags();
	if (opFlags != m_opFlags) {
		bool result = m_module->m_operatorMgr.prepareOperandType(&opValue, opFlags);
		if (!result)
			return CastKind_None;
	}

	return op->getCastKind(opValue, type);
}

bool
Cast_Master::cast(
	const Value& rawOpValue,
	Type* type,
	Value* resultValue
) {
	CastOperator* op = getCastOperator(rawOpValue, type);
	if (!op) {
		setCastError(rawOpValue, type);
		return false;
	}

	Value opValue = rawOpValue;

	uint_t opFlags = op->getOpFlags();
	if (opFlags != m_opFlags) {
		bool result = m_module->m_operatorMgr.prepareOperand(&opValue, opFlags);
		if (!result)
			return false;
	}

	return op->cast(opValue, type, resultValue);
}

//..............................................................................

CastKind
Cast_SuperMaster::getCastKind(
	const Value& rawOpValue,
	Type* type
) {
	if (!rawOpValue.getType())
		return CastKind_None;

	CastOperator* operator1 = NULL;
	CastOperator* operator2 = NULL;
	Type* intermediateType = NULL;

	bool result = getCastOperators(
		rawOpValue,
		type,
		&operator1,
		&operator2,
		&intermediateType
	);

	if (!result)
		return CastKind_None;

	ASSERT(operator1);

	Value opValue = rawOpValue;

	uint_t opFlags1 = operator1->getOpFlags();
	if (opFlags1 != m_opFlags) {
		result = m_module->m_operatorMgr.prepareOperandType(&opValue, opFlags1);
		if (!result)
			return CastKind_None;
	}

	if (!operator2)
		return operator1->getCastKind(opValue, type);

	CastKind castKind1 = operator1->getCastKind(opValue, intermediateType);
	CastKind castKind2 = operator2->getCastKind(intermediateType, type);
	return AXL_MIN(castKind1, castKind2);
}

bool
Cast_SuperMaster::cast(
	const Value& rawOpValue,
	Type* type,
	Value* resultValue
) {
	CastOperator* operator1 = NULL;
	CastOperator* operator2 = NULL;
	Type* intermediateType = NULL;

	bool result = getCastOperators(
		rawOpValue,
		type,
		&operator1,
		&operator2,
		&intermediateType
	);

	if (!result) {
		setCastError(rawOpValue, type);
		return false;
	}

	ASSERT(operator1);

	Value opValue = rawOpValue;

	uint_t opFlags1 = operator1->getOpFlags();
	if (opFlags1 != m_opFlags) {
		bool result = m_module->m_operatorMgr.prepareOperand(&opValue, opFlags1);
		if (!result)
			return false;
	}

	if (!operator2)
		return operator1->cast(opValue, type, resultValue);

	Value tmpValue;
	return
		operator1->cast(opValue, intermediateType, &tmpValue) &&
		operator2->cast(tmpValue, type, resultValue);
}

//..............................................................................

} // namespace ct
} // namespace jnc
