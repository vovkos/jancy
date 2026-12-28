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
#include "jnc_ct_DataPtrType.h"
#include "jnc_ct_Module.h"
#include "jnc_rt_Runtime.h"

namespace jnc {
namespace ct {

//..............................................................................

sl::String
DataPtrType::createSignature(
	Type* targetType,
	uint_t bitOffset,
	uint_t bitCount,
	TypeKind typeKind,
	uint_t flags
) {
	static const char* stringTable[] = {
		"Pn",
		"Pl",
		"Pt",
		"Rn",
		"Rl",
		"Rt"
	};

	size_t j = (flags >> PtrTypeFlag__PtrKindBit) & 3;
	size_t i = (typeKind - TypeKind_DataPtr) * 2 + j;
	ASSERT(i < countof(stringTable));

	sl::String signature(stringTable[i], 2);
	if (bitCount)
		signature.appendFormat(":%d:%d", bitOffset, bitOffset + bitCount);

	appendPtrTypeFlagSignature(&signature, flags);
	signature.appendCu('&');
	signature += targetType->getSignature();
	return signature;
}

bool
DataPtrType::resolveImports() {
	bool result = m_targetType->ensureNoImports();
	if (!result)
		return false;

	m_flags |= m_targetType->getFlags() & TypeFlag_Dual;
	return true;
}

bool
DataPtrType::calcLayout() {
	return ensureNoImports(); // only resolve imports (calc layout of the target could cause loops)
}

sl::StringRef
DataPtrType::createItemString(size_t index) {
	switch (index) {
	case TypeStringKind_Prefix:
	case TypeStringKind_DoxyLinkedTextPrefix: {
		sl::String string = m_targetType->getItemString(index);
		sl::StringRef ptrTypeFlagString = getPtrTypeFlagString(m_flags);
		if (!ptrTypeFlagString.isEmpty()) {
			string.appendCu(' ');
			string += ptrTypeFlagString;
		}

		DataPtrKind ptrKind = getPtrKind();
		if (ptrKind != DataPtrKind_Normal) {
			string.appendCu(' ');
			string += getDataPtrKindString(ptrKind);
		}

		if (m_targetType->getTypeKind() == TypeKind_Array)
			string += " array";

		string += m_typeKind == TypeKind_DataRef ? "&" : "*";
		return string;
		}

	case TypeStringKind_Suffix:
	case TypeStringKind_DoxyLinkedTextSuffix:
		return m_targetType->getItemString(index);

	default:
		return Type::createItemString(index);
	}
}

void
DataPtrType::prepareLlvmType() {
	m_llvmType =
		getPtrKind() == DataPtrKind_Normal ? m_module->m_typeMgr.getStdType(StdType_DataPtrStruct)->getLlvmType() :
		m_targetType->getTypeKind() != TypeKind_Void ? llvm::PointerType::get(m_targetType->getLlvmType(), 0) :
		m_module->m_typeMgr.getStdType(StdType_ByteThinPtr)->getLlvmType();
}

void
DataPtrType::prepareLlvmDiType() {
	m_llvmDiType =
		getPtrKind() == DataPtrKind_Normal ? m_module->m_typeMgr.getStdType(StdType_DataPtrStruct)->getLlvmDiType() :
		m_targetType->getTypeKind() != TypeKind_Void && m_targetType->getLayoutState() == LayoutState_Ready ?
				m_module->m_llvmDiBuilder.createPointerType(m_targetType) :
				m_module->m_typeMgr.getStdType(StdType_ByteThinPtr)->getLlvmDiType();
}

void
DataPtrType::markGcRoots(
	const void* p,
	rt::GcHeap* gcHeap
) {
	ASSERT(getPtrKind() == DataPtrKind_Normal);

	DataPtr* ptr = (DataPtr*)p;
	if (!ptr->m_validator)
		return;

	gcHeap->weakMark(ptr->m_validator->m_validatorBox);
	gcHeap->markData(ptr->m_validator->m_targetBox);
}

Type*
DataPtrType::calcFoldedDualType(
	AccessKind accessKind,
	ConstKind constKind
) {
	ASSERT(m_flags & TypeFlag_Dual);

	uint_t flags = m_flags & PtrTypeFlag_All;
	switch (getConstKind()) {
	case ConstKind_AutoConst:
		flags &= ~PtrTypeFlag_ConstKindMask;
		flags |= constKind;
		break;
	case ConstKind_ReadOnly: // readonly = autoconst + const for outsiders
		flags &= ~PtrTypeFlag_ConstKindMask;
		flags |= accessKind == AccessKind_Public ? ConstKind_Const : constKind;
		break;
	}

	// outsiders can't write into a location whose content folds by access: they would store a value
	// that insiders later see through a looser type (e.g., &constGlobal into 'int readonly* m_p')

	if (accessKind == AccessKind_Public && (m_targetType->getFlags() & TypeFlag_DualByAccess))
		flags = flags & ~PtrTypeFlag_ConstKindMask | ConstKind_Const;

	Type* targetType = m_module->m_typeMgr.getFoldedTypeIfDual(m_targetType, accessKind, constKind);
	return targetType->getDataPtrType(m_typeKind, flags);
}

Type*
DataPtrType::calcDualConstType(
	Type* ctype0,
	ConstKind constKind
) {
	ASSERT(getLayoutState() == LayoutState_Ready && ctype0->getLayoutState() == LayoutState_Ready);

	DataPtrType* ctype = (DataPtrType*)ctype0;
	uint_t ptrFlags;

	if (ctype->getTypeKind() != TypeKind_DataPtr ||
		getPtrKind() != ctype->getPtrKind() ||
		(ptrFlags = calcDualConstPtrTypeFlags(m_flags, ctype->getFlags(), constKind)) == -1
	) {
		setDualConstPairError(this, ctype);
		return NULL;
	}

	Type* targetType = m_targetType->getDualConstType(ctype->m_targetType, constKind);
	if (!targetType)
		return NULL;

	return targetType->getDataPtrType(m_typeKind, ptrFlags);
}

uint64_t
DataPtrType::loadBigEndianOrBitFieldValue(
	const void* p,
	Type* targetType,
	uint_t bitOffset,
	uint_t bitCount,
	uint_t flags
) {
	ASSERT(flags & (PtrTypeFlag_BigEndian | PtrTypeFlag_BitField));

	uint64_t x = 0;
	if (flags & PtrTypeFlag_BigEndian)
		sl::swapByteOrder(&x, p, targetType->getSize());
	else
		memcpy(&x, p, targetType->getSize());

	if (flags & PtrTypeFlag_BitField) {
		x >>= bitOffset;
		x &= -1ULL >> (64 - bitCount);
		if (!(targetType->getTypeKindFlags() & TypeKindFlag_Unsigned)) // extend with sign bit
			x |= ~((x & ((uint64_t)1 << (bitCount - 1))) - 1);
	}

	return x;
}

bool
DataPtrType::deduceTemplateArgs(
	sl::Array<Type*>* templateArgTypeArray,
	Type* referenceType
) {
	TypeKind typeKind = referenceType->getTypeKind();
	switch (typeKind) {
	case TypeKind_DataRef:
		if (((DataPtrType*)referenceType)->getTargetType()->getTypeKind() != TypeKind_Array)
			break;

		referenceType = m_module->m_operatorMgr.prepareArrayRefType((DataPtrType*)referenceType);
		// and fall through

	case TypeKind_DataPtr:
		return m_targetType->deduceTemplateArgs(
			templateArgTypeArray,
			((DataPtrType*)referenceType)->getTargetType()
		);
	}

	setTemplateArgDeductionError(referenceType);
	return false;
}

//..............................................................................

} // namespace ct
} // namespace jnc
