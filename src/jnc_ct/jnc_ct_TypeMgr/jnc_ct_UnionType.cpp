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
#include "jnc_ct_UnionType.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

Field*
UnionType::createFieldImpl(
	const sl::StringRef& name,
	Type* type,
	size_t bitCount,
	uint_t ptrTypeFlags,
	sl::List<Token>* constructor,
	sl::List<Token>* initializer
) {
	Field* field = m_module->m_typeMgr.createField(
		name,
		type,
		bitCount,
		ptrTypeFlags,
		constructor,
		initializer
	);

	field->m_parentNamespace = this;

	if (name.isEmpty()) {
		m_unnamedFieldArray.append(field);
	} else if (name[0] != '!') { // internal field
		bool result = addItem(field);
		if (!result)
			return NULL;
	}

	m_fieldArray.append(field);
	return field;
}

bool
UnionType::calcLayout() {
	bool result =
		ensureNamespaceReady() &&
		ensureAttributeValuesReady();

	if (!result)
		return false;

	Type* largestFieldType = NULL;
	size_t largestAlignment = 1;

	size_t count = m_fieldArray.getCount();
	for (size_t i = 0; i < count; i++) {
		Field* field = m_fieldArray[i];

		result = field->m_type->ensureLayout();
		if (!result)
			return false;

		uint_t fieldTypeFlags = field->m_type->getFlags();
		size_t fieldAlignment = field->m_type->getAlignment();

		if (!(fieldTypeFlags & TypeFlag_Pod)) {
			err::setError("non-POD '%s' cannot be a union member", field->m_type->getTypeString().sz());
			field->pushSrcPosError();
			return false;
		}

		if (largestAlignment < field->m_type->getAlignment())
			largestAlignment = field->m_type->getAlignment();

		if (field->m_bitCount && !layoutBitField(field)) {
			field->pushSrcPosError();
			return false;
		}

		if (!largestFieldType || field->getStorageSize() > largestFieldType->getSize()) {
			largestFieldType = field->isBitArray() ?
				field->m_type->getArrayType(field->m_bitArrayUnitCount) :
				field->m_type;

			result = largestFieldType->ensureLayout();
			if (!result)
				return false;
		}

		field->m_llvmIndex = i; // llvmIndex is used in unions!

		if (field->m_parentNamespace == this) // skip property fields
			if (isConstructibleType(field->m_type)) {
				m_fieldInitializeArray.append(field);
				m_constructorThinThisFlag &= ((DerivableType*)field->m_type)->getConstructorThinThisFlag();
			} else if (!field->m_initializer.isEmpty())
				m_fieldInitializeArray.append(field);
	}

	if (!largestFieldType) {
		err::setError("empty union '%s'", getItemName().sz());
		pushSrcPosError();
		return false;
	}

	m_structType->createField(largestFieldType);
	m_structType->m_alignment = AXL_MIN(largestAlignment, m_structType->m_fieldAlignment);

	result = m_structType->ensureLayout();
	if (!result)
		return false;

	scanStaticVariables();
	scanPropertyCtorDtors();

	if (!m_propertyDestructArray.isEmpty())
		return err::fail("invalid property destructor in 'union'");

	result = createDefaultMethods();
	if (!result)
		return false;

	m_size = m_structType->getSize();
	m_alignment = m_structType->getAlignment();

	if (m_size > TypeSizeLimit_StackAllocSize)
		m_flags |= TypeFlag_NoStack;

	return true;
}

bool
UnionType::layoutBitField(Field* field) {
	bool result = field->prepareBitField();
	if (!result)
		return false;

	// bit fields in unions are never merged

	size_t baseBitCount = field->m_type->getSize() * 8;
	field->m_bitOffset = (field->m_ptrTypeFlags & PtrTypeFlag_BigEndian) ? baseBitCount - field->m_bitCount : 0;
	if (field->isBitArray())
		field->layoutBitArray();

	return true;
}

void
UnionType::prepareLlvmDiType() {
	m_llvmDiType = m_module->m_llvmDiBuilder.createEmptyUnionType(this);
	m_llvmDiType = m_module->m_llvmDiBuilder.setUnionTypeBody(this);
}

//..............................................................................

} // namespace ct
} // namespace jnc
