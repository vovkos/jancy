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

#include "jnc_ct_Type.h"

namespace jnc {
namespace ct {

//..............................................................................

class DataPtrType: public Type {
	friend class TypeMgr;

protected:
	Type* m_targetType;
	uint_t m_bitOffset; // PtrTypeFlag_BitField only
	uint_t m_bitCount;  // PtrTypeFlag_BitField only

public:
	DataPtrType();

	DataPtrKind
	getPtrKind() {
		return getDataPtrKindFromFlags(m_flags);
	}

	ConstKind
	getConstKind() {
		return getConstKindFromFlags(m_flags);
	}

	Type*
	getTargetType() {
		return m_targetType;
	}

	size_t
	getBitOffset() {
		return m_bitOffset;
	}

	size_t
	getBitCount() {
		return m_bitCount;
	}

	DataPtrType*
	getSafePtrType() {
		return !(m_flags & PtrTypeFlag_Safe) ?
			overrideFlags(m_flags | PtrTypeFlag_Safe) :
			this;
	}

	DataPtrType*
	getUnsafePtrType() {
		return (m_flags & PtrTypeFlag_Safe) ?
			overrideFlags(m_flags & ~PtrTypeFlag_Safe) :
			this;
	}

	DataPtrType*
	getConstKindPtrType(ConstKind constKind) {
		return getConstKindFromFlags(m_flags) != constKind ?
			overrideFlags(m_flags & ~PtrTypeFlag_ConstKindMask | constKind) :
			this;
	}

	static
	sl::String
	createSignature(
		Type* targetType,
		uint_t bitOffset,
		uint_t bitCount,
		TypeKind typeKind,
		uint_t flags
	);

	virtual
	void
	markGcRoots(
		const void* p,
		rt::GcHeap* gcHeap
	);

	uint64_t
	loadBigEndianOrBitFieldValue(const void* p) {
		return loadBigEndianOrBitFieldValue(p, m_targetType, m_bitOffset, m_bitCount, m_flags);
	}

	static
	uint64_t
	loadBigEndianOrBitFieldValue(
		const void* p,
		Type* targetType,
		uint_t bitOffset,
		uint_t bitCount,
		uint_t flags
	);

	sl::StringRef
	getTargetValueString(
		const void* p,
		const char* formatSpec = NULL
	);

	virtual
	bool
	deduceTemplateArgs(
		sl::Array<Type*>* templateArgTypeArray,
		Type* referenceType
	);

protected:
	DataPtrType*
	overrideFlags(uint_t flags) { // keeps the bit offset & count of a bit field
		flags &= PtrTypeFlag_All;
		return (flags & PtrTypeFlag_BitField) ?
			m_targetType->getDataPtrType(m_bitOffset, m_bitCount, m_typeKind, flags) :
			m_targetType->getDataPtrType(m_typeKind, flags);
	}

	virtual
	bool
	resolveImports() {
		return m_targetType->ensureNoImports();
	}

	virtual
	bool
	calcLayout();

	virtual
	Type*
	calcFoldedDualType(
		AccessKind accessKind,
		ConstKind constKind
	);

	virtual
	Type*
	calcDualConstType(
		Type* ctype,
		ConstKind constKind // ConstKind_AutoConst or ConstKind_ReadOnly
	);

	virtual
	void
	prepareSignature() {
		m_signature = createSignature(m_targetType, m_bitOffset, m_bitCount, m_typeKind, m_flags);
		m_flags |= m_targetType->getFlags() & TypeFlag_SignatureMask;
	}

	virtual
	sl::StringRef
	createItemString(size_t index);

	virtual
	void
	prepareLlvmType();

	virtual
	void
	prepareLlvmDiType();

	virtual
	void
	prepareTypeVariable() {
		prepareSimpleTypeVariable(StdType_DataPtrType);
	}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
DataPtrType::DataPtrType() {
	m_typeKind = TypeKind_DataPtr;
	m_targetType = NULL;
	m_alignment = sizeof(void*);
	m_bitOffset = 0;
	m_bitCount = 0;
}

inline
sl::StringRef
DataPtrType::getTargetValueString(
	const void* p,
	const char* formatSpec
) {
	if (!(m_flags & (PtrTypeFlag_BigEndian | PtrTypeFlag_BitField)))
		return m_targetType->getValueString(p, formatSpec);

	uint64_t x = loadBigEndianOrBitFieldValue(p);
	return m_targetType->getValueString(&x, formatSpec);
}

//..............................................................................

} // namespace ct
} // namespace jnc
