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
#include "jnc_ct_StructType.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

sl::StringRef
StructType::createItemString(size_t index) {
	switch (m_structTypeKind) {
	case StructTypeKind_Adapter:
		ASSERT(m_baseTypeArray.getCount() == 1);
		return m_baseTypeArray[0]->m_type->getItemString(index);

	case StructTypeKind_DualConst: // jnc.AutoConst<M, C> / jnc.ReadOnly<M, C>
		if (index == TypeStringKind_Suffix || index == TypeStringKind_DoxyLinkedTextSuffix)
			return sl::StringRef();

		return sl::formatString(
			"jnc.%s<%s, %s>",
			m_dualConstKey->m_constKind == ConstKind_AutoConst ? "AutoConst" : "ReadOnly",
			m_dualConstKey->m_mtype->getItemString(index).sz(),
			m_dualConstKey->m_ctype->getItemString(index).sz()
		);

	case StructTypeKind_AbstractData:
		switch (index) {
		case TypeStringKind_Prefix:
		case TypeStringKind_DoxyLinkedTextPrefix:
			return "anydata";
		}
	}

	return DerivableType::createItemString(index);
}

void
StructType::prepareLlvmType() {
	m_llvmType = m_structTypeKind == StructTypeKind_Adapter || m_structTypeKind == StructTypeKind_DualConst ?
		m_dualConstKey->m_mtype->getLlvmType() : // storage of M
		llvm::StructType::create(*m_module->getLlvmContext(), getSignature() >> toLlvm);
}

Field*
StructType::createFieldImpl(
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
StructType::append(StructType* type) {
	bool result;

	sl::Iterator<BaseTypeSlot> slot = type->m_baseTypeList.getHead();
	for (; slot; slot++) {
		result = addBaseType(slot->m_type) != NULL;
		if (!result)
			return false;
	}

	const sl::Array<Field*>& fieldArray = type->getFieldArray();
	size_t count = fieldArray.getCount();
	for (size_t i = 0; i < count; i++) {
		Field* field = fieldArray[i];
		result = createField(field->m_name, field->m_type, field->m_bitCount, field->m_ptrTypeFlags) != NULL;
		if (!result)
			return false;
	}

	return true;
}

bool
StructType::ensureLayoutTo(Field* field) {
	if (field->m_flags & FieldFlag_LayoutReady)
		return true;

	if (getLayoutState() == LayoutState_Error) {
		setRecurrentLayoutError(this);
		return false;
	}

	bool result = calcLayoutTo(field);
	if (!result) {
		m_flags &= ~TypeFlag_LayoutStateMask;
		m_flags |= LayoutState_Error;
	}

	return result;
}

bool
StructType::calcLayoutTo(Field* targetField) {
	ASSERT(getLayoutState() != LayoutState_Ready);
	ASSERT(!targetField || !(targetField->m_flags & FieldFlag_LayoutReady));

	bool result;

	if (!m_laidOutFieldCount) {
		result =
			ensureNamespaceReady() &&
			ensureAttributeValuesReady();

		if (!result)
			return false;

		sl::Iterator<BaseTypeSlot> slotIt = m_baseTypeList.getHead();
		for (; slotIt; slotIt++) {
			result = layoutBaseType(*slotIt);
			if (!result)
				return false;
		}
	}

	size_t count = m_fieldArray.getCount();
	for (size_t i = m_laidOutFieldCount; i < count; i++) {
		Field* field = m_fieldArray[i];
		result = layoutField(field);
		if (!result) {
			m_laidOutFieldCount = i; // excluding the failed one
			return false;
		}
	}

	m_laidOutFieldCount = count;

	if (targetField) {
		ASSERT(targetField->m_flags & FieldFlag_LayoutReady); // otherwise, targetField was not part of m_fieldArray
		return true;
	}

	if (m_structTypeKind == StructTypeKind_Adapter || m_structTypeKind == StructTypeKind_DualConst) {
		ASSERT( // pairs are laid out before duals & adapters are created
			m_dualConstKey->m_mtype->getLayoutState() == LayoutState_Ready &&
			m_dualConstKey->m_ctype->getLayoutState() == LayoutState_Ready
		);

		DerivableType* storageType = m_dualConstKey->m_mtype;
		if (m_structTypeKind == StructTypeKind_DualConst)
			m_constructor = storageType->getConstructor(); // fields of dual types are constructed via M (folded)

		m_flags |= storageType->getFlags() & (TypeFlag_Pod | TypeFlag_GcRoot | TypeFlag_NoStack);
		m_size = storageType->getSize();
		m_alignment = storageType->getAlignment();
		m_fieldSize = m_size;
		m_fieldAlignment = m_alignment;
		return true;
	}

	m_size = sl::align(m_fieldSize, m_alignment);

	if (m_structTypeKind == StructTypeKind_Normal) {
		// scan members for gcroots and constructors (but not for auxilary structs such as class iface)

		size_t count = m_fieldArray.getCount();
		for (size_t i = 0; i < count; i++) {
			Field* field = m_fieldArray[i];
			Type* type = field->getType();
			uint_t fieldTypeFlags = type->getFlags();

			if (!(fieldTypeFlags & TypeFlag_Pod))
				m_flags &= ~TypeFlag_Pod;

			if (fieldTypeFlags & TypeFlag_GcRoot) {
				m_gcRootFieldArray.append(field);
				m_flags |= TypeFlag_GcRoot;
			}

			if (field->m_parentNamespace == this) // skip property fields
				if (isConstructibleType(field->m_type)) {
					m_fieldInitializeArray.append(field);
					m_constructorThinThisFlag &= ((DerivableType*)field->m_type)->getConstructorThinThisFlag();
				} else if (!field->m_initializer.isEmpty())
					m_fieldInitializeArray.append(field);
		}

		scanStaticVariables();
		scanPropertyCtorDtors();

		if (!m_propertyDestructArray.isEmpty())
			return err::fail("invalid property destructor in 'struct'");

		result = createDefaultMethods();
		if (!result)
			return false;
	} else if (
		m_structTypeKind == StructTypeKind_IfaceStruct &&
		(static_cast<ClassType*>(m_parentNamespace)->getFlags() & ClassTypeFlag_Opaque) &&
		!(m_module->getCompileFlags() & ModuleCompileFlag_IgnoreOpaqueClassTypeInfo)
	) {
		ClassType* classType = static_cast<ClassType*>(m_parentNamespace);

		const OpaqueClassTypeInfo* typeInfo = m_module->m_extensionLibMgr.findOpaqueClassTypeInfo(classType->getItemName());
		if (!typeInfo)
			return err::fail("opaque class type info is missing for '%s'", classType->getTypeString().sz());

		if (typeInfo->m_size < m_size)
			return err::fail(
				"invalid opaque class type size for '%s' (specified %d bytes; must be at least %d bytes)",
				getTypeString().sz(),
				typeInfo->m_size,
				m_size
			);

		m_size = typeInfo->m_size;

		if (typeInfo->m_markOpaqueGcRootsFunc)
			classType->m_flags |= TypeFlag_GcRoot;

		if (typeInfo->m_isNonCreatable)
			classType->m_flags |= ClassTypeFlag_OpaqueNonCreatable;

		classType->m_opaqueClassTypeInfo = typeInfo;
	}

	if (m_module->hasCodeGen()) {
		if (m_size > m_fieldSize)
			addLlvmPadding(m_size - m_fieldSize);

		llvm::StructType* llvmStructType = (llvm::StructType*)getLlvmType();
		llvmStructType->setBody(
			llvm::ArrayRef<llvm::Type*>(m_llvmFieldTypeArray, m_llvmFieldTypeArray.getCount()),
			true
		);
	}

	if (m_size > TypeSizeLimit_StackAllocSize)
		m_flags |= TypeFlag_NoStack;

	return true;
}

bool
StructType::layoutBaseType(BaseTypeSlot* slot) {
	bool result = slot->m_type->ensureLayout();
	if (!result)
		return false;

	if (!(slot->m_type->getTypeKindFlags() & TypeKindFlag_Derivable) ||
		slot->m_type->getTypeKind() == TypeKind_Class ||
		(slot->m_type->getFlags() & TypeFlag_Dual) // a base is never folded on its own
	)
		return err::fail("'%s' cannot be a base type of a struct", slot->m_type->getTypeString().sz());

	sl::StringHashTableIterator<BaseTypeSlot*> it = m_baseTypeMap.visit(slot->m_type->getSignature());
	if (it->m_value)
		return err::fail(
			"'%s' is already a base type",
			slot->m_type->getTypeString().sz()
		);

	it->m_value = slot;

	if (m_structTypeKind == StructTypeKind_Normal || m_structTypeKind == StructTypeKind_Adapter) {
		combineOperatorArrays(&m_unaryOperatorArray, slot->m_type->getUnaryOperatorArray());
		combineOperatorArrays(&m_binaryOperatorArray, slot->m_type->getBinaryOperatorArray());
		combineOperatorMaps(&m_castOperatorMap, slot->m_type->getCastOperatorMap());
		combineOperators(&m_callOperator, slot->m_type->getCallOperator());
		combineOperators(&m_indexerProperty, slot->m_type->getIndexerProperty());
	}

	if (slot->m_type->getFlags() & TypeFlag_GcRoot) {
		m_gcRootBaseTypeArray.append(slot);
		m_flags |= TypeFlag_GcRoot;
	}

	if (slot->m_type->getConstructor()) {
		m_baseTypeConstructArray.append(slot);
		m_constructorThinThisFlag &= slot->getType()->getConstructorThinThisFlag();
	}

	return layoutFieldImpl(
		slot->m_type,
		&slot->m_offset,
		&slot->m_llvmIndex
	);
}

bool
StructType::layoutField(Field* field) {
	ASSERT(!(field->m_flags & FieldFlag_LayoutReady));

	bool result =
		field->ensureAttributeValuesReady() &&
		field->m_type->ensureLayout();

	if (!result)
		return false;

	TypeKind typeKind = field->m_type->getTypeKind();
	if (typeKind == TypeKind_Function || typeKind == TypeKind_Property) { // via a typedef
		err::setError("field cannot be '%s'", field->m_type->getTypeString().sz());
		field->pushSrcPosError();
		return false;
	}

	if (m_structTypeKind != StructTypeKind_IfaceStruct && typeKind == TypeKind_Class) {
		err::setError("class '%s' cannot be a struct member", field->m_type->getTypeString().sz());
		field->pushSrcPosError();
		return false;
	}

	result = field->m_bitCount ?
		layoutBitField(field) :
		layoutFieldImpl(
			field->m_type,
			&field->m_offset,
			&field->m_llvmIndex
		);

	if (!result)
		return false;

	field->m_flags |= FieldFlag_LayoutReady;
	return true;
}

bool
StructType::layoutFieldImpl(
	Type* type,
	size_t* offset_o,
	uint_t* llvmIndex
) {
	size_t offset = getFieldOffset(type);
	*offset_o = offset;

	if (m_module->hasCodeGen()) {
		if (offset > m_fieldSize)
			addLlvmPadding(offset - m_fieldSize);

		*llvmIndex = (uint_t) m_llvmFieldTypeArray.getCount();
		m_llvmFieldTypeArray.append(type->getLlvmType());
	}

	m_fieldSize = offset + type->getSize();
	m_lastBitFieldType = NULL;
	return true;
}

bool
StructType::layoutBitField(Field* field) {
	bool result = field->prepareBitField();
	if (!result) {
		field->pushSrcPosError();
		return false;
	}

	size_t baseBitCount = field->m_type->getSize() * 8;
	bool isMerged = m_lastBitFieldType && m_lastBitFieldType->isEqual(field->m_type);

	size_t bitOffset;
	if (field->m_ptrTypeFlags & PtrTypeFlag_BigEndian) {
		if (!isMerged) {
			bitOffset = baseBitCount - field->m_bitCount;
		} else {
			isMerged = m_lastBitOffset >= field->m_bitCount;
			bitOffset = isMerged ? m_lastBitOffset - field->m_bitCount : baseBitCount - field->m_bitCount;
		}
	} else {
		if (!isMerged) {
			bitOffset = 0;
		} else {
			size_t lastBitOffset = m_lastBitOffset + m_lastBitCount;
			isMerged = lastBitOffset + field->m_bitCount <= baseBitCount;
			bitOffset = isMerged ? lastBitOffset : 0;
		}
	}

	field->m_bitOffset = bitOffset;

	size_t size = field->m_type->getSize();
	size_t newUnitCount = isMerged ? 0 : 1;
	if (field->isBitArray()) {
		field->layoutBitArray();
		newUnitCount += field->m_bitArrayUnitCount - 1;
	}

	if (isMerged) { // the last unit is always at the end
		field->m_offset = m_fieldSize - size;
		field->m_llvmIndex = (uint_t)m_llvmFieldTypeArray.getCount() - 1;
	} else {
		field->m_offset = getFieldOffset(field->m_type);
		if (m_module->hasCodeGen()) {
			if (field->m_offset > m_fieldSize)
				addLlvmPadding(field->m_offset - m_fieldSize);

			field->m_llvmIndex = (uint_t)m_llvmFieldTypeArray.getCount();
		}

		m_fieldSize = field->m_offset;
	}

	if (newUnitCount) {
		if (m_module->hasCodeGen()) { // keep the last unit separate -- the next bit field may be merged into it
			llvm::Type* llvmType = field->m_type->getLlvmType();

			if (!isMerged && newUnitCount > 1) { // so is the first one -- it's what m_llvmIndex refers to
				m_llvmFieldTypeArray.append(llvmType);
				if (newUnitCount > 2)
					m_llvmFieldTypeArray.append(llvm::ArrayType::get(llvmType, newUnitCount - 2));
			} else if (newUnitCount > 1)
				m_llvmFieldTypeArray.append(llvm::ArrayType::get(llvmType, newUnitCount - 1));

			m_llvmFieldTypeArray.append(llvmType);
		}

		m_fieldSize += size * newUnitCount;
	}

	m_lastBitFieldType = field->m_type;
	m_lastBitOffset = field->getLastBitOffset();
	m_lastBitCount = field->m_bitCount;
	return true;
}

size_t
StructType::getFieldOffset(Type* type) {
	size_t alignment = type->getAlignment();
	if (alignment > m_fieldAlignment)
		alignment = m_fieldAlignment;

	if (alignment > m_alignment)
		m_alignment = alignment;

	return sl::align(m_fieldSize, alignment);
}

void
StructType::addLlvmPadding(size_t size) {
	ASSERT(m_module->hasCodeGen());
	llvm::ArrayType* arrayType = llvm::ArrayType::get(m_module->m_typeMgr.getPrimitiveType(TypeKind_Char)->getLlvmType(), size);
	m_llvmFieldTypeArray.append(arrayType);
}

Type*
StructType::calcFoldedDualType(
	AccessKind accessKind,
	ConstKind constKind
) {
	ASSERT(m_structTypeKind == StructTypeKind_DualConst && (m_flags & TypeFlag_Dual));

	// autoconst: const if the object is; readonly: autoconst + const for outsiders

	bool isConst =
		(m_dualConstKey->m_constKind == ConstKind_ReadOnly && accessKind == AccessKind_Public) ||
		constKind != ConstKind_None;

	return isConst ?
		m_module->m_typeMgr.getConstAdapterType(m_dualConstKey->m_mtype, m_dualConstKey->m_ctype) :
		m_dualConstKey->m_mtype;
}

void
StructType::prepareLlvmDiType() {
	m_llvmDiType = m_module->m_llvmDiBuilder.createEmptyStructType(this);
	m_llvmDiType = m_module->m_llvmDiBuilder.setStructTypeBody(this); // update
}

void
StructType::markGcRoots(
	const void* p0,
	rt::GcHeap* gcHeap
) {
	if (m_structTypeKind == StructTypeKind_Adapter || m_structTypeKind == StructTypeKind_DualConst) {
		m_dualConstKey->m_mtype->markGcRoots(p0, gcHeap); // storage of M
		return;
	}

	char* p = (char*)p0;

	size_t count = m_gcRootBaseTypeArray.getCount();
	for (size_t i = 0; i < count; i++) {
		BaseTypeSlot* slot = m_gcRootBaseTypeArray[i];
		slot->getType()->markGcRoots(p + slot->getOffset(), gcHeap);
	}

	count = m_gcRootFieldArray.getCount();
	for (size_t i = 0; i < count; i++) {
		Field* field = m_gcRootFieldArray[i];
		field->getType()->markGcRoots(p + field->getOffset(), gcHeap);
	}
}

//..............................................................................

} // namespace ct
} // namespace jnc
