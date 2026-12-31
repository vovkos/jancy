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
#include "jnc_ct_Module.h"
#include "jnc_ct_ArrayType.h"
#include "jnc_ct_LeanDataPtrValidator.h"

namespace jnc {
namespace ct {

//..............................................................................

OperatorMgr::OperatorMgr() {
	m_module = Module::getCurrentConstructedModule();
	ASSERT(m_module);

	// operator tables

	memset(m_unaryOperatorTable, 0, sizeof(m_unaryOperatorTable));
	memset(m_binaryOperatorTable, 0, sizeof(m_binaryOperatorTable));
	memset(m_castOperatorTable, 0, sizeof(m_castOperatorTable));

	// unary arithmetics

	m_unaryOperatorTable[UnOpKind_Plus]     = &m_unOp_Plus;
	m_unaryOperatorTable[UnOpKind_Minus]    = &m_unOp_Minus;
	m_unaryOperatorTable[UnOpKind_BwNot]    = &m_unOp_BwNot;
	m_unaryOperatorTable[UnOpKind_LogNot]   = &m_unOp_LogNot;

	// pointer operators

	m_unaryOperatorTable[UnOpKind_Addr]     = &m_unOp_Addr;
	m_unaryOperatorTable[UnOpKind_Indir]    = &m_unOp_Indir;
	m_unaryOperatorTable[UnOpKind_Ptr]      = &m_unOp_Ptr;

	// increment operators

	m_unOp_Inc.m_opKind = UnOpKind_Inc;
	m_unOp_Dec.m_opKind = UnOpKind_Dec;
	m_unOp_PostInc.m_opKind = UnOpKind_PostInc;
	m_unOp_PostDec.m_opKind = UnOpKind_PostDec;

	m_unaryOperatorTable[UnOpKind_Inc]   = &m_unOp_Inc;
	m_unaryOperatorTable[UnOpKind_Dec]   = &m_unOp_Dec;
	m_unaryOperatorTable[UnOpKind_PostInc]  = &m_unOp_PostInc;
	m_unaryOperatorTable[UnOpKind_PostDec]  = &m_unOp_PostDec;

	// binary arithmetics

	m_binaryOperatorTable[BinOpKind_Add]    = &m_binOp_Add;
	m_binaryOperatorTable[BinOpKind_Sub]    = &m_binOp_Sub;
	m_binaryOperatorTable[BinOpKind_Mul]    = &m_binOp_Mul;
	m_binaryOperatorTable[BinOpKind_Div]    = &m_binOp_Div;
	m_binaryOperatorTable[BinOpKind_Mod]    = &m_binOp_Mod;
	m_binaryOperatorTable[BinOpKind_Shl]    = &m_binOp_Shl;
	m_binaryOperatorTable[BinOpKind_Shr]    = &m_binOp_Shr;
	m_binaryOperatorTable[BinOpKind_BwAnd]  = &m_binOp_BwAnd;
	m_binaryOperatorTable[BinOpKind_BwXor]  = &m_binOp_BwXor;
	m_binaryOperatorTable[BinOpKind_BwOr]   = &m_binOp_BwOr;
	m_binaryOperatorTable[BinOpKind_At]     = &m_binOp_At;

	// binary logic operators

	m_binaryOperatorTable[BinOpKind_LogAnd] = &m_binOp_LogAnd;
	m_binaryOperatorTable[BinOpKind_LogOr]  = &m_binOp_LogOr;

	// comparison operators

	m_binaryOperatorTable[BinOpKind_Eq]       = &m_binOp_Eq;
	m_binaryOperatorTable[BinOpKind_Ne]       = &m_binOp_Ne;
	m_binaryOperatorTable[BinOpKind_Lt]       = &m_binOp_Lt;
	m_binaryOperatorTable[BinOpKind_Le]       = &m_binOp_Le;
	m_binaryOperatorTable[BinOpKind_Gt]       = &m_binOp_Gt;
	m_binaryOperatorTable[BinOpKind_Ge]       = &m_binOp_Ge;
	m_binaryOperatorTable[BinOpKind_Match]    = &m_binOp_Match;
	m_binaryOperatorTable[BinOpKind_NotMatch] = &m_binOp_NotMatch;

	// indexing operator

	m_binaryOperatorTable[BinOpKind_Idx] = &m_binOp_Idx;

	// assignment operators

	m_binOp_AddAssign.m_opKind = BinOpKind_AddAssign;
	m_binOp_SubAssign.m_opKind = BinOpKind_SubAssign;
	m_binOp_MulAssign.m_opKind = BinOpKind_MulAssign;
	m_binOp_DivAssign.m_opKind = BinOpKind_DivAssign;
	m_binOp_ModAssign.m_opKind = BinOpKind_ModAssign;
	m_binOp_ShlAssign.m_opKind = BinOpKind_ShlAssign;
	m_binOp_ShrAssign.m_opKind = BinOpKind_ShrAssign;
	m_binOp_AndAssign.m_opKind = BinOpKind_AndAssign;
	m_binOp_XorAssign.m_opKind = BinOpKind_XorAssign;
	m_binOp_OrAssign.m_opKind  = BinOpKind_OrAssign;
	m_binOp_AtAssign.m_opKind  = BinOpKind_AtAssign;

	m_binaryOperatorTable[BinOpKind_Assign]    = &m_binOp_Assign;
	m_binaryOperatorTable[BinOpKind_RefAssign] = &m_binOp_RefAssign;
	m_binaryOperatorTable[BinOpKind_AddAssign] = &m_binOp_AddAssign;
	m_binaryOperatorTable[BinOpKind_SubAssign] = &m_binOp_SubAssign;
	m_binaryOperatorTable[BinOpKind_MulAssign] = &m_binOp_MulAssign;
	m_binaryOperatorTable[BinOpKind_DivAssign] = &m_binOp_DivAssign;
	m_binaryOperatorTable[BinOpKind_ModAssign] = &m_binOp_ModAssign;
	m_binaryOperatorTable[BinOpKind_ShlAssign] = &m_binOp_ShlAssign;
	m_binaryOperatorTable[BinOpKind_ShrAssign] = &m_binOp_ShrAssign;
	m_binaryOperatorTable[BinOpKind_AndAssign] = &m_binOp_AndAssign;
	m_binaryOperatorTable[BinOpKind_XorAssign] = &m_binOp_XorAssign;
	m_binaryOperatorTable[BinOpKind_OrAssign]  = &m_binOp_OrAssign;
	m_binaryOperatorTable[BinOpKind_AtAssign]  = &m_binOp_AtAssign;

	// cast operators

	m_stdCastOperatorTable[StdCast_Copy] = &m_cast_Copy;
	m_stdCastOperatorTable[StdCast_PtrFromInt] = &m_cast_PtrFromInt;
	m_stdCastOperatorTable[StdCast_Int] = &m_cast_Int;
	m_stdCastOperatorTable[StdCast_Fp] = &m_cast_Fp;
	m_stdCastOperatorTable[StdCast_FromVariant] = &m_cast_FromVariant;

	for (size_t i = 0; i < TypeKind__Count; i++)
		m_castOperatorTable[i] = &m_cast_Default;

	m_castOperatorTable[TypeKind_Bool1] = &m_cast_Bool;
	m_castOperatorTable[TypeKind_Bool8] = &m_cast_Bool;

	for (size_t i = TypeKind_Int8; i <= TypeKind_Int64_u; i++)
		m_castOperatorTable[i] = &m_cast_Int;

	m_castOperatorTable[TypeKind_Void]          = &m_cast_Void;
	m_castOperatorTable[TypeKind_Float]         = &m_cast_Fp;
	m_castOperatorTable[TypeKind_Double]        = &m_cast_Fp;
	m_castOperatorTable[TypeKind_Variant]       = &m_cast_Variant;
	m_castOperatorTable[TypeKind_String]        = &m_cast_String;
	m_castOperatorTable[TypeKind_Array]         = &m_cast_Array;
	m_castOperatorTable[TypeKind_Enum]          = &m_cast_Enum;
	m_castOperatorTable[TypeKind_Struct]        = &m_cast_Struct;
	m_castOperatorTable[TypeKind_DataPtr]       = &m_cast_DataPtr;
	m_castOperatorTable[TypeKind_DataRef]       = &m_cast_DataRef;
	m_castOperatorTable[TypeKind_ClassPtr]      = &m_cast_ClassPtr;
	m_castOperatorTable[TypeKind_ClassRef]      = &m_cast_ClassRef;
	m_castOperatorTable[TypeKind_FunctionPtr]   = &m_cast_FunctionPtr;
	m_castOperatorTable[TypeKind_FunctionRef]   = &m_cast_FunctionRef;
	m_castOperatorTable[TypeKind_PropertyPtr]   = &m_cast_PropertyPtr;
	m_castOperatorTable[TypeKind_PropertyRef]   = &m_cast_PropertyRef;
	m_castOperatorTable[TypeKind_TypedefShadow] = &m_cast_Typedef;

	m_unsafeEnterCount = 0;
}

void
OperatorMgr::clear() {
	m_unsafeEnterCount = 0;
}

void
OperatorMgr::captureFunctionCompileContext(FunctionCompileContext* context) {
	context->m_unsafeEnterCount = m_unsafeEnterCount;
	m_unsafeEnterCount = 0;
}

void
OperatorMgr::restoreFunctionCompileContext(FunctionCompileContext* context) {
	m_unsafeEnterCount = context->m_unsafeEnterCount;
}

DerivableType*
OperatorMgr::getOverloadedOperatorCandidateType(const Value& opValue) {
	Value opTypeValue;
	bool result = prepareOperandType(opValue, &opTypeValue);
	if (!result)
		return NULL;

	Type* opType = opTypeValue.getType();
	uint_t opTypeKindFlags = opType->getTypeKindFlags();

	return
		(opTypeKindFlags & TypeKindFlag_ClassPtr) ? ((ClassPtrType*)opType)->getTargetType() :
		(opTypeKindFlags & TypeKindFlag_Derivable) ? (DerivableType*)opType :
		NULL;
}

ConstBool
OperatorMgr::getConstBool(const Value& value) {
	if (value.getValueKind() != ValueKind_Const)
		return ConstBool_Undefined;

	Value boolValue;
	bool result = castOperator(value, TypeKind_Bool1, &boolValue);
	if (!result || boolValue.getValueKind() != ValueKind_Const)
		return ConstBool_Undefined;

	return *(bool*)boolValue.getConstData() ? ConstBool_True : ConstBool_False;
}

bool
OperatorMgr::unaryOperator(
	UnOpKind opKind,
	const Value& rawOpValue,
	Value* resultValue
) {
	ASSERT((size_t)opKind < UnOpKind__Count);

	OverloadableFunction opFunc = getOverloadedUnaryOperator(opKind, rawOpValue);
	if (opFunc) {
		Value opFuncValue;

		return
			opFuncValue.trySetOverloadableFunction(opFunc) &&
			callOperator(opFuncValue, rawOpValue, resultValue);
	}

	Value opValue;
	Value unusedResultValue;

	if (!resultValue)
		resultValue = &unusedResultValue;

	UnaryOperator* op = m_unaryOperatorTable[opKind];
	ASSERT(op);

	bool result = prepareOperand(rawOpValue, &opValue, op->getOpFlags());
	if (!result)
		return false;

	if (opValue.getType()->getTypeKind() == TypeKind_Variant && opKind <= UnOpKind_Indir) {
		Function* function = m_module->m_functionMgr.getStdFunction(StdFunc_VariantUnaryOperator);
		Value opKindValue(opKind, m_module->m_typeMgr.getPrimitiveType(TypeKind_Int));
		return callOperator(function, opKindValue, opValue, resultValue);
	}

	return op->op(opValue, resultValue);
}

bool
OperatorMgr::binaryOperator(
	BinOpKind opKind,
	const Value& rawOpValue1,
	const Value& rawOpValue2,
	Value* resultValue
) {
	ASSERT((size_t)opKind < BinOpKind__Count);

	OverloadableFunction opFunc = getOverloadedBinaryOperator(opKind, rawOpValue1);
	if (opFunc) {
		if (opFunc->getFlags() & MulticastMethodFlag_InaccessibleViaEventPtr) {
			Value opValue1;
			bool result = prepareOperandType(rawOpValue1, &opValue1);
			if (!result)
				return false;

			if (opValue1.getType()->getTypeKind() == TypeKind_ClassPtr &&
				(opValue1.getType()->getFlags() & PtrTypeFlag_Event)) {
				return err::fail("operator is inaccessible via 'event' pointer");
			}
		}

		Value opFuncValue;

		return
			opFuncValue.trySetOverloadableFunction(opFunc) &&
			callOperator(opFuncValue, rawOpValue1, rawOpValue2, resultValue);
	}

	Value opValue1;
	Value opValue2;
	Value unusedResultValue;

	if (!resultValue)
		resultValue = &unusedResultValue;

	BinaryOperator* op = m_binaryOperatorTable[opKind];
	ASSERT(op);

	bool result =
		prepareOperand(rawOpValue1, &opValue1, op->getOpFlags1()) &&
		prepareOperand(rawOpValue2, &opValue2, op->getOpFlags2());

	if (!result)
		return false;

	if (opKind <= BinOpKind_Ge &&
		(opValue1.getType()->getTypeKind() == TypeKind_Variant ||
		opValue2.getType()->getTypeKind() == TypeKind_Variant)) {
		StdFunc stdFunc = opKind >= BinOpKind_Eq && opKind <= BinOpKind_Ge ?
			StdFunc_VariantRelationalOperator :
			StdFunc_VariantBinaryOperator;

		Function* function = m_module->m_functionMgr.getStdFunction(stdFunc);
		Value opKindValue(opKind, m_module->m_typeMgr.getPrimitiveType(TypeKind_Int));
		return callOperator(function, opKindValue, opValue1, opValue2, resultValue);
	}

	return op->op(opValue1, opValue2, resultValue);
}

Type*
getConditionalNumericOperatorResultType(
	const Value& trueValue,
	Type* trueType,
	const Value& falseValue,
	Type* falseType
) {
	if (trueType->getTypeKind() == TypeKind_Enum &&
		(trueType->getFlags() & EnumTypeFlag_BitFlag) &&
		falseValue.isZero()
	)
		return trueType;

	if (falseType->getTypeKind() == TypeKind_Enum &&
		(falseType->getFlags() & EnumTypeFlag_BitFlag) &&
		trueValue.isZero()
	)
		return falseType;

	return getArithmeticOperatorResultType(trueType, falseType);
}

Type*
getConditionalOperandType(const Value& value) {
	Type* type = value.getType();
	Closure* closure = value.getClosure();
	if (closure)
		type = closure->getClosureType(type, PtrTypeFlag_All & ~PtrTypeFlag_Safe);
	else {
		switch (type->getTypeKind()) {
		case TypeKind_Array:
			type = ((ArrayType*)type)->getElementType()->getDataPtrType(value.getValueKind() == ValueKind_Const ? ConstKind_Const : 0);
			break;
		case TypeKind_FunctionRef:
			type = ((FunctionPtrType*)type)->getTargetType()->getFunctionPtrType(type->getFlags() & PtrTypeFlag_All & ~PtrTypeFlag_Safe);
			break;
		}
	}

	return type;
}

Type*
OperatorMgr::getConditionalOperatorResultType(
	const Value& trueValue,
	const Value& falseValue
) {
	Value trueTypeValue = getConditionalOperandType(trueValue);
	Value falseTypeValue = getConditionalOperandType(falseValue);

	bool result =
		prepareOperandType(&trueTypeValue, OpFlag_KeepEnum | OpFlag_ArrayRefToPtr) &&
		prepareOperandType(&falseTypeValue, OpFlag_KeepEnum | OpFlag_ArrayRefToPtr);

	if (!result)
		return NULL;

	Type* trueType = trueTypeValue.getType();
	Type* falseType = falseTypeValue.getType();

	Type* resultType =
		trueType->isEqual(falseType) ? trueType :
		trueValue.isNull() ? falseType : // null takes the type of the other operand
		(trueType->getTypeKindFlags() & falseType->getTypeKindFlags() & TypeKindFlag_Numeric) ?
			getConditionalNumericOperatorResultType(trueValue, trueType, falseValue, falseType) :
			getCastKind(falseValue, trueType) ? // prefer true-type unless can't cast to true-type
				trueType :
				falseType;

	return decayPtrType(resultType);
}

bool
OperatorMgr::conditionalOperator(
	ConditionalExpr* expr,
	const Value& rawTrueValue,
	const Value& rawFalseValue,
	Value* resultValue
) {
	bool result;

	Value trueValue;
	Value falseValue;

	Type* resultType = getConditionalOperatorResultType(rawTrueValue, rawFalseValue);
	if (!resultType)
		return false;

	if (expr->m_condition != ConstBool_Undefined) {
		if (resultType->getTypeKind() != TypeKind_Void) {
			result = castOperator(rawFalseValue, resultType, &falseValue);
			if (!result)
				return false;
		}

		BasicBlock* elseBlock = m_module->m_controlFlowMgr.getCurrentBlock(); // might have changed
		if (expr->m_condition)
			m_module->m_controlFlowMgr.leaveUnreachableCode(expr->m_thenBlock);
		else
			m_module->m_controlFlowMgr.setCurrentBlock(expr->m_thenBlock);

		if (resultType->getTypeKind() != TypeKind_Void) {
			result = castOperator(rawTrueValue, resultType, &trueValue);
			if (!result)
				return false;
		}

		if (!expr->m_condition)
			m_module->m_controlFlowMgr.leaveUnreachableCode(elseBlock);

		if (resultType->getTypeKind() == TypeKind_Void)
			resultValue->setVoid(m_module);
		else
			*resultValue = std::move(expr->m_condition ? trueValue : falseValue);

		return true;
	}

	if (resultType->getTypeKind() != TypeKind_Void) {
		result = castOperator(rawFalseValue, resultType, &falseValue);
		if (!result)
			return false;
	}

	BasicBlock* elseBlock = m_module->m_controlFlowMgr.getCurrentBlock(); // might have changed

	m_module->m_controlFlowMgr.jump(expr->m_phiBlock, expr->m_thenBlock);

	if (resultType->getTypeKind() != TypeKind_Void) {
		result = castOperator(rawTrueValue, resultType, &trueValue);
		if (!result)
			return false;
	}

	BasicBlock* thenBlock = m_module->m_controlFlowMgr.getCurrentBlock(); // might have changed

	m_module->m_controlFlowMgr.follow(expr->m_phiBlock);

	if (resultType->getTypeKind() == TypeKind_Void)
		resultValue->setVoid(m_module);
	else if (!m_module->hasCodeGen())
		resultValue->setType(resultType);
	else
		m_module->m_llvmIrBuilder.createPhi(trueValue, thenBlock, falseValue, elseBlock, resultValue);

	return true;
}

void
OperatorMgr::forceCast(
	const Value& value,
	Type* dstType,
	Value* resultValue
) {
	Type* srcType = value.getType();

	if (srcType->getSize() >= dstType->getSize()) {
		Value tmpValue;
		m_module->m_llvmIrBuilder.createAlloca(srcType, NULL, &tmpValue);
		m_module->m_llvmIrBuilder.createStore(value, tmpValue);
		m_module->m_llvmIrBuilder.createBitCast(tmpValue, dstType->getDataPtrType(DataPtrKind_Thin), &tmpValue);
		m_module->m_llvmIrBuilder.createLoad(tmpValue, dstType, resultValue);
	} else {
		Value tmpValue, tmpValue2;
		m_module->m_llvmIrBuilder.createAlloca(dstType, NULL, &tmpValue);
		m_module->m_llvmIrBuilder.createBitCast(tmpValue, srcType->getDataPtrType(DataPtrKind_Thin), &tmpValue2);
		m_module->m_llvmIrBuilder.createStore(value, tmpValue2);
		m_module->m_llvmIrBuilder.createLoad(tmpValue, dstType, resultValue);
	}
}

bool
OperatorMgr::castOperator(
	OperatorDynamism dynamism,
	const Value& rawOpValue,
	Type* type,
	Value* resultValue
) {
	bool result = type->ensureLayout();
	if (!result)
		return false;

	if (rawOpValue.isNull()) {
		if ((type->getTypeKindFlags() & TypeKindFlag_Ptr) && (type->getFlags() & PtrTypeFlag_Safe)) {
			setCastError(rawOpValue, type);
			return false;
		}

		if (type->getTypeKind() == TypeKind_Void)
			resultValue->setNull(m_module);
		else
			*resultValue = type->getZeroValue();

		return true;
	}

	// first, try cast operator methods

	CastKind castKind;
	Function* castMethod = findCastOperator(rawOpValue, type, &castKind);
	if (castMethod)
		return
			callOperator(castMethod, rawOpValue, resultValue) &&
			castOperator(resultValue, type);

	TypeKind typeKind = type->getTypeKind();
	ASSERT((size_t)typeKind < TypeKind__Count);

	CastOperator* op = m_castOperatorTable[typeKind];
	ASSERT(op); // there is always a default

	Value opValue;
	Value unusedResultValue;

	if (!resultValue)
		resultValue = &unusedResultValue;

	if (!m_module->hasCodeGen()) {
		bool isNumericConst = // constant expressions must evaluate even without codegen
			rawOpValue.getValueKind() == ValueKind_Const &&
			(type->getTypeKindFlags() & TypeKindFlag_Numeric);

		if (!isNumericConst) { // shortcut
			resultValue->setType(type);
			return true;
		}
	}

	result = prepareOperand(rawOpValue, &opValue, op->getOpFlags());
	if (!result)
		return false;

	Type* opType = opValue.getType();
	if (opType->isEqual(type) && ( // identity, try to shortcut
			!opValue.getClosure() ||
			getPtrKindFromFlags(opType->getFlags()) == PtrKind_Thin // thin pointers can carry closure along
		)
	) {
		if (opValue.hasLlvmValue()) {
			*resultValue = std::move(opValue);
			return true;
		}

		if (opValue.getValueKind() == ValueKind_Property) {
			ASSERT(type->getTypeKindFlags() & TypeKindFlag_PropertyPtr);
			return getPropertyThinPtr(opValue.getProperty(), opValue.getClosure(), (PropertyPtrType*)type, resultValue);
		}

		if (opValue.getValueKind() == ValueKind_Function && opValue.getFunction()->isVirtual()) {
			ASSERT(type->getTypeKindFlags() & TypeKindFlag_FunctionPtr);
			if (!getVirtualMethod(
				opValue.getFunction(),
				((FunctionPtrType*)opType)->getTargetType(),
				opValue.getClosure(),
				resultValue
			))
				return false;

			resultValue->overrideType(type);
			return true;
		}

		// nope, need to go through full cast
	}

	if (opType->getTypeKind() == TypeKind_Variant)
		return m_stdCastOperatorTable[StdCast_FromVariant]->cast(opValue, type, resultValue);

	if (dynamism != OperatorDynamism_Dynamic)
		return op->cast(opValue, type, resultValue);

	typeKind = type->getTypeKind();
	switch (typeKind) {
	case TypeKind_DataPtr:
		return dynamicCastDataPtr(opValue, (DataPtrType*)type, resultValue);

	case TypeKind_ClassPtr:
		return dynamicCastClassPtr(opValue, (ClassPtrType*)type, resultValue);

	default:
		return err::fail("cannot dynamically cast to '%s'", type->getTypeString().sz());
	}
}

Function*
OperatorMgr::findCastOperator(
	const Value& opValue,
	Type* type,
	CastKind* castKind
) {
	Type* opType = opValue.getType();
	if (opType->getTypeKindFlags() & TypeKindFlag_ClassPtr)
		return (((ClassPtrType*)opType)->getTargetType())->findCastOperator(type, castKind);

	if (opType->getTypeKindFlags() & TypeKindFlag_DataPtr) {
		Type* targetType = ((DataPtrType*)opType)->getTargetType();
		if (targetType->getTypeKindFlags() & TypeKindFlag_Derivable)
			return ((DerivableType*)targetType)->findCastOperator(type, castKind);
	}

	if (!(opType->getTypeKindFlags() & TypeKindFlag_Derivable))
		return NULL;

	Function* castOperator = ((DerivableType*)opType)->findCastOperator(type, castKind);
	return castOperator && calcCastKindFromConstCast(
		ConstKind_Const,
		getConstKindFromFlags(castOperator->getThisArgType()->getFlags())
	) != CastKind_None ?
		castOperator :
		NULL;
}

bool
OperatorMgr::castOperator(
	OperatorDynamism dynamism,
	const Value& opValue,
	TypeKind typeKind,
	Value* resultValue
) {
	Type* type = m_module->m_typeMgr.getPrimitiveType(typeKind);
	return castOperator(dynamism, opValue, type, resultValue);
}

bool
OperatorMgr::castErrorCodeValue(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(isErrorCodeType(type));

	// a specific error code only survives if both sides are signed integers

	if (!opValue ||
		!isSignedIntegerType(opValue.getType()) ||
		!isSignedIntegerType(type)
	) { // nope, use canonical error code
		*resultValue = type->getErrorCodeValue();
		return true;
	}

	Value errorValue;
	bool result = castOperator(opValue, type, &errorValue);
	if (!result)
		return false;

	if (type->getSize() >= opValue.getType()->getSize() || // the sign survives a widening cast
		!m_module->hasCodeGen()
	) {
		*resultValue = std::move(errorValue);
		return true;
	}

	// narrowing can clearthe sign -- check the actual value

	if (errorValue.getValueKind() ==  ValueKind_Const) { // preferably, at compile time
		if (errorValue.integerCast64() < 0)
			*resultValue = std::move(errorValue);
		else
			*resultValue = type->getErrorCodeValue();

		return true;
	}

	// ...otherwise, at run time

	Value cmpValue;
	m_module->m_llvmIrBuilder.createLt_i(errorValue, type->getZeroValue(), &cmpValue);
	m_module->m_llvmIrBuilder.createSelect(cmpValue, errorValue, type->getErrorCodeValue(), type, resultValue);
	return true;
}

bool
OperatorMgr::dynamicCastDataPtr(
	const Value& opValue,
	DataPtrType* type,
	Value* resultValue
) {
	if (!(opValue.getType()->getTypeKindFlags() & TypeKindFlag_DataPtr))
		return err::fail(
			"cannot dynamically cast '%s' to '%s'",
			opValue.getType()->getTypeString().sz(),
			type->getTypeString().sz()
		);

	if (calcCastKindFromConstCast(
		getConstKindFromFlags(opValue.getType()->getFlags()),
		getConstKindFromFlags(type->getFlags())
	) == CastKind_None) {
		setCastError(opValue, type);
		return false;
	}

	Value ptrValue;
	bool result = castOperator(
		opValue,
		m_module->m_typeMgr.getPrimitiveType(TypeKind_Void)->getDataPtrType(ConstKind_Const),
		&ptrValue
	);

	if (!result)
		return false;

	Type* targetType = type->getTargetType();
	Value typeValue(&targetType, m_module->m_typeMgr.getStdType(StdType_ByteThinPtr));

	Function* function = m_module->m_functionMgr.getStdFunction(StdFunc_DynamicCastDataPtr);

	result = callOperator(function, ptrValue, typeValue, resultValue);
	if (!result)
		return false;

	resultValue->overrideType(type);
	return true;
}

bool
OperatorMgr::dynamicCastClassPtr(
	const Value& opValue,
	ClassPtrType* type,
	Value* resultValue
) {
	if (!(opValue.getType()->getTypeKindFlags() & TypeKindFlag_ClassPtr))
		return err::fail(
			"cannot dynamically cast '%s' to '%s'",
			opValue.getType()->getTypeString().sz(),
			type->getTypeString().sz()
		);

	if (calcCastKindFromConstCast(
		getConstKindFromFlags(opValue.getType()->getFlags()),
		getConstKindFromFlags(type->getFlags())
	) == CastKind_None) {
		setCastError(opValue, type);
		return false;
	}

	Value ptrValue;
	m_module->m_llvmIrBuilder.createBitCast(opValue, m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr), &ptrValue);

	Type* targetType = type->getTargetType();
	Value typeValue(&targetType, m_module->m_typeMgr.getStdType(StdType_ByteThinPtr));

	Function* function = m_module->m_functionMgr.getStdFunction(StdFunc_DynamicCastClassPtr);
	m_module->m_llvmIrBuilder.createCall2(
		function,
		function->getType(),
		ptrValue,
		typeValue,
		&ptrValue
	);

	m_module->m_llvmIrBuilder.createBitCast(ptrValue, type, resultValue);
	return true;
}

CastKind
OperatorMgr::getCastKind(
	const Value& rawOpValue,
	Type* type
) {
	if (rawOpValue.isNull())
		return (type->getTypeKindFlags() & TypeKindFlag_Nullable) ? CastKind_Identity : CastKind_None;

	CastKind castKind;
	Function* castMethod = findCastOperator(rawOpValue, type, &castKind);
	if (castMethod)
		return castKind;

	TypeKind typeKind = type->getTypeKind();
	ASSERT((size_t)typeKind < TypeKind__Count);

	CastOperator* op = m_castOperatorTable[typeKind];
	ASSERT(op); // there is always a default

	Value opValue;
	bool result = prepareOperandType(
		rawOpValue,
		&opValue,
		op->getOpFlags()
	);

	if (!result)
		return CastKind_None;

	Type* opType = opValue.getType();
	return
		opType->isEqual(type) ? CastKind_Identity :
		opType->getTypeKind() == TypeKind_Variant ? CastKind_ImplicitCrossFamily :
		op->getCastKind(opValue, type);
}

CastKind
OperatorMgr::getArgCastKind(
	Closure* closure,
	FunctionType* functionType,
	FunctionArg* const* actualArgArray,
	size_t actualArgCount,
	bool isFunctionPtrCast
) {
	const sl::RcArray<FunctionArg*>& formalArgArray = functionType->getArgArray();
	size_t formalArgCount = formalArgArray.getCount();

	sl::BoxIterator<Value> closureIt; // k-th closure arg <-> k-th formal arg
	if (closure) {
		if (closure->getArgValueList()->getCount() > formalArgCount)
			return CastKind_None;

		closureIt = closure->getArgValueList()->getHead();
	}

	CastKind worstCastKind = CastKind_Identity;
	size_t actualIdx = 0;
	for (size_t i = 0; i < formalArgCount; i++) {
		Type* formalArgType = formalArgArray[i]->getType();
		CastKind castKind;

		sl::BoxIterator<Value> closureArg = closureIt++;
		if (closureArg && !closureArg->isEmpty())  // bound by the closure
			castKind = getCastKind(*closureArg, formalArgType);
		else if (actualIdx < actualArgCount)
			castKind = getCastKind(actualArgArray[actualIdx++]->getType(), formalArgType);
		else if (formalArgArray[i]->hasInitializer())
			continue;
		else
			return CastKind_None;

		if (!castKind)
			return CastKind_None;
		else if (castKind < worstCastKind)
			worstCastKind = castKind;
	}

	if (actualIdx < actualArgCount && !(functionType->getFlags() & FunctionTypeFlag_VarArg)) {
		if (!isFunctionPtrCast)
			return CastKind_None;

		if (CastKind_ImplicitArgReduction < worstCastKind)
			worstCastKind = CastKind_ImplicitArgReduction;
	}

	return worstCastKind;
}

CastKind
OperatorMgr::getArgCastKind(
	FunctionType* functionType,
	const Value* argValueArray,
	size_t actualArgCount,
	bool isFunctionPtrCast
) {
	CastKind worstCastKind = CastKind_Identity;
	const sl::RcArray<FunctionArg*>& formalArgArray = functionType->getArgArray();
	size_t formalArgCount = formalArgArray.getCount();
	if (actualArgCount > formalArgCount) {
		if (!(functionType->getFlags() & FunctionTypeFlag_VarArg))
			worstCastKind = isFunctionPtrCast ? CastKind_ImplicitArgReduction : CastKind_None;
	} else while (actualArgCount < formalArgCount) {
		formalArgCount--;
		if (!formalArgArray[formalArgCount]->hasInitializer())
			return CastKind_None;
	}

	const Value* arg = argValueArray;
	for (size_t i = 0; i < formalArgCount; i++, arg++) {
		FunctionArg* formalArg = formalArgArray[i];

		CastKind castKind =
			!arg->isEmpty() ? getCastKind(*arg, formalArg->getType()) :
			formalArg->hasInitializer() ? CastKind_Identity :
			CastKind_None;

		if (!castKind)
			return CastKind_None;

		if (castKind < worstCastKind)
			worstCastKind = castKind;
	}

	return worstCastKind;
}

CastKind
OperatorMgr::getArgCastKind(
	FunctionType* functionType,
	const sl::ConstBoxList<Value>& argList,
	bool isFunctionPtrCast
) {
	CastKind worstCastKind = CastKind_Identity;
	size_t actualArgCount = argList.getCount();
	const sl::RcArray<FunctionArg*>& formalArgArray = functionType->getArgArray();
	size_t formalArgCount = formalArgArray.getCount();
	if (actualArgCount > formalArgCount) {
		if (!(functionType->getFlags() & FunctionTypeFlag_VarArg))
			worstCastKind = isFunctionPtrCast ? CastKind_ImplicitArgReduction : CastKind_None;
	} else while (actualArgCount < formalArgCount) {
		formalArgCount--;
		if (!formalArgArray[formalArgCount]->hasInitializer())
			return CastKind_None;
	}

	sl::ConstBoxIterator<Value> arg = argList.getHead();
	for (size_t i = 0; i < formalArgCount; i++, arg++) {
		FunctionArg* formalArg = formalArgArray[i];

		CastKind castKind =
			!arg->isEmpty() ? getCastKind(*arg, formalArg->getType()) :
			formalArg->hasInitializer() ? CastKind_Identity :
			CastKind_None;

		if (!castKind)
			return CastKind_None;

		if (castKind < worstCastKind)
			worstCastKind = castKind;
	}

	return worstCastKind;
}

CastKind
OperatorMgr::getFunctionPtrCastKind(
	FunctionType* srcType,
	FunctionType* dstType
) {
	const sl::RcArray<FunctionArg*>& dstArgArray = dstType->getArgArray();
	CastKind argCastKind = getArgCastKind(srcType, dstArgArray, dstArgArray.getCount(), true);
	if (!argCastKind)
		return CastKind_None;

	Type* srcReturnType = srcType->getReturnType();
	Type* dstReturnType = dstType->getReturnType();

	if (dstReturnType->getTypeKind() == TypeKind_Void)
		return argCastKind;

	CastKind returnCastKind = getCastKind(srcReturnType, dstReturnType);
	return AXL_MIN(argCastKind, returnCastKind);
}

CastKind
OperatorMgr::getPropertyPtrCastKind(
	PropertyType* srcType,
	PropertyType* dstType
) {
	CastKind castKind = getFunctionPtrCastKind(srcType->getGetterType(), dstType->getGetterType());
	if (!castKind)
		return CastKind_None;

	const FunctionTypeOverload* srcSetterType = srcType->getSetterType();
	const FunctionTypeOverload* dstSetterType = dstType->getSetterType();

	CastKind worstCastKind = castKind;

	size_t count = dstSetterType->getOverloadCount();
	if (count && srcSetterType->isEmpty()) // const property
		return CastKind_None;

	for (size_t i = 0; i < count; i++) {
		FunctionType* dstOverload = dstSetterType->getOverload(i);

		size_t j = srcSetterType->chooseOverload(dstOverload->getArgArray(), &castKind);
		if (j == -1)
			return CastKind_None;

		if (castKind < worstCastKind)
			worstCastKind = castKind;
	}

	return worstCastKind;
}

void
OperatorMgr::swapByteOrder(
	const Value& opValue,
	Value* resultValue
) {
	Type* type = opValue.getType();
	ASSERT((type->getTypeKindFlags() & TypeKindFlag_Integer) && type->getSize() >= 2);

	if (opValue.getValueKind() == ValueKind_Const) {
		int64_t buffer;
		sl::swapByteOrder(&buffer, opValue.getConstData(), type->getSize());
		resultValue->createConst(&buffer, type);
	} else {
		llvm::Function* llvmSwapFunc = getLlvmIntrinsicDeclaration(
			m_module->getLlvmModule(),
			llvm::Intrinsic::bswap,
			llvm::ArrayRef<llvm::Type*>(type->getLlvmType())
		);

		m_module->m_llvmIrBuilder.createCall(
			llvmSwapFunc,
			m_module->m_typeMgr.getFunctionType(type, &type, 1),
			&opValue,
			1,
			type,
			resultValue
		);
	}
}

bool
OperatorMgr::sizeofOperator(
	OperatorDynamism dynamism,
	const Value& opValue,
	Value* resultValue
) {
	if (dynamism != OperatorDynamism_Dynamic && opValue.getValueKind() == ValueKind_Field && opValue.getField()->isBitArray()) {
		resultValue->setConstSizeT(opValue.getField()->getStorageSize(), m_module);
		return true;
	}

	Value typeValue;
	bool result = prepareOperandType(opValue, &typeValue, OpFlag_LoadArrayRef);
	if (!result)
		return false;

	Type* type = typeValue.getType();
	if (dynamism == OperatorDynamism_Dynamic) {
		if (type->getTypeKind() != TypeKind_DataPtr)
			return err::fail("'dynamic sizeof' operator is only applicable to data pointers, not to '%s'", type->getTypeString().sz());

		Function* function = m_module->m_functionMgr.getStdFunction(StdFunc_DynamicSizeOf);
		return callOperator(function, opValue, resultValue);
	}

	resultValue->setConstSizeT(type->getSize(), m_module);
	return true;
}

bool
OperatorMgr::countofOperator(
	OperatorDynamism dynamism,
	const Value& opValue,
	Value* resultValue
) {
	if (dynamism != OperatorDynamism_Dynamic && opValue.getValueKind() == ValueKind_Field && opValue.getField()->isBitArray()) {
		resultValue->setConstSizeT(opValue.getField()->getBitArrayElementCount(), m_module);
		return true;
	}

	Value typeValue;
	bool result = prepareOperandType(opValue, &typeValue, OpFlag_LoadArrayRef);
	if (!result)
		return false;

	Type* type = typeValue.getType();
	if (dynamism == OperatorDynamism_Dynamic) {
		if (type->getTypeKind() != TypeKind_DataPtr)
			return err::fail("'dynamic countof' operator is only applicable to data pointers, not to '%s'", type->getTypeString().sz());

		type = ((DataPtrType*)type)->getTargetType();
		typeValue.createConst(&type, m_module->m_typeMgr.getStdType(StdType_ByteThinPtr));
		Function* function = m_module->m_functionMgr.getStdFunction(StdFunc_DynamicCountOf);
		return callOperator(function, opValue, typeValue, resultValue);
	}

	if (type->getTypeKind() != TypeKind_Array)
		return err::fail("'countof' operator is only applicable to arrays, not to '%s'", type->getTypeString().sz());

	resultValue->setConstSizeT(((ArrayType*)type)->getElementCount(), m_module);
	return true;
}

bool
OperatorMgr::typeofOperator(
	OperatorDynamism dynamism,
	const Value& opValue,
	Value* resultValue
) {
	Value typeValue;

	bool result =
		prepareOperandType(opValue, &typeValue, OpFlag_KeepEnum | OpFlag_LoadArrayRef) &&
		m_module->ensureIntrospectionLibRequired();

	if (!result)
		return false;

	Type* type = typeValue.getType();
	if (dynamism == OperatorDynamism_Dynamic) {
		if (!(type->getTypeKindFlags() & (TypeKindFlag_DataPtr | TypeKindFlag_ClassPtr)))
			return err::fail("'dynamic typeof' operator is only applicable to data and class pointers, not to '%s'", type->getTypeString().sz());

/*		Function* function = m_module->m_functionMgr.getStdFunction(StdFunc_DynamicTypeOf);
		bool result = callOperator(function, opValue, resultValue);
		if (!result)
			return false; */

		return err::fail("'dynamic typeof' operator is not yet implemented");
	}

	if (opValue.getValueKind() == ValueKind_Type && type->getTypeKind() == TypeKind_Class) {
		ClassType* classType = (ClassType*)type;
		if (!(type->getFlags() & (ClassTypeFlag_HasAbstractMethods | ClassTypeFlag_OpaqueNonCreatable))) {
			result = classType->require();
			if (!result)
				return false;
		}
	}

	resultValue->setVariable(type->getTypeVariable());
	return prepareOperand(resultValue); // turn it into a class pointer
}

bool
OperatorMgr::declofOperator(
	const Value& opValue,
	Value* resultValue
) {
	ModuleItem* item = opValue.getModuleItem();
	ModuleItemDecl* itemDecl = NULL;
	Variable* variable = NULL;
	if (!item) {
		if (opValue.getValueKind() == ValueKind_Type) {
			Type* type = opValue.getType();
			if (type->getTypeKindFlags() & TypeKindFlag_Named) {
				itemDecl = (NamedType*)type;
				variable = type->getTypeVariable();
			}
		}
	} else {
		ModuleItemKind itemKind = item->getItemKind();
		switch (itemKind) {
		case ModuleItemKind_Variable:
			itemDecl = (Variable*)item;
			variable = ((Variable*)item)->getDeclVariable();
			break;

		case ModuleItemKind_Function:
			itemDecl = (Function*)item;
			variable = ((Function*)item)->getDeclVariable();
			break;

		case ModuleItemKind_Property:
			itemDecl = (Property*)item;
			variable = ((Property*)item)->getDeclVariable();
			break;

		case ModuleItemKind_EnumConst:
			itemDecl = (EnumConst*)item;
			variable = ((EnumConst*)item)->getDeclVariable();
			break;
		}
	}

	if (!variable)
		return err::fail("'declof' is only applicable to user items");

	bool result = itemDecl->ensureAttributeValuesReady();
	if (!result)
		return false;

	resultValue->setVariable(variable);
	return true;
}

bool
OperatorMgr::offsetofOperator(
	OperatorDynamism dynamism,
	const Value& value,
	Value* resultValue
) {
	if (dynamism == OperatorDynamism_Dynamic) {
		Value typeValue;
		bool result = prepareOperandType(value, &typeValue, OpFlag_LoadArrayRef);
		if (!result)
			return false;

		Type* type = typeValue.getType();
		if (type->getTypeKind() != TypeKind_DataPtr)
			return err::fail("'dynamic sizeof' operator is only applicable to data pointers, not to '%s'", type->getTypeString().sz());

		Function* function = m_module->m_functionMgr.getStdFunction(StdFunc_DynamicOffsetOf);
		return callOperator(function, value, resultValue);
	}

	if (value.getValueKind() != ValueKind_Field)
		return err::fail("'offsetof' can only be applied to fields");

	resultValue->setConstSizeT(value.getFieldOffset(), m_module);
	return true;
}

bool
OperatorMgr::templateInstantiateOperator(
	const Value& opValue,
	const sl::ArrayRef<Type*>& argArray,
	Value* resultValue
) {
	if (argArray.isEmpty())
		return err::fail("template instantiation operator without arguments has no effect");

	if (opValue.getValueKind() != ValueKind_Template)
		return err::fail("'%s' is not a template", getValueKindString(opValue.getValueKind()));

	Template* templ = opValue.getTemplate();
	Namespace* viaNamespace = opValue.getViaNamespace();

	AXL_TODO("avoid creating Closure in OperatorMgr::templateInstantiateOperator when possible")
	rc::Ptr<Closure> closure = opValue.getClosure(); // keep alive after resetting resultValue
	if (closure)
		resultValue->setClosure(closure);
	else
		closure = resultValue->createClosure();

	closure->appendTemplateArgs(argArray);

	if (closure->countNonEmptyTemplateArgs() < templ->getArgArray().getCount()) // not enough args for instantiation
		return true;

	ModuleItem* item = templ->instantiate(closure->getTemplateArgArray());
	if (!item)
		return false;

	Type* thisType = closure->isMemberClosure() ? closure->getThisArgValue().getType() : NULL;

	ModuleItemKind itemKind = item->getItemKind();
	switch (itemKind) {
	case ModuleItemKind_Function: {
		Function* function = (Function*)item;
		if (!resultValue->trySetFunction(function, thisType, viaNamespace))
			return false;

		break;
		}

	case ModuleItemKind_Property: {
		Property* prop = (Property*)item;
		if (!resultValue->trySetProperty(prop, thisType, viaNamespace))
			return false;

		break;
		}

	case ModuleItemKind_Typedef:
		item = ((Typedef*)item)->getType();

		// and fall through

	case ModuleItemKind_Type:
		if ((((Type*)item)->getTypeKindFlags() & TypeKindFlag_Named)) {
			resultValue->setNamespace((NamedType*)item);
			return true;
		}

		// else fall through

	default:
		return err::fail("'%s' cannot be used as expression", ((Type*)item)->getTypeString().sz());
	}

	if (closure->isMemberClosure())
		resultValue->setClosure(closure);

	return true;
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

bool
OperatorMgr::prepareOperand_typedef(
	Value* value,
	uint_t opFlags
) {
	value->overrideType(((TypedefShadowType*)value->getType())->getTypedef()->getType()->getFoldedTypeIfDual());
	return true;
}

bool
OperatorMgr::prepareOperand_import(
	Value* value,
	uint_t opFlags
) {
	value->overrideType(((ImportType*)value->getType())->getActualType()->getFoldedTypeIfDual());
	return true;
}

bool
OperatorMgr::prepareOperand_dataPtr(
	Value* value,
	uint_t opFlags
) {
	return (opFlags & OpFlag_EnsurePtrTargetLayout) ?
		((DataPtrType*)value->getType())->getTargetType()->ensureLayout() :
		true;
}

bool
OperatorMgr::prepareOperandType_dataRef_derivable(
	Value* value,
	uint_t opFlags
) {
	if (!(opFlags & OpFlag_KeepDerivableRef))
		*value = ((DataPtrType*)value->getType())->getTargetType();
	return true;
}

bool
OperatorMgr::prepareOperand_dataRef_derivable(
	Value* value,
	uint_t opFlags
) {
	return (!(opFlags & OpFlag_KeepDerivableRef)) ?
		loadDataRef(value) :
		true;
}

bool
OperatorMgr::prepareOperandType_dataRef_variant(
	Value* value,
	uint_t opFlags
) {
	if (!(opFlags & OpFlag_KeepVariantRef))
		*value = ((DataPtrType*)value->getType())->getTargetType();
	return true;
}

bool
OperatorMgr::prepareOperand_dataRef_variant(
	Value* value,
	uint_t opFlags
) {
	return (!(opFlags & OpFlag_KeepVariantRef)) ?
		loadDataRef(value) :
		true;
}

bool
OperatorMgr::prepareOperandType_dataRef_string(
	Value* value,
	uint_t opFlags
) {
	if (!(opFlags & OpFlag_KeepStringRef))
		*value = ((DataPtrType*)value->getType())->getTargetType();
	return true;
}

bool
OperatorMgr::prepareOperand_dataRef_string(
	Value* value,
	uint_t opFlags
) {
	return (!(opFlags & OpFlag_KeepStringRef)) ?
		loadDataRef(value) :
		true;
}

bool
OperatorMgr::prepareOperandType_dataRef_array(
	Value* value,
	uint_t opFlags
) {
	DataPtrType* ptrType = (DataPtrType*)value->getType();

	if (opFlags & OpFlag_LoadArrayRef)
		*value = ptrType->getTargetType();
	else if (opFlags & OpFlag_ArrayRefToPtr)
		*value = prepareArrayRefType(ptrType);

	return true;
}

bool
OperatorMgr::prepareOperand_dataRef_array(
	Value* value,
	uint_t opFlags
) {
	if (opFlags & OpFlag_LoadArrayRef)
		return loadDataRef(value);

	if (opFlags & OpFlag_ArrayRefToPtr)
		prepareArrayRef(value);

	return true;
}

bool
OperatorMgr::prepareOperandType_dataRef_default(
	Value* value,
	uint_t opFlags
) {
	*value = ((DataPtrType*)value->getType())->getTargetType();
	return true;
}

bool
OperatorMgr::prepareOperand_dataRef_default(
	Value* value,
	uint_t opFlags
) {
	return loadDataRef(value);
}

bool
OperatorMgr::prepareOperandType_dataRef(
	Value* value,
	uint_t opFlags
) {
	if (opFlags & OpFlag_EnsurePtrTargetLayout) {
		bool result = ((DataPtrType*)value->getType())->getTargetType()->ensureLayout();
		if (!result)
			return false;
	}

	if (!(opFlags & OpFlag_KeepDataRef)) {
		Type* targetType = ((DataPtrType*)value->getType())->getTargetType();
		TypeKind typeKind = targetType->getTypeKind();
		ASSERT(typeKind < TypeKind__Count);

		bool result = (this->*m_prepareOperandTypeFuncTable_dataRef[typeKind])(value, opFlags);
		if (!result)
			return false;
	}

	return true;
}

bool
OperatorMgr::prepareOperand_dataRef(
	Value* value,
	uint_t opFlags
) {
	bool result;
	Type* type = value->getType();

	if (opFlags & OpFlag_EnsurePtrTargetLayout) {
		result = ((DataPtrType*)type)->getTargetType()->ensureLayout();
		if (!result)
			return false;
	}

	if (!(opFlags & OpFlag_KeepDataRef)) {
		Type* targetType = ((DataPtrType*)value->getType())->getTargetType();
		TypeKind typeKind = targetType->getTypeKind();
		ASSERT(typeKind < TypeKind__Count);

		bool result = (this->*m_prepareOperandFuncTable_dataRef[typeKind])(value, opFlags);
		if (!result)
			return false;
	}

	return true;
}

bool
OperatorMgr::prepareOperand_classPtr(
	Value* value,
	uint_t opFlags
) {
	return (opFlags & OpFlag_EnsurePtrTargetLayout) ?
		((ClassPtrType*)value->getType())->getTargetType()->ensureLayout() :
		true;
}

bool
OperatorMgr::prepareOperand_classRef(
	Value* value,
	uint_t opFlags
) {
	Type* type = value->getType();
	if (opFlags & OpFlag_EnsurePtrTargetLayout) {
		bool result = ((ClassPtrType*)type)->getTargetType()->ensureLayout();
		if (!result)
			return false;
	}

	if (!(opFlags & OpFlag_KeepClassRef)) {
		ClassPtrType* ptrType = (ClassPtrType*)type;
		ClassType* targetType = ptrType->getTargetType();
		value->overrideType(targetType->getClassPtrType(ptrType->getFlags() & PtrTypeFlag_All));
	}

	return true;
}

bool
OperatorMgr::prepareOperand_functionRef(
	Value* value,
	uint_t opFlags
) {
	if (!(opFlags & OpFlag_KeepFunctionRef)) {
		FunctionPtrType* ptrType = (FunctionPtrType*)value->getType();
		FunctionType* targetType = ptrType->getTargetType();
		value->overrideType(targetType->getFunctionPtrType(ptrType->getFlags() & PtrTypeFlag_All));
	}

	return true;
}

bool
OperatorMgr::prepareOperandType_propertyRef(
	Value* value,
	uint_t opFlags
) {
	if (!(opFlags & OpFlag_KeepPropertyRef)) {
		PropertyPtrType* ptrType = (PropertyPtrType*)value->getClosureAwareType();
		if (!ptrType)
			return false;

		PropertyType* targetType = ptrType->getTargetType();
		if (!targetType->isIndexed())
			*value = targetType->getReturnType();
	}

	return true;
}

bool
OperatorMgr::prepareOperand_propertyRef(
	Value* value,
	uint_t opFlags
) {
	if (!(opFlags & OpFlag_KeepPropertyRef)) {
		PropertyPtrType* ptrType = (PropertyPtrType*)value->getClosureAwareType();
		if (!ptrType)
			return false;

		PropertyType* targetType = ptrType->getTargetType();
		if (!targetType->isIndexed()) {
			if ((targetType->getFlags() & PropertyTypeFlag_Bindable) && m_module->m_controlFlowMgr.isReactiveExpression()) {
				bool result = addReactorBinding(*value);
				if (!result)
					return false;
			}

			bool result = getProperty(value);
			if (!result)
				return false;
		}
	}

	return true;
}

bool
OperatorMgr::prepareOperand_enum(
	Value* value,
	uint_t opFlags
) {
	if (!(opFlags & OpFlag_KeepEnum))
		value->overrideType(((EnumType*)value->getType())->getRootType());

	return true;
}

OperatorMgr::PrepareOperandFunc OperatorMgr::m_prepareOperandTypeFuncTable[TypeKind__Count] = {
	NULL,                                         // TypeKind_Void
	NULL,                                         // TypeKind_Variant
	NULL,                                         // TypeKind_String
	NULL,                                         // TypeKind_Bool1
	NULL,                                         // TypeKind_Bool8
	NULL,                                         // TypeKind_Int8
	NULL,                                         // TypeKind_Int8_u
	NULL,                                         // TypeKind_Int16
	NULL,                                         // TypeKind_Int16_u
	NULL,                                         // TypeKind_Int32
	NULL,                                         // TypeKind_Int32_u
	NULL,                                         // TypeKind_Int64
	NULL,                                         // TypeKind_Int64_u
	NULL,                                         // TypeKind_Float
	NULL,                                         // TypeKind_Double
	NULL,                                         // TypeKind_Array
	&OperatorMgr::prepareOperand_enum,            // TypeKind_Enum
	NULL,                                         // TypeKind_Struct
	NULL,                                         // TypeKind_Union
	NULL,                                         // TypeKind_Class
	NULL,                                         // TypeKind_Function
	NULL,                                         // TypeKind_Property
	&OperatorMgr::prepareOperand_dataPtr,         // TypeKind_DataPtr
	&OperatorMgr::prepareOperandType_dataRef,     // TypeKind_DataRef
	&OperatorMgr::prepareOperand_classPtr,        // TypeKind_ClassPtr
	&OperatorMgr::prepareOperand_classRef,        // TypeKind_ClassRef
	NULL,                                         // TypeKind_FunctionPtr
	NULL,                                         // TypeKind_FunctionRef
	NULL,                                         // TypeKind_PropertyPtr
	&OperatorMgr::prepareOperandType_propertyRef, // TypeKind_PropertyRef
	&OperatorMgr::prepareOperand_import,          // TypeKind_ImportTypeName
	&OperatorMgr::prepareOperand_import,          // TypeKind_ImportPtr
	&OperatorMgr::prepareOperand_import,          // TypeKind_ImportIntMod
	NULL,                                         // TypeKind_TemplateArg
	NULL,                                         // TypeKind_TemplateTypeName
	NULL,                                         // TypeKind_TemplatePtr
	NULL,                                         // TypeKind_TemplateIntMod
	NULL,                                         // TypeKind_TemplateDecl
	&OperatorMgr::prepareOperand_typedef,         // TypeKind_TypedefShadow
};

OperatorMgr::PrepareOperandFunc OperatorMgr::m_prepareOperandFuncTable[TypeKind__Count] = {
	NULL,                                     // TypeKind_Void
	NULL,                                     // TypeKind_Variant
	NULL,                                     // TypeKind_String
	NULL,                                     // TypeKind_Bool1
	NULL,                                     // TypeKind_Bool8
	NULL,                                     // TypeKind_Int8
	NULL,                                     // TypeKind_Int8_u
	NULL,                                     // TypeKind_Int16
	NULL,                                     // TypeKind_Int16_u
	NULL,                                     // TypeKind_Int32
	NULL,                                     // TypeKind_Int32_u
	NULL,                                     // TypeKind_Int64
	NULL,                                     // TypeKind_Int64_u
	NULL,                                     // TypeKind_Float
	NULL,                                     // TypeKind_Double
	NULL,                                     // TypeKind_Array
	&OperatorMgr::prepareOperand_enum,        // TypeKind_Enum
	NULL,                                     // TypeKind_Struct
	NULL,                                     // TypeKind_Union
	NULL,                                     // TypeKind_Class
	NULL,                                     // TypeKind_Function
	NULL,                                     // TypeKind_Property
	&OperatorMgr::prepareOperand_dataPtr,     // TypeKind_DataPtr
	&OperatorMgr::prepareOperand_dataRef,     // TypeKind_DataRef
	&OperatorMgr::prepareOperand_classPtr,    // TypeKind_ClassPtr
	&OperatorMgr::prepareOperand_classRef,    // TypeKind_ClassRef
	NULL,                                     // TypeKind_FunctionPtr
	&OperatorMgr::prepareOperand_functionRef, // TypeKind_FunctionRef
	NULL,                                     // TypeKind_PropertyPtr
	&OperatorMgr::prepareOperand_propertyRef, // TypeKind_PropertyRef
	&OperatorMgr::prepareOperand_import,      // TypeKind_ImportTypeName
	&OperatorMgr::prepareOperand_import,      // TypeKind_ImportPtr
	&OperatorMgr::prepareOperand_import,      // TypeKind_ImportIntMod
	NULL,                                     // TypeKind_TemplateArg
	NULL,                                     // TypeKind_TemplateTypeName
	NULL,                                     // TypeKind_TemplatePtr
	NULL,                                     // TypeKind_TemplateIntMod
	NULL,                                     // TypeKind_TemplateDecl
	NULL,                                     // TypeKind_TypedefShadow
};

OperatorMgr::PrepareOperandFunc OperatorMgr::m_prepareOperandTypeFuncTable_dataRef[TypeKind__Count] = {
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Void
	&OperatorMgr::prepareOperandType_dataRef_variant,   // TypeKind_Variant
	&OperatorMgr::prepareOperandType_dataRef_string,    // TypeKind_String
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Bool1
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Bool8
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Int8
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Int8_u
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Int16
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Int16_u
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Int32
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Int32_u
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Int64
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Int64_u
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Float
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Double
	&OperatorMgr::prepareOperandType_dataRef_array,     // TypeKind_Array
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Enum
	&OperatorMgr::prepareOperandType_dataRef_derivable, // TypeKind_Struct
	&OperatorMgr::prepareOperandType_dataRef_derivable, // TypeKind_Union
	&OperatorMgr::prepareOperandType_dataRef_derivable, // TypeKind_Class
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Function
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_Property
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_DataPtr
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_DataRef
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_ClassPtr
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_ClassRef
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_FunctionPtr
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_FunctionRef
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_PropertyPtr
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_PropertyRef
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_ImportTypeName
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_ImportPtr
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_ImportIntMod
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_TemplateArg
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_TemplateTypeName
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_TemplatePtr
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_TemplateIntMod
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_TemplateDecl
	&OperatorMgr::prepareOperandType_dataRef_default,   // TypeKind_TypedefShadow
};

OperatorMgr::PrepareOperandFunc OperatorMgr::m_prepareOperandFuncTable_dataRef[TypeKind__Count] = {
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Void
	&OperatorMgr::prepareOperand_dataRef_variant,   // TypeKind_Variant
	&OperatorMgr::prepareOperand_dataRef_string,    // TypeKind_String
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Bool1
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Bool8
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Int8
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Int8_u
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Int16
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Int16_u
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Int32
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Int32_u
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Int64
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Int64_u
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Float
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Double
	&OperatorMgr::prepareOperand_dataRef_array,     // TypeKind_Array
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Enum
	&OperatorMgr::prepareOperand_dataRef_derivable, // TypeKind_Struct
	&OperatorMgr::prepareOperand_dataRef_derivable, // TypeKind_Union
	&OperatorMgr::prepareOperand_dataRef_derivable, // TypeKind_Class
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Function
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_Property
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_DataPtr
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_DataRef
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_ClassPtr
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_ClassRef
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_FunctionPtr
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_FunctionRef
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_PropertyPtr
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_PropertyRef
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_ImportTypeName
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_ImportPtr
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_ImportIntMod
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_TemplateArg
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_TemplateTypeName
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_TemplatePtr
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_TemplateIntMod
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_TemplateDecl
	&OperatorMgr::prepareOperand_dataRef_default,   // TypeKind_TypedefShadow
};

bool
OperatorMgr::prepareOperandType(
	const Value& opValue,
	Value* resultValue,
	uint_t opFlags
) {
	switch (opValue.getValueKind()) {
	case ValueKind_Void:
		resultValue->setVoid(m_module); // ensure non-null type
		return true;

	case ValueKind_FunctionOverload:
		*resultValue = opValue;
		return true;

	case ValueKind_Field: {
		Field* field = opValue.getField();
		resultValue->overrideType(getFoldedTypeIfDual(field->getType(), NULL, field, m_module->m_namespaceMgr.getCurrentNamespace())); // no object
		return true;
		}
	}

	Type* opType = opValue.getType();
	if (!m_prepareOperandTypeFuncTable[opType->getTypeKind()]) { // nothing to prepare
		if (!opType->ensureLayout())
			return false;

		if (resultValue != &opValue)
			*resultValue = opValue;

		return true;
	}

	Value value = opValue;

	for (;;) {
		Type* type = value.getType();
		TypeKind typeKind = type->getTypeKind();
		ASSERT((size_t)typeKind < TypeKind__Count);

		if (!type->ensureLayout())
			return false;

		PrepareOperandFunc func = m_prepareOperandTypeFuncTable[typeKind];
		if (!func)
			break;

		if (!(this->*func)(&value, opFlags))
			return false;

		if (value.getType() == type)
			break;
	}

	*resultValue = std::move(value);
	return true;
}

bool
OperatorMgr::prepareOperand(
	const Value& opValue,
	Value* resultValue,
	uint_t opFlags
) {
	if (!m_module->hasCodeGen())
		return prepareOperandType(opValue, resultValue, opFlags);

	switch (opValue.getValueKind()) {
	case ValueKind_Void:
		resultValue->setVoid(m_module); // ensure non-null type
		return true;

	case ValueKind_FunctionOverload:
		*resultValue = opValue;
		return true;
	}

	Type* opType = opValue.getType();
	if (!m_prepareOperandFuncTable[opType->getTypeKind()]) { // nothing to prepare
		if (!opType->ensureLayout())
			return false;

		if (resultValue != &opValue)
			*resultValue = opValue;

		return true;
	}

	Value value = opValue;

	for (;;) {
		Type* type = value.getType();
		TypeKind typeKind = type->getTypeKind();
		ASSERT((size_t)typeKind < TypeKind__Count);

		if (!type->ensureLayout())
			return false;

		PrepareOperandFunc func = m_prepareOperandFuncTable[typeKind];
		if (!func)
			break;

		if (!(this->*func)(&value, opFlags))
			return false;

		if (value.getType() == type)
			break;
	}

	*resultValue = std::move(value);
	return true;
}

void
OperatorMgr::prepareArrayRef(
	const Value& value,
	Value* resultValue
) {
	ASSERT(isArrayRefType(value.getType()));
	DataPtrType* ptrType = (DataPtrType*)value.getType();
	DataPtrKind ptrKind = ptrType->getPtrKind();
	ArrayType* arrayType = (ArrayType*)ptrType->getTargetType();
	DataPtrType* resultType = arrayType->getElementType()->getDataPtrType(ptrType->getFlags() & PtrTypeFlag_All);
	if (value.getValueKind() == ValueKind_Const || ptrKind == DataPtrKind_Normal)
		resultValue->overrideType(value, resultType);
	else if (ptrKind != DataPtrKind_Lean)
		m_module->m_llvmIrBuilder.createGep2(value, arrayType, 0, resultType, resultValue);
	else {
		// get validator first (resultValue can point to value)
		LeanDataPtrValidator* validator = value.getLeanDataPtrValidator();
		m_module->m_llvmIrBuilder.createGep2(value, arrayType, 0, resultType, resultValue);
		resultValue->setLeanDataPtrValidator(validator);
	}
}

bool
OperatorMgr::awaitOperator(
	const Value& value,
	Value* resultValue
) {
	if (!m_module->hasCodeGen()) {
		if (resultValue)
			resultValue->setType(m_module->m_typeMgr.getPrimitiveType(TypeKind_Variant));

		return true;
	}

	Function* function = m_module->m_functionMgr.getCurrentFunction();
	if (function->getFunctionKind() != FunctionKind_AsyncSequencer)
		return err::fail("await can only be used in async functions");

	Value opPromiseValue;
	bool result = castOperator(value, m_module->m_typeMgr.getStdType(StdType_PromisePtr), &opPromiseValue);
	if (!result)
		return false;

	Value thisPromiseValue = m_module->m_functionMgr.getPromiseValue();
	ASSERT(thisPromiseValue);

	// modify Promise (adjust state, save pending promise)

	Value stateFieldValue;
	Value stateIdValue;
	Value pendingPromiseFieldValue;
	Value waitValue;

	size_t stateId = m_module->m_controlFlowMgr.getAsyncBlockArray().getCount();
	stateIdValue.setConstSizeT(stateId, m_module);

	result =
		memberOperator(opPromiseValue, "wait", &waitValue) &&
		getPromiseField(thisPromiseValue, "m_state", &stateFieldValue) &&
		storeDataRef(stateFieldValue, stateIdValue) &&
		getPromiseField(thisPromiseValue, "m_pendingPromise", &pendingPromiseFieldValue) &&
		storeDataRef(pendingPromiseFieldValue, opPromiseValue);

	if (!result)
		return false;

	// create and call resume function (either scheduled, or non-scheduled)

	Value resumeFuncValue;
	Value schedulerValue;

	BasicBlock* schedulerBlock = m_module->m_controlFlowMgr.createBlock("scheduler_block");
	BasicBlock* noSchedulerBlock = m_module->m_controlFlowMgr.createBlock("no_scheduler_block");
	BasicBlock* followBlock = m_module->m_controlFlowMgr.createBlock("follow_block");

	result =
		m_module->m_operatorMgr.getPromiseField(thisPromiseValue, "m_scheduler", &schedulerValue) &&
		m_module->m_operatorMgr.loadDataRef(&schedulerValue) &&
		m_module->m_controlFlowMgr.conditionalJump(schedulerValue, schedulerBlock, noSchedulerBlock, schedulerBlock) &&
		m_module->m_operatorMgr.binaryOperator(BinOpKind_At, function, schedulerValue, &resumeFuncValue) &&
		closureOperator(resumeFuncValue, thisPromiseValue, &resumeFuncValue) &&
		callOperator(waitValue, resumeFuncValue);

	if (!result)
		return false;

	m_module->m_controlFlowMgr.jump(followBlock, noSchedulerBlock);

	result =
		closureOperator(function, thisPromiseValue, &resumeFuncValue) &&
		callOperator(waitValue, resumeFuncValue);

	m_module->m_controlFlowMgr.follow(followBlock);

	Scope* scope = m_module->m_namespaceMgr.getCurrentScope();
	BasicBlock* block = m_module->m_controlFlowMgr.createAsyncBlock(scope);
	m_module->m_controlFlowMgr.asyncRet(block);

	// resumed -- fetch the result (re-throws the error, if any)

	return
		getPromiseField(thisPromiseValue, "m_pendingPromise", &pendingPromiseFieldValue) &&
		loadDataRef(pendingPromiseFieldValue, &opPromiseValue) &&
		memberOperator(opPromiseValue, "blockingWait", &waitValue) &&
		callOperator(waitValue, resultValue);
}

bool
OperatorMgr::getRegexGroup(
	size_t index,
	Value* resultValue
) {
	Scope* scope = m_module->m_namespaceMgr.findRegexScope();
	if (!scope)
		return err::fail("no regex groups are visible from here");

	if (!index) { // $0 is the match itself
		*resultValue = scope->m_regexMatchVariable;
		return true;
	}

	Value groupArrayValue;
	Value indexValue(index, m_module->m_typeMgr.getPrimitiveType(TypeKind_SizeT));
	Value groupValue;

	ConditionalExpr expr;

	bool result =
		m_module->m_controlFlowMgr.conditionalExpr_Condition(&expr, scope->m_regexMatchVariable) &&
		memberOperator(scope->m_regexMatchVariable, "m_groupArray", &groupArrayValue) &&
		binaryOperator(BinOpKind_Idx, groupArrayValue, indexValue, &groupValue) &&
		prepareOperand(&groupValue);

	m_module->m_controlFlowMgr.conditionalExpr_Else(&expr);

	return m_module->m_operatorMgr.conditionalOperator(
		&expr,
		groupValue,
		groupValue.getType()->getZeroValue(),
		resultValue
	);
}

//..............................................................................

} // namespace ct
} // namespace jnc
