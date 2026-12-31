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

#include "jnc_rtl_ModuleItem.h"
#include "jnc_ct_AttributeBlock.h"

namespace jnc {
namespace rtl {

JNC_DECLARE_OPAQUE_CLASS_TYPE(Attribute)
JNC_DECLARE_OPAQUE_CLASS_TYPE(AttributeBlock)

class AttributeBlock;

//..............................................................................

class Attribute:
	public ModuleItemBase<ct::Attribute>,
	public ModuleItemDecl,
	public ModuleItemInitializer {
	friend class AttributeBlock;

protected:
	AttributeBlock* m_dynamicBlock; // owns the dynamic ct::Attribute

public:
	Attribute(ct::Attribute* attribute):
		ModuleItemBase(attribute),
		ModuleItemDecl(attribute),
		ModuleItemInitializer(attribute) {
		m_dynamicBlock = NULL;
	}

	void
	JNC_CDECL
	markOpaqueGcRoots(jnc::GcHeap* gcHeap);

	static
	Variant
	JNC_CDECL
	getValue(Attribute* self) {
		return self->m_item->getVariant();
	}
};

//..............................................................................

class AttributeBlock:
	public ModuleItemBase<ct::AttributeBlock>,
	public ModuleItemDecl {

public:
	AttributeBlock(ct::AttributeBlock* block):
		ModuleItemBase(block),
		ModuleItemDecl(block) {}

	~AttributeBlock() {
		if (m_item->getFlags() & ct::AttributeBlockFlag_Dynamic)
			delete m_item;
	}

	void
	JNC_CDECL
	markOpaqueGcRoots(jnc::GcHeap* gcHeap);

	size_t
	JNC_CDECL
	getAttributeCount() {
		return m_item->getAttributeCount();
	}

	Attribute*
	JNC_CDECL
	getAttribute(size_t i) {
		return i < m_item->getAttributeCount() ? getAttributeImpl(m_item->getAttribute(i)) : NULL;
	}

	bool
	JNC_CDECL
	hasAttribute(String name) {
		return m_item->findAttribute(name >> toAxl) != NULL;
	}

	Attribute*
	JNC_CDECL
	findAttribute(String name) {
		return getAttributeImpl(m_item->findAttribute(name >> toAxl));
	}

	static
	Variant
	JNC_CDECL
	getAttributeValue(
		AttributeBlock* self,
		String name
	) {
		return self->m_item->getAttributeValue(name >> toAxl);
	}

	bool
	JNC_CDECL
	findAttributeValue(
		String name,
		Variant* value
	) {
		return m_item->findAttributeValue(name >> toAxl, value);
	}

protected:
	Attribute*
	getAttributeImpl(ct::Attribute* attribute);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
Attribute*
AttributeBlock::getAttributeImpl(ct::Attribute* attribute) {
	if (!attribute || !(attribute->getFlags() & ct::AttributeFlag_Dynamic))
		return rtl::getAttribute(attribute);

	Attribute* attribute_rtl = (Attribute*)(void*)createIntrospectionClass(attribute, StdType_Attribute);
	attribute_rtl->m_dynamicBlock = this;
	return attribute_rtl;
}

//..............................................................................

} // namespace rtl
} // namespace jnc
