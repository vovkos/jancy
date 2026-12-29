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

#include "jnc_AttributeBlock.h"
#include "jnc_ct_AttributeBlock.h"
#include "jnc_ct_Value.h"

namespace jnc {
namespace ct {

//..............................................................................

enum AttributeFlag {
	AttributeFlag_ValueReady   = 0x010000,
	AttributeFlag_VariantReady = 0x020000,
	AttributeFlag_Shared       = 0x040000,
	AttributeFlag_Dynamic      = 0x080000,
	AttributeFlag_DynamicValue = 0x100000,
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

enum AttributeBlockFlag {
	AttributeBlockFlag_ValuesReady = 0x010000,
	AttributeBlockFlag_Dynamic     = 0x080000,
};

//..............................................................................

class Attribute:
	public ModuleItemWithDecl<>,
	public ModuleItemInitializer {
	friend class AttributeBlock;
	friend class AttributeMgr;

protected:
	Value m_value;
	Variant m_variant;
	size_t m_dynamicIdx; // AttributeFlag_DynamicValue: index of the value in a dynamic block

public:
	Attribute();

	virtual
	Type*
	getItemType() {
		return getValue().getType();
	}

	const Value&
	getValue();

	const Variant&
	getVariant() {
		ensureVariantReady();
		return m_variant;
	}

	size_t
	getDynamicIdx() {
		ASSERT(m_flags & AttributeFlag_DynamicValue);
		return m_dynamicIdx;
	}

	bool
	ensureValueReady() {
		return (m_flags & AttributeFlag_ValueReady) || prepareValue(false);
	}

	void
	ensureVariantReady() {
		if (!(m_flags & AttributeFlag_VariantReady))
			prepareVariant();
	}

protected:
	bool
	prepareValue(bool isDynamic);

	void
	prepareVariant();
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
Attribute::Attribute() {
	m_itemKind = ModuleItemKind_Attribute;
	m_variant = g_nullVariant;
	m_dynamicIdx = -1;
}

inline
const Value&
Attribute::getValue() {
	if (!(m_flags & AttributeFlag_ValueReady))
		TRACE("-- WARNING: accessing an unready attribute value\n");

	return m_value;
}

//..............................................................................

// a dynamic block keeps a static block (flattened, with placeholders for dynamic values)
// plus the dynamic values only

class AttributeBlock: public ModuleItemWithDecl<> {
	friend class Parser;
	friend class AttributeMgr;

protected:
	sl::Array<Attribute*> m_attributeArray;
	sl::StringHashTable<Attribute*> m_attributeMap;
	AttributeBlock* m_staticBlock; // dynamic blocks only
	Attribute* m_dynamicAttributeArray; // dynamic blocks only
	size_t m_dynamicAttributeCount;

public:
	AttributeBlock();

	virtual
	~AttributeBlock() {
		delete[] m_dynamicAttributeArray;
	}

	const sl::Array<Attribute*>&
	getAttributeArray() {
		ASSERT(!(m_flags & AttributeBlockFlag_Dynamic));
		return m_attributeArray;
	}

	size_t
	getAttributeCount() {
		return m_staticBlock ? m_staticBlock->m_attributeArray.getCount() : m_attributeArray.getCount();
	}

	Attribute*
	getAttribute(size_t i);

	Attribute*
	findAttribute(const sl::StringRef& name);

	Variant
	getAttributeValue(const sl::StringRef& name);

	bool
	findAttributeValue(
		const sl::StringRef& name,
		Variant* value // may be NULL
	);

	size_t
	getDynamicAttributeCount() {
		return m_dynamicAttributeCount;
	}

	Attribute*
	getDynamicAttribute(size_t i) {
		ASSERT((m_flags & AttributeBlockFlag_Dynamic) && i < m_dynamicAttributeCount);
		return &m_dynamicAttributeArray[i];
	}

	bool
	addAttribute(Attribute* attribute);

	void
	addAttributeBlock(AttributeBlock* attributeBlock);

	bool
	ensureAttributeValuesReady() {
		return (m_flags & AttributeBlockFlag_ValuesReady) || prepareAttributeValues(false);
	}

protected:
	bool
	prepareAttributeValues(bool isDynamic);

	Attribute*
	getDynamicAttributeIfPlaceholder(Attribute* attribute);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
AttributeBlock::AttributeBlock() {
	m_itemKind = ModuleItemKind_AttributeBlock;
	m_staticBlock = NULL;
	m_dynamicAttributeArray = NULL;
	m_dynamicAttributeCount = 0;
}

inline
Attribute*
AttributeBlock::getDynamicAttributeIfPlaceholder(Attribute* attribute) {
	ASSERT(m_flags & AttributeBlockFlag_Dynamic);

	if (!attribute || !(attribute->m_flags & AttributeFlag_DynamicValue))
		return attribute;

	ASSERT(attribute->m_dynamicIdx < m_dynamicAttributeCount);
	return &m_dynamicAttributeArray[attribute->m_dynamicIdx];
}

inline
Attribute*
AttributeBlock::getAttribute(size_t i) {
	return m_staticBlock ?
		getDynamicAttributeIfPlaceholder(m_staticBlock->m_attributeArray[i]) :
		m_attributeArray[i];
}

inline
Attribute*
AttributeBlock::findAttribute(const sl::StringRef& name) {
	return m_staticBlock ?
		getDynamicAttributeIfPlaceholder(m_staticBlock->m_attributeMap.findValue(name, NULL)) :
		m_attributeMap.findValue(name, NULL);
}

inline
Variant
AttributeBlock::getAttributeValue(const sl::StringRef& name) {
	Attribute* attribute = findAttribute(name);
	return attribute ? attribute->getVariant() : g_nullVariant;
}

inline
bool
AttributeBlock::findAttributeValue(
	const sl::StringRef& name,
	Variant* value
) {
	Attribute* attribute = findAttribute(name);
	if (!attribute)
		return false;

	if (value)
		*value = attribute->getVariant();

	return true;
}

//..............................................................................

inline
Attribute*
ModuleItemDecl::findAttribute(const sl::StringRef& name) const {
	return m_attributeBlock ? m_attributeBlock->findAttribute(name) : NULL;
}

inline
Variant
ModuleItemDecl::getAttributeValue(const sl::StringRef& name) const {
	return m_attributeBlock ? m_attributeBlock->getAttributeValue(name) : g_nullVariant;
}

inline
bool
ModuleItemDecl::findAttributeValue(
	const sl::StringRef& name,
	Variant* value
) const {
	return m_attributeBlock && m_attributeBlock->findAttributeValue(name, value);
}

inline
bool
ModuleItemDecl::ensureAttributeValuesReady() {
	return m_attributeBlock ? m_attributeBlock->ensureAttributeValuesReady() : true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
