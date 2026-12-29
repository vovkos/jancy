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
#include "jnc_ct_AttributeMgr.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

AttributeMgr::AttributeMgr() {
	m_module = Module::getCurrentConstructedModule();
	ASSERT(m_module);
}

Attribute*
AttributeMgr::createAttribute(
	const sl::StringRef& name,
	sl::List<Token>* initializer
) {
	Attribute* attribute = new Attribute;
	attribute->m_module = m_module;
	attribute->m_name = name;

	if (initializer)
		sl::takeOver(&attribute->m_initializer, initializer);

	m_attributeList.insertTail(attribute);
	return attribute;
}

AttributeBlock*
AttributeMgr::createAttributeBlock() {
	AttributeBlock* attributeBlock = new AttributeBlock;
	attributeBlock->m_module = m_module;
	m_attributeBlockList.insertTail(attributeBlock);
	return attributeBlock;
}

AttributeBlock*
AttributeMgr::createDynamicAttributeBlock(
	AttributeBlock* staticBlock,
	const Variant* valueArray,
	size_t valueCount
) {
	ASSERT(
		(staticBlock->m_flags & AttributeBlockFlag_ValuesReady) &&
		!(staticBlock->m_flags & AttributeBlockFlag_Dynamic) &&
		valueCount == staticBlock->m_dynamicAttributeCount
	);

	AttributeBlock* attributeBlock = new AttributeBlock;
	attributeBlock->m_module = m_module;
	attributeBlock->m_parentUnit = staticBlock->m_parentUnit;
	attributeBlock->m_parentNamespace = staticBlock->m_parentNamespace;
	attributeBlock->m_pos = staticBlock->m_pos;
	attributeBlock->m_flags |= AttributeBlockFlag_Dynamic | AttributeBlockFlag_ValuesReady;
	attributeBlock->m_staticBlock = staticBlock;
	attributeBlock->m_dynamicAttributeArray = new Attribute[valueCount];
	attributeBlock->m_dynamicAttributeCount = valueCount;

	const sl::Array<Attribute*>& staticAttributeArray = staticBlock->m_attributeArray;
	size_t count = staticAttributeArray.getCount();
	for (size_t i = 0; i < count; i++) {
		Attribute* placeholder = staticAttributeArray[i];
		if (!(placeholder->m_flags & AttributeFlag_DynamicValue))
			continue;

		size_t j = placeholder->m_dynamicIdx;
		ASSERT(j < valueCount);

		Attribute* attribute = &attributeBlock->m_dynamicAttributeArray[j];
		attribute->m_flags |= AttributeFlag_Dynamic | AttributeFlag_ValueReady | AttributeFlag_VariantReady;
		attribute->m_module = m_module;
		attribute->m_parentUnit = placeholder->m_parentUnit;
		attribute->m_parentNamespace = placeholder->m_parentNamespace;
		attribute->m_name = placeholder->m_name;
		attribute->m_pos = placeholder->m_pos;
		attribute->m_variant = valueArray[j];
	}

	return attributeBlock;
}

//..............................................................................

} // namespace ct
} // namespace jnc
