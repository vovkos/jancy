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
#include "jnc_ct_UnOp_Inc.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

bool
UnOp_Inc::op(
	const Value& opValue,
	Value* resultValue
) {
	Value oneValue;
	oneValue.setConstInt32(1, m_module);
	BinOpKind binOpKind = m_opKind == UnOpKind_Inc ? BinOpKind_AddAssign : BinOpKind_SubAssign;
	bool result = m_module->m_operatorMgr.binaryOperator(binOpKind, opValue, oneValue);
	if (!result)
		return false;

	*resultValue = opValue;
	return true;
}

//..............................................................................

bool
UnOp_PostInc::op(
	const Value& opValue,
	Value* resultValue
) {
	bool result;

	Value oldValue;
	result = m_module->m_operatorMgr.prepareOperand(opValue, &oldValue);
	if (!result)
		return false;

	Value oneValue;
	oneValue.setConstInt32(1, m_module);
	BinOpKind binOpKind = m_opKind == UnOpKind_PostInc ? BinOpKind_AddAssign : BinOpKind_SubAssign;
	result = m_module->m_operatorMgr.binaryOperator(binOpKind, opValue, oneValue);
	if (!result)
		return false;

	*resultValue = std::move(oldValue);
	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
