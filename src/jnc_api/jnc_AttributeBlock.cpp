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
#include "jnc_AttributeBlock.h"

#ifdef _JNC_DYNAMIC_EXTENSION_LIB
#	include "jnc_ExtensionLib.h"
#elif defined(_JNC_CORE)
#	include "jnc_ct_AttributeBlock.h"
#	include "jnc_ct_Variable.h"
#	include "jnc_ct_Function.h"
#	include "jnc_Variant.h"
#endif

//..............................................................................

#ifdef _JNC_DYNAMIC_EXTENSION_LIB

JNC_EXTERN_C
size_t
jnc_AttributeBlock_getAttributeCount(jnc_AttributeBlock* block) {
	return jnc_g_dynamicExtensionLibHost->m_attributeBlockFuncTable->m_getAttributeCountFunc(block);
}

JNC_EXTERN_C
jnc_Attribute*
jnc_AttributeBlock_getAttribute(
	jnc_AttributeBlock* block,
	size_t index
) {
	return jnc_g_dynamicExtensionLibHost->m_attributeBlockFuncTable->m_getAttributeFunc(block, index);
}

JNC_EXTERN_C
jnc_Attribute*
jnc_AttributeBlock_findAttribute(
	jnc_AttributeBlock* block,
	const char* name
) {
	return jnc_g_dynamicExtensionLibHost->m_attributeBlockFuncTable->m_findAttributeFunc(block, name);
}

JNC_EXTERN_C
jnc_Variant
jnc_AttributeBlock_getAttributeValue(
	jnc_AttributeBlock* block,
	const char* name
) {
	return jnc_g_dynamicExtensionLibHost->m_attributeBlockFuncTable->m_getAttributeValueFunc(block, name);
}

JNC_EXTERN_C
bool_t
jnc_AttributeBlock_findAttributeValue(
	jnc_AttributeBlock* block,
	const char* name,
	jnc_Variant* value
) {
	return jnc_g_dynamicExtensionLibHost->m_attributeBlockFuncTable->m_findAttributeValueFunc(block, name, value);
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

#else // _JNC_DYNAMIC_EXTENSION_LIB

JNC_EXTERN_C
JNC_EXPORT_O
jnc_Variant
jnc_Attribute_getValue(jnc_Attribute* attr) {
	return attr->getVariant();
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

JNC_EXTERN_C
JNC_EXPORT_O
size_t
jnc_AttributeBlock_getAttributeCount(jnc_AttributeBlock* block) {
	return block->getAttributeArray().getCount();
}

JNC_EXTERN_C
JNC_EXPORT_O
jnc_Attribute*
jnc_AttributeBlock_getAttribute(
	jnc_AttributeBlock* block,
	size_t index
) {
	return block->getAttributeArray()[index];
}

JNC_EXTERN_C
JNC_EXPORT_O
jnc_Attribute*
jnc_AttributeBlock_findAttribute(
	jnc_AttributeBlock* block,
	const char* name
) {
	return block->findAttribute(name);
}

JNC_EXTERN_C
JNC_EXPORT_O
jnc_Variant
jnc_AttributeBlock_getAttributeValue(
	jnc_AttributeBlock* block,
	const char* name
) {
	return block->getAttributeValue(name);
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_AttributeBlock_findAttributeValue(
	jnc_AttributeBlock* block,
	const char* name,
	jnc_Variant* value
) {
	return block->findAttributeValue(name, value);
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_AttributeBlock_ensureAttributeValuesReady(jnc_AttributeBlock* block) {
	return block->ensureAttributeValuesReady();
}

#endif // _JNC_DYNAMIC_EXTENSION_LIB

//..............................................................................
