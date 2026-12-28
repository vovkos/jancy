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
#include "jnc_rtl_Field.h"
#include "jnc_Construct.h"
#include "jnc_rt_Runtime.h"
#include "jnc_Runtime.h"

namespace jnc {
namespace rtl {

//..............................................................................

JNC_DEFINE_OPAQUE_CLASS_TYPE(
	Field,
	"jnc.Field",
	sl::g_nullGuid,
	-1,
	Field,
	NULL
)

JNC_BEGIN_TYPE_FUNCTION_MAP(Field)
	JNC_MAP_CONSTRUCTOR((&jnc::construct<Field, ct::Field*>))
	JNC_MAP_CONST_PROPERTY("m_type", &Field::getType)
	JNC_MAP_CONST_PROPERTY("m_offset", &Field::getOffset)
	JNC_MAP_CONST_PROPERTY("m_bitOffset", &Field::getBitOffset)
	JNC_MAP_CONST_PROPERTY("m_bitCount", &Field::getBitCount)
	JNC_MAP_CONST_PROPERTY("m_bitArrayElementCount", &Field::getBitArrayElementCount)
	JNC_MAP_CONST_PROPERTY("m_ptrTypeFlags", &Field::getPtrTypeFlags)
	JNC_MAP_FUNCTION("getValueString", &Field::getValueString)
JNC_END_TYPE_FUNCTION_MAP()

//..............................................................................

String
JNC_CDECL
Field::getValueString(
	Field* self,
	DataPtr valuePtr,
	String formatSpec
) {
	return valuePtr.m_p ?
		allocateString(self->m_item->getValueString(valuePtr.m_p, (formatSpec >> toAxl).szn())) :
		g_nullString;
}

//..............................................................................

} // namespace rtl
} // namespace jnc
