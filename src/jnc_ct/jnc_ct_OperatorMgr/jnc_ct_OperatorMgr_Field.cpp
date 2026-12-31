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
#include "jnc_ct_OperatorMgr.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_UnionType.h"
#include "jnc_ct_LeanDataPtrValidator.h"

namespace jnc {
namespace ct {

//..............................................................................

uint_t
calcFieldPtrFlags(
	uint_t parentFlags,
	Field* field
) {
	static const ConstKind constKindTable[ConstKind__Count][ConstKind__Count] = {
		{	// ConstKind_None
			ConstKind_None,        // ConstKind_None
			ConstKind_Const,       // ConstKind_Const
			ConstKind_AutoConstX,  // ConstKind_MaybeConst
			ConstKind_AutoConstX,  // ConstKind_AutoConstX
			ConstKind_AutoConstX,  // ConstKind_AutoConst
			ConstKind_ReadOnly,    // ConstKind_ReadOnly
		},
		{	// ConstKind_Const
			ConstKind_Const,       // ConstKind_None
			ConstKind_Const,       // ConstKind_Const
			ConstKind_Const,       // ConstKind_MaybeConst
			ConstKind_Const,       // ConstKind_AutoConstX
			ConstKind_Const,       // ConstKind_AutoConst
			ConstKind_Const,       // ConstKind_ReadOnly
		},
		{	// ConstKind_MaybeConst
			ConstKind_AutoConstX,  // ConstKind_None
			ConstKind_Const,       // ConstKind_Const
			ConstKind_AutoConstX,  // ConstKind_MaybeConst
			ConstKind_AutoConstX,  // ConstKind_AutoConstX
			ConstKind_AutoConstX,  // ConstKind_AutoConst
			ConstKind_ReadOnly,    // ConstKind_ReadOnly
		},
		{	// ConstKind_AutoConstX
			ConstKind_AutoConstX,  // ConstKind_None
			ConstKind_Const,       // ConstKind_Const
			ConstKind_AutoConstX,  // ConstKind_MaybeConst
			ConstKind_AutoConstX,  // ConstKind_AutoConstX
			ConstKind_AutoConstX,  // ConstKind_AutoConst
			ConstKind_ReadOnly,    // ConstKind_ReadOnly
		},
	};

	uint_t fieldFlags = field->getPtrTypeFlags();

	size_t i = field->getStorageKind() == StorageKind_Mutable ? 0 : getConstKindFromFlags(parentFlags) >> PtrTypeFlag__ConstKindBit;
	size_t j = getConstKindFromFlags(fieldFlags) >> PtrTypeFlag__ConstKindBit;
	ASSERT(i <= (ConstKind_AutoConstX >> PtrTypeFlag__ConstKindBit) && j < ConstKind__Count); // parent is never dual
	return (parentFlags | fieldFlags) & PtrTypeFlag_All & ~PtrTypeFlag_ConstKindMask | constKindTable[i][j];
}

//..............................................................................

bool
OperatorMgr::getField(
	const Value& opValue,
	Type* type,
	Field* field,
	MemberCoord* coord,
	Namespace* viaNamespace,
	Value* resultValue
) {
	bool result = type->ensureLayout();
	if (!result)
		return false;

	TypeKind typeKind = type->getTypeKind();
	switch (typeKind) {
	case TypeKind_Struct:
		return getStructField(opValue, (StructType*)type, field, coord, viaNamespace, resultValue);

	case TypeKind_Union:
		return coord ?
			getStructField(opValue, (UnionType*)type, field, coord, viaNamespace, resultValue) :
			getUnionField(opValue, field, viaNamespace, resultValue);

	case TypeKind_Class:
		return getClassField(opValue, (ClassType*)type, field, coord, viaNamespace, resultValue);

	default:
		return err::fail("cannot get a field '%s' of '%s'", field->getName().sz(), type->getTypeString().sz());
	}
}

bool
OperatorMgr::getField(
	const Value& opValue,
	Field* field,
	MemberCoord* coord,
	Namespace* viaNamespace,
	Value* resultValue
) {
	Type* type = opValue.getType();
	if (type->getTypeKindFlags() & TypeKindFlag_DataPtr)
		type = ((DataPtrType*)type)->getTargetType();
	else if (type->getTypeKindFlags() & TypeKindFlag_ClassPtr)
		type = ((ClassPtrType*)type)->getTargetType();

	return getField(opValue, type, field, coord, viaNamespace, resultValue);
}

bool
OperatorMgr::getPromiseField(
	const Value& promiseValue,
	const sl::String& name,
	Value* resultValue
) {
	ASSERT(promiseValue.getType()->getTypeKindFlags() & TypeKindFlag_ClassPtr);
	ClassType* promiseType = ((ClassPtrType*)promiseValue.getType())->getTargetType();
	ClassType* basePromiseType = (ClassType*)promiseType->getBaseTypeArray()[0]->getType();
	ASSERT(basePromiseType->getStdType() == StdType_Promise);

	Field* stateField = (Field*)basePromiseType->findDirectChildItem(name).m_item;
	ASSERT(stateField && stateField->getItemKind() == ModuleItemKind_Field);

	MemberCoord coord;
	coord.m_llvmIndexArray.append(0); // account for base type jnc.Promise
	return getField(promiseValue, promiseType, stateField, &coord, m_module->m_namespaceMgr.getCurrentNamespace(), resultValue);
}

bool
OperatorMgr::getFieldPtrImpl(
	const Value& opValueRaw,
	Type* containerType,
	MemberCoord* coord,
	Type* resultType,
	Value* resultValue
) {
	AXL_TODO("double check multiple levels of nested unnamed structs/unions")

	if (coord->m_unionCoordArray.isEmpty()) {
		m_module->m_llvmIrBuilder.createGep(
			opValueRaw,
			containerType,
			coord->m_llvmIndexArray,
			coord->m_llvmIndexArray.getCount(),
			resultType,
			resultValue
		);

		return true;
	}

	// if LLVM were to support unions natively, the following would be not needed

	Value opValue = opValueRaw;

	int32_t* llvmIndex = coord->m_llvmIndexArray.p();
	const int32_t* llvmIndexEnd = llvmIndex + coord->m_llvmIndexArray.getCount();
	intptr_t unionLevel = -1; // take into account initial 0 in LlvmIndexArray

	size_t unionCount = coord->m_unionCoordArray.getCount();
	const UnionCoord* unionCoord = coord->m_unionCoordArray;
	for (size_t i = 0; i < unionCount; i++, unionCoord++) {
		ASSERT(unionCoord->m_level >= unionLevel);
		size_t llvmIndexDelta = unionCoord->m_level - unionLevel;

		if (llvmIndexDelta) {
			m_module->m_llvmIrBuilder.createGep(
				opValue,
				containerType,
				llvmIndex,
				llvmIndexDelta,
				NULL,
				&opValue
			);
		}

		Field* field = unionCoord->m_type->getFieldByIndex(llvmIndex[llvmIndexDelta]);
		containerType = field->getType();
		Type* type = containerType->getDataPtrType(DataPtrKind_Thin);

		m_module->m_llvmIrBuilder.createBitCast(opValue, type, &opValue);

		llvmIndex += llvmIndexDelta + 1;
		unionLevel = unionCoord->m_level + 1;
	}

	if (llvmIndexEnd > llvmIndex) {
		ASSERT(llvmIndex > coord->m_llvmIndexArray);

		llvmIndex--;
		*llvmIndex = 0; // create initial 0

		m_module->m_llvmIrBuilder.createGep(
			opValue,
			containerType,
			llvmIndex,
			llvmIndexEnd - llvmIndex,
			resultType,
			resultValue
		);
	} else {
		resultValue->overrideType(std::move(opValue), resultType);
	}

	return true;
}

bool
OperatorMgr::getStructField(
	const Value& opValue,
	DerivableType* containerType,
	Field* field,
	MemberCoord* coord,
	Namespace* viaNamespace,
	Value* resultValue
) {
	MemberCoord dummyCoord;
	if (!coord)
		coord = &dummyCoord;

	coord->m_llvmIndexArray.append(field->getLlvmIndex());
	coord->m_offset += field->getOffset();

	ValueKind opValueKind = opValue.getValueKind();
	if (opValueKind == ValueKind_Const) {
		Type* type = opValue.getType();
		if (!(type->getTypeKindFlags() & TypeKindFlag_Ptr)) {
			char* p = (char*)opValue.getConstData() + coord->m_offset;
			resultValue->createConst(p, getFoldedTypeIfDual(field->getType(), opValue.getType(), field, viaNamespace));
		} else {
			ASSERT(type->getTypeKindFlags() & TypeKindFlag_DataPtr);
			DataPtrType* ptrType = (DataPtrType*)type;
			DataPtrKind ptrKind = ptrType->getPtrKind();
			DataPtrType* resultType = getFoldedTypeIfDual(
				field->getDataPtrType(TypeKind_DataRef, type->getFlags() & PtrTypeFlag_All),
				opValue.getType(),
				field,
				viaNamespace
			);

			if (ptrKind == DataPtrKind_Normal) {
				DataPtr ptr = *(DataPtr*)opValue.getConstData();
				ptr.m_p = (char*)ptr.m_p + field->getOffset();
				resultValue->createConst(&ptr, resultType);
			} else {
				ASSERT(ptrKind == DataPtrKind_Thin);
				char* p = *(char**)opValue.getConstData() + field->getOffset();
				resultValue->createConst(&p, resultType);
			}
		}

		return true;
	}

	bool isAdapter = containerType->isAdapter();
	if (isAdapter) // LLVM type of an adapter may be nested differently
		containerType = containerType->getBaseTypeArray()[0]->getType();

	if (!(opValue.getType()->getTypeKindFlags() & TypeKindFlag_DataPtr)) {
		if (!coord->m_unionCoordArray.isEmpty())
			return err::fail("union member operator on registers is not implemented yet");

		Type* fieldType = getFoldedTypeIfDual(field->getType(), opValue.getType(), field, viaNamespace);
		if (!m_module->hasCodeGen()) {
			resultValue->setType(fieldType);
			return true;
		}

		Value structValue = opValue;
		if (isAdapter) {
			bool result = castOperator(&structValue, containerType);
			if (!result)
				return false;
		}

		m_module->m_llvmIrBuilder.createExtractValue(
			structValue,
			coord->m_llvmIndexArray,
			coord->m_llvmIndexArray.getCount(),
			fieldType,
			resultValue
		);

		return true;
	}

	DataPtrType* opType = (DataPtrType*)opValue.getType();
	DataPtrKind ptrKind = opType->getPtrKind();
	uint_t ptrTypeFlags = calcFieldPtrFlags(opType->getFlags(), field);
	DataPtrType* resultType;

	if (!m_module->hasCodeGen()) {
		resultType = getFoldedTypeIfDual(
			field->getDataPtrType(TypeKind_DataRef, ptrTypeFlags),
			opValue.getType(),
			field,
			viaNamespace
		);

		resultValue->setType(resultType);
		return true;
	}

	coord->m_llvmIndexArray.insert(0, 0);

	Value ptrValue = opValue;
	if (ptrKind == DataPtrKind_Normal)
		m_module->m_llvmIrBuilder.createExtractValue(opValue, 0, NULL, &ptrValue);

	if (ptrKind == DataPtrKind_Normal || isAdapter)
		m_module->m_llvmIrBuilder.createBitCast(ptrValue, containerType->getDataPtrType(DataPtrKind_Thin), &ptrValue);

	if (ptrKind == DataPtrKind_Thin) {
		resultType = getFoldedTypeIfDual(
			field->getDataPtrType(TypeKind_DataRef, ptrTypeFlags),
			opValue.getType(),
			field,
			viaNamespace
		);

		getFieldPtrImpl(ptrValue, containerType, coord, resultType, resultValue);
		return true;
	}

	getFieldPtrImpl(ptrValue, containerType, coord, NULL, &ptrValue);

	if (opType->getTargetType()->getFlags() & TypeFlag_Pod) {
		resultType = getFoldedTypeIfDual(
			field->getDataPtrType(TypeKind_DataRef, ptrTypeFlags & ~PtrTypeFlag_PtrKindMask | DataPtrKind_Lean),
			opValue.getType(),
			field,
			viaNamespace
		);

		resultValue->setLeanDataPtr(ptrValue.getLlvmValue(), resultType, opValue);
	} else {
		bool result = checkDataPtrRange(opValue);
		if (!result)
			return false;

		ptrTypeFlags |= PtrTypeFlag_Safe;
		resultType = getFoldedTypeIfDual(
			field->getDataPtrType(TypeKind_DataRef, ptrTypeFlags & ~PtrTypeFlag_PtrKindMask | DataPtrKind_Lean),
			opValue.getType(),
			field,
			viaNamespace
		);

		resultValue->setLeanDataPtr(
			ptrValue.getLlvmValue(),
			resultType,
			opValue,
			ptrValue,
			field->getStorageSize()
		);
	}

	return true;
}

bool
OperatorMgr::getBitArrayProperty(
	const Value& opValue,
	Type* type,
	const Value& bitOffsetValue,
	uint_t bitCount,
	const Value& elementCountValue,
	Value* resultValue
) {
	if (opValue.getType()->getTypeKind() != TypeKind_DataRef)
		return err::fail("indexing register-based bit field arrays is not supported yet");

	Type* unitType = getBitFieldUnitType(type);
	uint_t ptrTypeFlags = opValue.getType()->getFlags() & PtrTypeFlag_All;

	Value ptrValue;
	ptrValue.overrideType(opValue, unitType->getDataPtrType(ptrTypeFlags));

	bool isConst = (ptrTypeFlags & PtrTypeFlag_ConstKindMask) != 0;
	bool isThin = ((DataPtrType*)opValue.getType())->getPtrKind() == DataPtrKind_Thin;

	Type* argTypeArray[] = {
		type,
		unitType->getDataPtrType(
			(ptrTypeFlags & (PtrTypeFlag_Volatile | PtrTypeFlag_BigEndian)) |
			(isConst ? ConstKind_Const : ConstKind_None) |
			(isThin ? DataPtrKind_Thin : DataPtrKind_Normal)
		)
	};

	Namespace* jncNspace = m_module->m_namespaceMgr.getStdNamespace(StdNamespace_Jnc);
	FindModuleItemResult findResult = jncNspace->findDirectChildItem(isConst ? "g_constBitArray" : "g_bitArray");
	if (!findResult.m_result)
		return false;

	ASSERT(findResult.m_item && findResult.m_item->getItemKind() == ModuleItemKind_Template);
	ModuleItem* item = ((Template*)findResult.m_item)->instantiate(sl::ArrayRef<Type*>(argTypeArray, countof(argTypeArray)));
	if (!item)
		return false;

	ASSERT(item->getItemKind() == ModuleItemKind_Property);
	Property* prop = (Property*)item;
	prop->m_flags |= PropertyFlag_BitArray;

	bool result = resultValue->trySetProperty(prop);
	if (!result)
		return false;

	Closure* closure = resultValue->createClosure();
	closure->append(ptrValue);
	closure->append(bitOffsetValue);
	closure->append(Value(bitCount, m_module->m_typeMgr.getPrimitiveType(TypeKind_SizeT)));
	closure->append(elementCountValue);
	return true;
}

bool
OperatorMgr::getBitArrayProperty(
	const Value& opValue,
	Field* field,
	Value* resultValue
) {
	ASSERT(field->isBitArray());

	Type* sizeType = m_module->m_typeMgr.getPrimitiveType(TypeKind_SizeT);
	return getBitArrayProperty(
		opValue,
		field->getType(),
		Value(field->getBitOffset(), sizeType),
		field->getBitCount(),
		Value(field->getBitArrayElementCount(), sizeType),
		resultValue
	);
}

bool
OperatorMgr::getUnionField(
	const Value& opValue,
	Field* field,
	Namespace* viaNamespace,
	Value* resultValue
) {
	ValueKind opValueKind = opValue.getValueKind();
	if (opValueKind == ValueKind_Const) {
		Type* fieldType = getFoldedTypeIfDual(field->getType(), opValue.getType(), field, viaNamespace);
		resultValue->createConst(opValue.getConstData(), fieldType);
		return true;
	}

	if (opValue.getType()->getTypeKind() != TypeKind_DataRef)
		return err::fail("union member operator on registers is not implemented yet");

	DataPtrType* opType = (DataPtrType*)opValue.getType();
	DataPtrKind ptrKind = opType->getPtrKind();
	uint_t ptrTypeFlags = calcFieldPtrFlags(opType->getFlags(), field);

	switch (ptrKind) {
		DataPtrType* ptrType;

	case DataPtrKind_Thin:
		ptrType = getFoldedTypeIfDual(
			field->getDataPtrType(TypeKind_DataRef, ptrTypeFlags),
			opValue.getType(),
			field,
			viaNamespace
		);

		m_module->m_llvmIrBuilder.createBitCast(opValue, ptrType, resultValue);
		break;

	case DataPtrKind_Lean:
		ptrType = getFoldedTypeIfDual(
			field->getDataPtrType(TypeKind_DataRef, ptrTypeFlags),
			opValue.getType(),
			field,
			viaNamespace
		);

		m_module->m_llvmIrBuilder.createBitCast(opValue, ptrType, resultValue);

		if (opValue.getValueKind() == ValueKind_Variable)
			resultValue->setLeanDataPtrValidator(opValue);
		else
			resultValue->setLeanDataPtrValidator(opValue.getLeanDataPtrValidator());
		break;

	default:
		ASSERT(ptrKind == DataPtrKind_Normal);
		Value ptrValue;
		ptrType = getFoldedTypeIfDual(
			field->getDataPtrType(TypeKind_DataRef, ptrTypeFlags & ~PtrTypeFlag_PtrKindMask | DataPtrKind_Lean),
			opValue.getType(),
			field,
			viaNamespace
		);

		m_module->m_llvmIrBuilder.createExtractValue(opValue, 0, NULL, &ptrValue);
		m_module->m_llvmIrBuilder.createBitCast(opValue, ptrType, &ptrValue);
		resultValue->setLeanDataPtr(ptrValue.getLlvmValue(), ptrType, opValue);
	}

	return true;
}

bool
OperatorMgr::getClassField(
	const Value& rawOpValue,
	ClassType* classType,
	Field* field,
	MemberCoord* coord,
	Namespace* viaNamespace,
	Value* resultValue
) {
	if (field->getFlags() & FieldFlag_SpillDynamicLayoutStructSection) { // spill on access to specific dylayout fields (jnc.DynamicLayout.m_size)
		bool result = m_module->m_dynamicLayoutMgr.finalizeStructSection();
		if (!result)
			return false;
	}

	Value opValue;
	bool result = prepareOperand(rawOpValue, &opValue);
	if (!result)
		return false;

	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_ClassPtr);
	ClassPtrType* opType = (ClassPtrType*)opValue.getType();
	uint_t ptrTypeFlags = calcFieldPtrFlags(opType->getFlags(), field) | PtrTypeFlag_Safe;

	if (!m_module->hasCodeGen()) {
		Type* resultType = field->getType()->getTypeKind() == TypeKind_Class ?
			(Type*)((ClassType*)field->getType())->getClassPtrType(
				TypeKind_ClassRef,
				ptrTypeFlags
			) :
			field->getDataPtrType(
				TypeKind_DataRef,
				ptrTypeFlags & ~PtrTypeFlag_PtrKindMask | DataPtrKind_Lean
			);

		resultValue->setType(getFoldedTypeIfDual(resultType, opValue.getType(), field, viaNamespace));
		return true;
	}

	checkNullPtr(opValue);

	MemberCoord dummyCoord;
	if (!coord)
		coord = &dummyCoord;

	coord->m_llvmIndexArray.insert(0, 0);
	coord->m_llvmIndexArray.append(field->getLlvmIndex());

	if (field->getType()->getTypeKind() == TypeKind_Class)
		coord->m_llvmIndexArray.append(1); // iface struct

	Value ptrValue;
	result = getFieldPtrImpl(opValue,  classType->getIfaceStructType(), coord, NULL, &ptrValue);
	if (!result)
		return false;

	if (field->getType()->getTypeKind() == TypeKind_Class) {
		ClassPtrType* ptrType = getFoldedTypeIfDual(
			((ClassType*)field->getType())->getClassPtrType(TypeKind_ClassRef, ptrTypeFlags),
			opValue.getType(),
			field,
			viaNamespace
		);

		resultValue->setLlvmValue(ptrValue.getLlvmValue(), ptrType);
	} else {
		DataPtrType* ptrType = getFoldedTypeIfDual(
			field->getDataPtrType(TypeKind_DataRef, ptrTypeFlags & ~PtrTypeFlag_PtrKindMask | DataPtrKind_Lean),
			opValue.getType(),
			field,
			viaNamespace
		);

		resultValue->setLeanDataPtr(
			ptrValue.getLlvmValue(),
			ptrType,
			opValue,
			ptrValue,
			field->getStorageSize()
		);
	}

	return true;
}

bool
OperatorMgr::getPropertyField(
	const Value& opValue,
	ModuleItem* member,
	Value* resultValue
) {
	ModuleItemKind itemKind = member->getItemKind();

	switch (itemKind) {
	case ModuleItemKind_Field:
		break;

	case ModuleItemKind_Variable:
		resultValue->setVariable((Variable*)member);
		return true;

	default:
		ASSERT(false);
	}

	ASSERT(opValue.getValueKind() == ValueKind_Property);
	ASSERT(member->getItemKind() == ModuleItemKind_Field);

	Property* prop = opValue.getProperty();

	Closure* closure = opValue.getClosure();
	ASSERT(closure);

	Value parentValue = *closure->getArgValueList()->getHead();
	Type* parentValueType = parentValue.getType();

	DerivableType* parentType = prop->getParentType();
	ASSERT(parentType);

	Type* parentPtrType;
	uint_t ptrTypeFlags = parentValueType->getFlags() & PtrTypeFlag_All;

	if (parentType->getTypeKind() == TypeKind_Class)
		parentPtrType = ((ClassType*)parentType)->getClassPtrType(ptrTypeFlags);
	else {
		if (!(parentValueType->getTypeKindFlags() & TypeKindFlag_DataPtr))
			ptrTypeFlags &= ~PtrTypeFlag_PtrKindMask;

		parentPtrType = parentType->getDataPtrType(ptrTypeFlags);
	}

	return
		castOperator(&parentValue, parentPtrType) &&
		getField(parentValue, parentType, (Field*)member, resultValue);
}

//..............................................................................

} // namespace ct
} // namespace jnc
