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

#define _JNC_TEMPLATE_H

#include "jnc_Type.h"

/// \addtogroup template
/// @{

//..............................................................................

JNC_EXTERN_C
jnc_Type*
jnc_TemplateArgType_getDefaultType(jnc_TemplateArgType* type);

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

#if (!defined _JNC_CORE && defined __cplusplus)

struct jnc_TemplateArgType: jnc_Type {
	jnc_Type*
	getDefaultType() {
		return jnc_TemplateArgType_getDefaultType(this);
	}
};

#endif // _JNC_CORE

//..............................................................................

JNC_EXTERN_C
jnc_TypeKind
jnc_Template_getTypeKind(jnc_Template* templ);

JNC_INLINE
uint_t
jnc_Template_getTypeKindFlags(jnc_Template* templ) {
	return jnc_getTypeKindFlags(jnc_Template_getTypeKind(templ));
}

JNC_EXTERN_C
jnc_Type*
jnc_Template_getDeclType(jnc_Template* templ);

JNC_EXTERN_C
size_t
jnc_Template_getArgCount(jnc_Template* templ);

JNC_EXTERN_C
jnc_TemplateArgType*
jnc_Template_getArg(
	jnc_Template* templ,
	size_t index
);

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

#if (!defined _JNC_CORE && defined __cplusplus)

struct jnc_Template: jnc_ModuleItem {
	jnc_TypeKind
	getTypeKind() {
		return jnc_Template_getTypeKind(this);
	}

	uint_t
	getTypeKindFlags() {
		return jnc_Template_getTypeKindFlags(this);
	}

	jnc_Type*
	getDeclType() {
		return jnc_Template_getDeclType(this);
	}

	size_t
	getArgCount() {
		return jnc_Template_getArgCount(this);
	}

	jnc_TemplateArgType*
	getArg(size_t index) {
		return jnc_Template_getArg(this, index);
	}
};

#endif // _JNC_CORE

//..............................................................................

/// @}
