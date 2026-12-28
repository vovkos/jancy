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

#include "jnc_DerivableType.h"
#include "jnc_ct_Type.h"

namespace jnc {
namespace ct {

//..............................................................................

class Field:
	public ModuleItemWithDecl<>,
	public ModuleItemInitializer {
	friend class Parser;
	friend class TypeMgr;
	friend class MemberBlock;
	friend class DerivableType;
	friend class Property;
	friend class StructType;
	friend class UnionType;
	friend class ClassType;
	friend class VariableMgr;

protected:
	Type* m_type;
	size_t m_offset;
	uint_t m_bitOffset;
	uint_t m_bitCount;
	size_t m_bitArrayElementCount; // 0 if not a bit array
	size_t m_bitArrayUnitCount; // a unit is m_type
	uint_t m_ptrTypeFlags;
	uint_t m_llvmIndex;

	sl::List<Token> m_constructor;
	sl::List<Token> m_bitArrayElementCountInitializer;

public:
	Field();

	Type*
	getType() {
		return m_type;
	}

	DerivableType*
	getParentType();

	size_t
	getOffset() {
		return m_offset;
	}

	uint_t
	getBitOffset() {
		return m_bitOffset;
	}

	uint_t
	getBitCount() {
		return m_bitCount;
	}

	bool
	isBitArray() {
		ASSERT(m_bitArrayElementCountInitializer.isEmpty()); // the element count is calculated during layout
		return m_bitArrayElementCount != 0;
	}

	size_t
	getBitArrayElementCount() {
		return m_bitArrayElementCount;
	}

	size_t
	getStorageSize() {
		return isBitArray() ? m_type->getSize() * m_bitArrayUnitCount : m_type->getSize();
	}

	uint_t
	getPtrTypeFlags() {
		return m_ptrTypeFlags;
	}

	uint_t
	getLlvmIndex() {
		return m_llvmIndex;
	}

	sl::List<Token>*
	getConstructor() {
		return &m_constructor;
	}

	DataPtrType*
	getDataPtrType(
		TypeKind typeKind,
		uint_t flags = 0
	);

	DataPtrType*
	getDataPtrType(uint_t flags = 0) {
		return getDataPtrType(TypeKind_DataPtr, flags);
	}

	sl::StringRef
	getValueString(
		const void* p, // points to the field
		const char* formatSpec = NULL
	);

	virtual
	Type*
	getItemType() {
		return m_type;
	}

	virtual
	bool
	generateDocumentation(
		const sl::StringRef& outputDir,
		sl::String* itemXml,
		sl::String* indexXml
	);

protected:
	virtual
	sl::StringRef
	createItemString(size_t index);

	bool
	prepareBitField();

	void
	layoutBitArray(); // call after calculating m_bitOffset of the first element

	uint_t
	getLastBitOffset();

	size_t
	getBitArrayElementPos(
		size_t i,
		uint_t* bitOffset
	) {
		ASSERT(i < m_bitArrayElementCount);
		return jnc::getBitArrayElementPos(m_type, m_bitOffset, m_bitCount, m_ptrTypeFlags, i, bitOffset);
	}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
Field::Field() {
	m_itemKind = ModuleItemKind_Field;
	m_type = NULL;
	m_offset = 0;
	m_bitOffset = 0;
	m_bitCount = 0;
	m_bitArrayElementCount = 0;
	m_bitArrayUnitCount = 0;
	m_ptrTypeFlags = 0;
	m_llvmIndex = -1;
}

//..............................................................................

} // namespace ct
} // namespace jnc
