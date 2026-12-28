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
#include "jnc_ct_Field.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_ParseContext.h"

namespace jnc {
namespace ct {

//..............................................................................

DataPtrType*
Field::getDataPtrType(
	TypeKind typeKind,
	uint_t flags
) {
	bool isBitField = m_bitCount && !isBitArray(); // bit arrays are accessed via pointers to the first unit
	ASSERT(isBitField == ((flags & PtrTypeFlag_BitField) != 0));

	return isBitField ?
		m_module->m_typeMgr.getDataPtrType(
			m_type,
			m_bitOffset,
			m_bitCount,
			typeKind,
			flags
		) :
		m_module->m_typeMgr.getDataPtrType(
			m_type,
			typeKind,
			flags
		);
}

bool
Field::prepareBitField() {
	if (!(m_type->getTypeKindFlags() & TypeKindFlag_Integer))
		return err::fail("bit field can only be applied to integer type");

	if (m_bitCount > m_type->getSize() * 8)
		return err::fail("type of bit field too small for number of bits");

	if (m_bitArrayElementCountInitializer.isEmpty()) {
		m_ptrTypeFlags |= PtrTypeFlag_BitField;
		return true;
	}

	ParseContext parseContext(ParseContextKind_Expression, m_module, m_parentUnit, m_parentNamespace);
	int64_t value = 0;

	Value prevThisValue = m_module->m_functionMgr.overrideThisValue(Value());
	bool result = m_module->m_operatorMgr.parseConstIntegerExpression(&m_bitArrayElementCountInitializer, &value);
	m_module->m_functionMgr.overrideThisValue(prevThisValue);

	if (!result)
		return false;

	if (value <= 0 || (uint64_t)value > (size_t)-1 / 64)
		return err::fail("invalid bit field array size '%lld'", value);

	m_bitArrayElementCount = (size_t)value;
	return true;
}

void
Field::layoutBitArray() {
	ASSERT(isBitArray());

	uint_t bitOffset;
	m_bitArrayUnitCount = getBitArrayElementPos(m_bitArrayElementCount - 1, &bitOffset) + 1;
}

uint_t
Field::getLastBitOffset() {
	if (!isBitArray())
		return m_bitOffset;

	uint_t bitOffset;
	getBitArrayElementPos(m_bitArrayElementCount - 1, &bitOffset);
	return bitOffset;
}

size_t
Field::getBitArrayElementPos(
	size_t i,
	uint_t* resultBitOffset
) {
	ASSERT(i < m_bitArrayElementCount);

	size_t unitBitCount = m_type->getSize() * 8;
	bool isBigEndian = (m_ptrTypeFlags & PtrTypeFlag_BigEndian) != 0; // laid out from the most significant bit down
	size_t bitOffset = isBigEndian ? unitBitCount - m_bitOffset - m_bitCount : m_bitOffset;
	size_t firstUnitElementCount = (unitBitCount - bitOffset) / m_bitCount;
	size_t unitIdx = 0;

	if (i < firstUnitElementCount)
		bitOffset += i * m_bitCount;
	else {
		size_t unitElementCount = unitBitCount / m_bitCount;
		i -= firstUnitElementCount;
		unitIdx = 1 + i / unitElementCount;
		bitOffset = i % unitElementCount * m_bitCount;
	}

	*resultBitOffset = (uint_t)(isBigEndian ? unitBitCount - bitOffset - m_bitCount : bitOffset);
	return unitIdx;
}

sl::StringRef
Field::getValueString(
	const void* p,
	const char* formatSpec
) {
	if (m_type->getTypeKind() == TypeKind_Class)
		p = (const Box*)p + 1; // we want IfaceHdr*

	if (!isBitArray()) {
		if (!(m_ptrTypeFlags & (PtrTypeFlag_BigEndian | PtrTypeFlag_BitField)))
			return m_type->getValueString(p, formatSpec);

		uint64_t x = DataPtrType::loadBigEndianOrBitFieldValue(p, m_type, m_bitOffset, m_bitCount, m_ptrTypeFlags);
		return m_type->getValueString(&x, formatSpec);
	}

	sl::String string;
	sl::StringRef separator = AXL_STR("{ ");
	for (size_t i = 0; i < m_bitArrayElementCount; i++) {
		string += separator;

		uint_t bitOffset;
		size_t unitIdx = getBitArrayElementPos(i, &bitOffset);
		uint64_t x = DataPtrType::loadBigEndianOrBitFieldValue(
			(const char*)p + unitIdx * m_type->getSize(),
			m_type,
			bitOffset,
			m_bitCount,
			m_ptrTypeFlags | PtrTypeFlag_BitField
		);

		string += m_type->getValueString(&x, formatSpec);
		separator = AXL_STR(", ");
	}

	string += AXL_STR(" }");
	return string;
}

sl::StringRef
Field::createItemString(size_t index) {
	if (m_storageKind != StorageKind_DynamicField ||
		index != ModuleItemStringKind_Synopsis
	)
		return createItemStringImpl(index, this, m_type, m_ptrTypeFlags);

	return "dyfield " + createItemStringImpl(index, this, m_type, m_ptrTypeFlags);
}

bool
Field::generateDocumentation(
	const sl::StringRef& outputDir,
	sl::String* itemXml,
	sl::String* indexXml
) {
	bool result = m_type->ensureNoImports();
	if (!result)
		return false;

	dox::Block* doxyBlock = m_module->m_doxyHost.getItemBlock(this);

	bool isMulticast = isClassType(m_type, ClassTypeKind_Multicast);
	const char* kind = isMulticast ? "event" : "variable";

	itemXml->format("<memberdef kind='%s' id='%s'", kind, doxyBlock->getRefId ().sz());

	if (m_accessKind != AccessKind_Public)
		itemXml->appendFormat(" prot='%s'", getAccessKindString(m_accessKind));

	if (m_storageKind == StorageKind_Static)
		itemXml->append(" static='yes'");
	else if (m_storageKind == StorageKind_Tls)
		itemXml->append(" tls='yes'");

	ConstKind constKind = getConstKindFromFlags(m_ptrTypeFlags);
	switch (constKind) {
	case ConstKind_Const:
		itemXml->append(" const='yes'");
		break;
	case ConstKind_ReadOnly:
		itemXml->append(" readonly='yes'");
		break;
	}

	itemXml->appendFormat(">\n<name>%s</name>\n", m_name.sz());
	itemXml->append(m_type->getDoxyTypeString());

	sl::StringRef ptrTypeFlagString = getPtrTypeFlagString(m_ptrTypeFlags & ~PtrTypeFlag_AutoEvent);
	if (!ptrTypeFlagString.isEmpty())
		itemXml->appendFormat("<modifiers>%s</modifiers>\n", ptrTypeFlagString.sz());

	if (!m_initializer.isEmpty())
		itemXml->appendFormat("<initializer>= %s</initializer>\n", getInitializerString_xml().sz());

	itemXml->append(doxyBlock->getDescriptionString());
	itemXml->append(getDoxyLocationString());
	itemXml->append("</memberdef>\n");

	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
