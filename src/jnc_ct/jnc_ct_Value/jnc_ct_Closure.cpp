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
#include "jnc_ct_Closure.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

Value
Closure::getThisArgValue() {
	ASSERT(m_thisArgIdx != -1);

	if (m_thisArgValue)
		return *m_thisArgValue;

	sl::BoxIterator<Value> it = m_argValueList.getHead();
	for (size_t i = 0; i < m_thisArgIdx; i++)
		it++;

	m_thisArgValue = it.p();
	return *m_thisArgValue;
}

void
Closure::setThisArgIdx(size_t thisArgIdx) {
	ASSERT(m_thisArgIdx == -1 && !m_thisArgValue); // only once
	ASSERT(thisArgIdx < m_argValueList.getCount());

	m_thisArgIdx = thisArgIdx;
	m_thisArgValue = NULL;
}

void
Closure::insertThisArgValue(const Value& value) {
	ASSERT(m_thisArgIdx == -1 && !m_thisArgValue); // only once

	sl::BoxIterator<Value> it = m_argValueList.insertHead(value);
	m_thisArgIdx = 0;
	m_thisArgValue = it.p();
}

void
Closure::copy(Closure* closure) {
	m_templateArgArray = closure->m_templateArgArray;
	m_thisArgValue = NULL;
	m_thisArgIdx = closure->m_thisArgIdx;

	m_argValueList.clear();
	sl::BoxIterator<Value> it = closure->m_argValueList.getHead();
	for (; it; it++)
		m_argValueList.insertTail(*it);
}

size_t
Closure::append(const Value& argValue) {
	sl::BoxIterator<Value> internalArg = m_argValueList.getHead();
	while (internalArg && !internalArg->isEmpty())
		internalArg++;

	if (internalArg)
		*internalArg = argValue;
	else
		m_argValueList.insertTail(argValue);

	return m_argValueList.getCount();
}

size_t
Closure::append(const sl::ConstBoxList<Value>& argValueList) {
	ASSERT(!argValueList.isEmpty());

	sl::ConstBoxIterator<Value> externalArg = prepend(argValueList);
	for (; externalArg; externalArg++)
		m_argValueList.insertTail(*externalArg);

	return m_argValueList.getCount();
}

size_t
Closure::append(sl::BoxList<Value>* argValueList) {
	ASSERT(!argValueList->isEmpty());

	sl::ConstBoxIterator<Value> externalArg = prepend(*argValueList);
	while (externalArg) {
		sl::BoxListEntry<Value>* entry = (sl::BoxListEntry<Value>*)(externalArg++).getEntry();
		argValueList->removeEntry(entry);
		m_argValueList.insertTailEntry(entry);
	}

	return m_argValueList.getCount();
}

size_t
Closure::appendTemplateArgs(const sl::ArrayRef<Type*>& argTypeArray) {
	size_t i = prependTemplateArgs(argTypeArray);
	size_t count = argTypeArray.getCount();
	if (i < count)
		m_templateArgArray.append(&argTypeArray[i], count - i);

	return m_templateArgArray.getCount();
}

sl::ConstBoxIterator<Value>
Closure::prepend(const sl::ConstBoxList<Value>& argValueList) {
	sl::BoxIterator<Value> internalArg = m_argValueList.getHead();
	sl::ConstBoxIterator<Value> externalArg = argValueList.getHead();

	for (;;) {
		for (;;) {
			if (!internalArg)
				return externalArg;

			if (internalArg->isEmpty())
				break;

			internalArg++;
		}

		*internalArg++ = *externalArg++;
		if (!externalArg)
			return externalArg;
	}
}

size_t
Closure::prependTemplateArgs(const sl::ArrayRef<Type*>& argTypeArray) {
	size_t i = 0;
	size_t j = 0;

	size_t internalCount = m_templateArgArray.getCount();
	size_t externalCount = argTypeArray.getCount();
	for (;;) {
		for (;;) {
			if (i >= internalCount)
				return j;

			if (!m_templateArgArray[i])
				break;

			i++;
		}

		m_templateArgArray[i++] = argTypeArray[j++];
		if (j >= externalCount)
			return j;
	}
}

bool
Closure::apply(sl::BoxList<Value>* argValueList) {
	if (m_argValueList.isEmpty())
		return true;

	sl::ConstBoxIterator<Value> closureArg = m_argValueList.getHead();
	sl::BoxIterator<Value> targetArg = argValueList->getHead();

	for (size_t i = 0; closureArg; closureArg++, i++) {
		if (!closureArg->isEmpty()) {
			argValueList->insertBefore(*closureArg, targetArg);
		} else if (targetArg) {
			targetArg++;
		} else {
			return err::fail("closure call misses argument #%d", i + 1);
		}
	}

	return true;
}

Type*
Closure::getClosureType(
	Type* type,
	uint_t ptrTypeFlagMask
) {
	TypeKind typeKind = type->getTypeKind();

	switch (typeKind) {
	case TypeKind_FunctionPtr:
	case TypeKind_FunctionRef:
		return getFunctionClosureType((FunctionPtrType*)type, ptrTypeFlagMask);

	case TypeKind_PropertyPtr:
	case TypeKind_PropertyRef:
		return getPropertyClosureType((PropertyPtrType*)type, ptrTypeFlagMask);

	default:
		return type;
	}
}

FunctionPtrType*
Closure::getFunctionClosureType(Function* function) {
	return getFunctionClosureType(function->getType()->getFunctionPtrType(TypeKind_FunctionRef, FunctionPtrKind_Thin));
}

bool
Closure::filterArgArray(
	const sl::ArrayRef<FunctionArg*>& formalArgArray,
	sl::Array<FunctionArg*>* resultArgArray
) {
	size_t closureArgCount = m_argValueList.getCount();
	size_t argCount = formalArgArray.getCount();
	if (closureArgCount > argCount)
		return err::fail("closure with %d arguments for function with %d arguments", closureArgCount, argCount);

	resultArgArray->clear();

	sl::BoxIterator<Value> closureArg = m_argValueList.getHead();
	size_t i = 0;
	size_t j = 0;
	for (; closureArg; closureArg++) {
		if (closureArg->isEmpty())
			i++;
		else {
			resultArgArray->append(formalArgArray + j, i - j);
			j = ++i;
		}
	}

	resultArgArray->append(formalArgArray + j, formalArgArray.getCount() - j);
	return true;
}

FunctionPtrType*
Closure::getFunctionClosureType(
	FunctionPtrType* ptrType,
	uint_t ptrTypeFlagMask
) {
	bool result;

	Module* module = ptrType->getModule();
	FunctionType* type = ptrType->getTargetType();

	if (type->getFlags() & FunctionTypeFlag_VarArg)
		return err::fail<FunctionPtrType*>(NULL, "function closures cannot be applied to vararg functions");

	sl::SmallArray<FunctionArg*> argArray;
	result = filterArgArray(type->getArgArray(), &argArray);
	if (!result)
		return NULL;

	FunctionType* closureType = module->m_typeMgr.getFunctionType(
		type->getCallConv(),
		type->getReturnType(),
		argArray
	);

	return closureType->getFunctionPtrType(
		ptrType->getTypeKind(),
		ptrType->getFlags() & ptrTypeFlagMask & ~PtrTypeFlag_PtrKindMask // closures are always fat
	);
}

PropertyPtrType*
Closure::getPropertyClosureType(
	PropertyPtrType* ptrType,
	uint_t ptrTypeFlagMask
) {
	bool result;

	Module* module = ptrType->getModule();
	PropertyType* type = ptrType->getTargetType();
	FunctionType* getterType = type->getGetterType();
	FunctionTypeOverload* setterType = type->getSetterType();

	sl::SmallArray<FunctionArg*> argArray;

	result =
		getterType->ensureLayout() &&
		filterArgArray(getterType->getArgArray(), &argArray);

	if (!result)
		return NULL;

	FunctionType* closureGetterType = module->m_typeMgr.getFunctionType(
		getterType->getCallConv(),
		getterType->getReturnType(),
		argArray
	);

	FunctionTypeOverload closureSetterType;
	size_t setterCount = setterType->getOverloadCount();
	for (size_t i = 0; i < setterCount; i++) {
		FunctionType* overloadType = setterType->getOverload(i);
		ASSERT(!overloadType->getArgArray().isEmpty());

		result = overloadType->ensureLayout();
		if (!result)
			return NULL;

		argArray.append(overloadType->getArgArray().getBack());

		FunctionType* closureOverloadType = module->m_typeMgr.getFunctionType(
			overloadType->getCallConv(),
			overloadType->getReturnType(),
			argArray
		);

		argArray.pop();

		result = closureSetterType.addOverload(closureOverloadType) != -1;
		if (!result)
			return NULL;
	}

	PropertyType* closureType = module->m_typeMgr.getPropertyType(
		closureGetterType,
		closureSetterType,
		type->getFlags() & PropertyTypeFlag_All
	);

	return closureType->getPropertyPtrType(
		ptrType->getTypeKind(),
		ptrType->getFlags() & ptrTypeFlagMask & ~PtrTypeFlag_PtrKindMask // closures are always fat
	);
}

//..............................................................................

} // namespace ct
} // namespace jnc
