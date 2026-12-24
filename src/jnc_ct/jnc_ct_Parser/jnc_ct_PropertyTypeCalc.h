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

#include "jnc_ct_PropertyType.h"

namespace jnc {
namespace ct {

//..............................................................................

// calculates the type of an anonymous property from its accessors: property { ... }

class PropertyTypeCalc {
protected:
	FunctionType* m_getterType;
	FunctionTypeOverload m_setterType;

public:
	PropertyTypeCalc() {
		m_getterType = NULL;
	}

	bool
	addAccessor(
		FunctionKind functionKind,
		FunctionType* type
	);

	PropertyType*
	calcType(uint_t flags);
};

//..............................................................................

} // namespace ct
} // namespace jnc
