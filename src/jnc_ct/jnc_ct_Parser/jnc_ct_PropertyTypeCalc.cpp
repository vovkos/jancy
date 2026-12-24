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
#include "jnc_ct_PropertyTypeCalc.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

bool
PropertyTypeCalc::addAccessor(
	FunctionKind functionKind,
	FunctionType* type
) {
	switch (functionKind) {
	case FunctionKind_Getter:
		if (m_getterType)
			return err::fail("property type already has a getter");

		m_getterType = type;
		return true;

	case FunctionKind_Setter:
		return m_setterType.addOverload(type) != -1;

	default:
		return err::fail("property types can only have accessors");
	}
}

PropertyType*
PropertyTypeCalc::calcType(uint_t flags) {
	if (!m_getterType)
		return err::fail<PropertyType*>(NULL, "incomplete property type: no 'get' method");

	return checkPropertyAccessorTypes(m_getterType, m_setterType) ?
		m_getterType->getModule()->m_typeMgr.getPropertyType(m_getterType, m_setterType, flags) :
		NULL;
}

//..............................................................................

} // namespace ct
} // namespace jnc
