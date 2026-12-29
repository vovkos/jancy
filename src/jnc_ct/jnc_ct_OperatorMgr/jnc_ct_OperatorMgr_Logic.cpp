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

namespace jnc {
namespace ct {

//..............................................................................

bool
OperatorMgr::logicalOrOperator(
	LogicalExpr* expr,
	const Value& rawOpValue1,
	const Value& rawOpValue2,
	Value* resultValue
) {
	bool result;

	Value unusedResultValue;
	if (!resultValue)
		resultValue = &unusedResultValue;

	if (expr->m_condition != ConstBool_Undefined) {
		result = castOperator(rawOpValue2, TypeKind_Bool1, resultValue);
		if (!result)
			return false;

		if (expr->m_condition) { // the second operand is discarded
			m_module->m_controlFlowMgr.leaveUnreachableCode(expr->m_opBlock1);
			resultValue->setConstBool1(true, m_module);
		}

		return true;
	}

	BasicBlock* prevBlock = m_module->m_controlFlowMgr.setCurrentBlock(expr->m_opBlock1);

	OverloadableFunction function = getOverloadedBinaryOperator(BinOpKind_LogOr, rawOpValue1);
	if (function) {
		m_module->m_controlFlowMgr.follow(expr->m_opBlock2);
		m_module->m_controlFlowMgr.setCurrentBlock(prevBlock);

		sl::BoxList<Value> argList;
		argList.insertTail(rawOpValue1);
		argList.insertTail(rawOpValue2);
		return callOperator(function, &argList, resultValue);
	}

	BasicBlock* phiBlock = m_module->m_controlFlowMgr.createBlock("and_phi");
	BasicBlock* falseBlock2 = m_module->m_controlFlowMgr.createBlock("op2_false");

	Value opValue1;
	result = m_module->m_operatorMgr.castOperator(rawOpValue1, TypeKind_Bool1, &opValue1);
	if (!result)
		return false;

	BasicBlock* jumpBlock1 = m_module->m_controlFlowMgr.getCurrentBlock();
	result = m_module->m_controlFlowMgr.conditionalJump(opValue1, phiBlock, expr->m_opBlock2, prevBlock);
	ASSERT(result);

	Value opValue2;
	result = m_module->m_operatorMgr.castOperator(rawOpValue2, TypeKind_Bool1, &opValue2);
	if (!result)
		return false;

	BasicBlock* jumpBlock2 = m_module->m_controlFlowMgr.getCurrentBlock();
	result = m_module->m_controlFlowMgr.conditionalJump(opValue2, phiBlock, falseBlock2, falseBlock2);
	ASSERT(result);

	Type* type = m_module->m_typeMgr.getPrimitiveType(TypeKind_Bool1);
	Value trueValue(true, type);
	Value falseValue((int64_t)false, type);

	Value valueArray[] = {
		trueValue,
		trueValue,
		falseValue,
	};

	BasicBlock* blockArray[] = {
		jumpBlock1,
		jumpBlock2,
		falseBlock2,
	};

	m_module->m_controlFlowMgr.follow(phiBlock);

	if (!m_module->hasCodeGen())
		resultValue->setType(type);
	else
		m_module->m_llvmIrBuilder.createPhi(valueArray, blockArray, 3, resultValue);

	return true;
}

bool
OperatorMgr::logicalAndOperator(
	LogicalExpr* expr,
	const Value& rawOpValue1,
	const Value& rawOpValue2,
	Value* resultValue
) {
	bool result;

	Value unusedResultValue;
	if (!resultValue)
		resultValue = &unusedResultValue;

	if (expr->m_condition != ConstBool_Undefined) {
		result = castOperator(rawOpValue2, TypeKind_Bool1, resultValue);
		if (!result)
			return false;

		if (!expr->m_condition) { // the second operand is discarded
			m_module->m_controlFlowMgr.leaveUnreachableCode(expr->m_opBlock1);
			resultValue->setConstBool1(false, m_module);
		}

		return true;
	}

	BasicBlock* prevBlock = m_module->m_controlFlowMgr.setCurrentBlock(expr->m_opBlock1);

	OverloadableFunction function = getOverloadedBinaryOperator(BinOpKind_LogAnd, rawOpValue1);
	if (function) {
		m_module->m_controlFlowMgr.follow(expr->m_opBlock2);
		m_module->m_controlFlowMgr.setCurrentBlock(prevBlock);

		sl::BoxList<Value> argList;
		argList.insertTail(rawOpValue1);
		argList.insertTail(rawOpValue2);
		return callOperator(function, &argList, resultValue);
	}

	BasicBlock* lastBlock = m_module->m_controlFlowMgr.getCurrentBlock();
	BasicBlock* phiBlock = m_module->m_controlFlowMgr.createBlock("and_phi");
	BasicBlock* trueBlock2 = m_module->m_controlFlowMgr.createBlock("op2_true");

	Value opValue1;
	result = m_module->m_operatorMgr.castOperator(rawOpValue1, TypeKind_Bool1, &opValue1);
	if (!result)
		return false;

	BasicBlock* jumpBlock1 = m_module->m_controlFlowMgr.getCurrentBlock();
	result = m_module->m_controlFlowMgr.conditionalJump(opValue1, expr->m_opBlock2, phiBlock, prevBlock);
	ASSERT(result);

	Value opValue2;
	result = m_module->m_operatorMgr.castOperator(rawOpValue2, TypeKind_Bool1, &opValue2);
	if (!result)
		return false;

	BasicBlock* jumpBlock2 = m_module->m_controlFlowMgr.getCurrentBlock();
	result = m_module->m_controlFlowMgr.conditionalJump(opValue2, trueBlock2, phiBlock);
	ASSERT(result);

	Type* type = m_module->m_typeMgr.getPrimitiveType(TypeKind_Bool1);
	Value trueValue(true, type);
	Value falseValue((int64_t)false, type);

	Value valueArray[] = {
		falseValue,
		falseValue,
		trueValue,
	};

	BasicBlock* blockArray[] = {
		jumpBlock1,
		jumpBlock2,
		trueBlock2,
	};

	m_module->m_controlFlowMgr.follow(phiBlock);

	if (!m_module->hasCodeGen())
		resultValue->setType(type);
	else
		m_module->m_llvmIrBuilder.createPhi(valueArray, blockArray, 3, resultValue);

	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
