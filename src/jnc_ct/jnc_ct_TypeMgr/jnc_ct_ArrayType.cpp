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
#include "jnc_ct_ArrayType.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_ParseContext.h"
#include "jnc_rt_GcHeap.h"

namespace jnc {
namespace ct {

//..............................................................................

void
ArrayType::prepareRootType() {
	ASSERT(!m_rootType);

	Type* elementType = m_elementType;
	while (elementType->getTypeKind() == TypeKind_Array)
		elementType = ((ArrayType*)elementType)->m_elementType;

	m_rootType = elementType;
}

sl::StringRef
ArrayType::createItemString(size_t index) {
	switch (index) {
	case TypeStringKind_Prefix:
	case TypeStringKind_DoxyLinkedTextPrefix:
		return getRootType()->getItemString(index);

	case TypeStringKind_Suffix:
	case TypeStringKind_DoxyLinkedTextSuffix:
		return createDimensionString();

	default:
		return Type::createItemString(index);
	}
}

sl::String
ArrayType::createDimensionString() {
	sl::String string;

	if (m_elementCount == -1)
		string = "[]";
	else
		string.format("[%d]", m_elementCount);

	Type* elementType = m_elementType;
	while (elementType->getTypeKind() == TypeKind_Array) {
		ArrayType* arrayType = (ArrayType*)elementType;
		string.appendFormat("[%d]", arrayType->m_elementCount);
		elementType = arrayType->m_elementType;
	}

	return string;
}

bool
ArrayType::resolveImports() {
	bool result = m_elementType->ensureNoImports();
	if (!result)
		return false;

	m_flags |= m_elementType->getFlags() & TypeFlag_Dual;
	return true;
}

bool
ArrayType::calcLayout() {
	ASSERT(m_elementCount != -1);

	bool result = ensureNoImports() && m_elementType->ensureLayout();
	if (!result)
		return false;

	if (m_elementType->getTypeKind() == TypeKind_Class)
		return err::fail("'%s' cannot be an element of an array", m_elementType->getTypeString().sz());

	// ensure update

	m_stringCache.reset();
	m_rootType = NULL;

	uint_t rootTypeFlags = getRootType()->getFlags();
	if (rootTypeFlags & TypeFlag_Pod)
		m_flags |= TypeFlag_Pod;
	else if (rootTypeFlags & TypeFlag_GcRoot)
		m_flags |= TypeFlag_GcRoot;

	m_alignment = m_elementType->getAlignment();

	m_size = m_elementType->getSize() * m_elementCount;
	if (m_size > TypeSizeLimit_StackAllocSize)
		m_flags |= TypeFlag_NoStack;

	return true;
}

Type*
ArrayType::calcFoldedDualType(
	AccessKind accessKind,
	ConstKind constKind
) {
	ASSERT(m_flags & TypeFlag_Dual);

	Type* elementType = m_module->m_typeMgr.foldDualType(m_elementType, accessKind, constKind);
	return elementType->getArrayType(m_elementCount);
}

sl::StringRef
ArrayType::getValueString(
	const void* p0,
	const char* formatSpec
) {
	const char* p = (char*)p0;

	if (m_elementType->getTypeKind() == TypeKind_Char) {
		const char* null = (const char*)memchr(p, 0, m_elementCount);
		sl::String string(p, null ? null - p : m_elementCount);
		if (!formatSpec)
			return std::move(string);

		return sl::formatString(formatSpec, string.sz());
	}

	if (!m_elementCount)
		return AXL_STR("{}");

	sl::String string;
	sl::StringRef separator = AXL_STR("{ ");
	for (size_t i = 0; i < m_elementCount; i++) {
		string += separator;
		string += m_elementType->getValueString(p, formatSpec);
		p += m_elementType->getSize();
		separator = AXL_STR(", ");
	}

	string += AXL_STR(" }");
	return string;
}

void
ArrayType::markGcRoots(
	const void* p,
	rt::GcHeap* gcHeap
) {
	ASSERT(m_flags & TypeFlag_GcRoot);
	gcHeap->addRootArray(p, m_elementType, m_elementCount);
}

Type*
ArrayType::calcDualConstType(
	Type* ctype0,
	ConstKind constKind
) {
	ASSERT(getLayoutState() == LayoutState_Ready && ctype0->getLayoutState() == LayoutState_Ready);

	ArrayType* ctype = (ArrayType*)ctype0;
	if (ctype->getTypeKind() != TypeKind_Array || m_elementCount != ctype->m_elementCount) {
		setDualConstPairError(this, ctype);
		return NULL;
	}

	Type* elementType = m_elementType->getDualConstType(ctype->m_elementType, constKind);
	return elementType ? m_module->m_typeMgr.getArrayType(elementType, m_elementCount) : NULL;
}

void
ArrayType::prepareLlvmDiType() {
	m_llvmDiType = m_module->m_llvmDiBuilder.createArrayType(this);
}

//..............................................................................

bool
UserArrayType::calcLayout() {
	if (m_initializer.isEmpty()) // for dyfield arrays, we parse initializer in Parser::declareData
		return ArrayType::calcLayout();

	ParseContext parseContext(ParseContextKind_Expression, m_module, *this);
	lex::LineCol pos = m_initializer.getHead()->m_pos;
	int64_t value = 0;

	Value prevThisValue = m_module->m_functionMgr.overrideThisValue(Value());
	bool result = m_module->m_operatorMgr.parseConstIntegerExpression(&m_initializer, &value);
	m_module->m_functionMgr.overrideThisValue(prevThisValue);

	if (!result)
		return false;

	if (value <= 0) {
		err::setError("invalid array size '%lld'\n", value);
		lex::pushSrcPosError(m_parentUnit->getFilePath(), pos);
		return false;
	}

#if (JNC_PTR_SIZE == 4)
	if (value >= (uint32_t) -1) {
		err::setError("array size '%lld' is too big\n", value);
		lex::pushSrcPosError(m_parentUnit->getFilePath(), pos);
		return false;
	}
#endif

	m_elementCount = (size_t)value;
	return ArrayType::calcLayout();
}

Type*
UserArrayType::calcFoldedDualType(
	AccessKind accessKind,
	ConstKind constKind
) {
	if (m_elementCount != -1)
		return ArrayType::calcFoldedDualType(accessKind, constKind);

	// the element count is not known yet -- the folded type will calculate it on its own layout

	Type* elementType = m_module->m_typeMgr.foldDualType(m_elementType, accessKind, constKind);
	UserArrayType* type = m_module->m_typeMgr.createArrayType<UserArrayType>(elementType, ModuleItemFlag_User);
	type->setupContext(m_parentUnit, m_parentNamespace);
	cloneTokenList(&type->m_initializer, m_initializer);
	return type;
}

//..............................................................................

} // namespace ct
} // namespace jnc
