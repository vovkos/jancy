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

#pragma once

#include "jnc_ct_Function.h"

namespace jnc {
namespace ct {

//..............................................................................

class ThunkFunction: public CompilableFunction {
	friend class FunctionMgr;

protected:
	Function* m_targetFunction;
	FunctionType* m_targetFunctionType; // folded

public:
	ThunkFunction() {
		m_functionKind = FunctionKind_Thunk;
		m_targetFunction = NULL;
		m_targetFunctionType = NULL;
	}

	virtual
	bool
	compile();
};

//..............................................................................

} // namespace ct
} // namespace jnc
