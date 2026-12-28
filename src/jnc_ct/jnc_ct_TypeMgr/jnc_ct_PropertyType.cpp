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
#include "jnc_ct_PropertyType.h"
#include "jnc_ct_Decl.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

uint_t
PropertyType::createSignature(
	sl::String* string,
	FunctionType* getterType,
	const FunctionTypeOverload& setterType,
	uint_t flags
) {
	*string = "Y";

	if (flags & PropertyTypeFlag_Bindable)
		string->appendCu('b');

	*string += getterType->getSignature();

	uint_t getterTypeFlags = getterType->getFlags();
	uint_t signatureFlags = getterTypeFlags & TypeFlag_SignatureFinal;

	size_t overloadCount = setterType.getOverloadCount();
	for (size_t i = 0; i < overloadCount; i++) {
		FunctionType* overloadType = setterType.getOverload(i);
		*string += overloadType->getSignature();
		uint_t overloadTypeFlags = overloadType->getFlags();
		signatureFlags &= overloadTypeFlags;
	}

	return signatureFlags | TypeFlag_SignatureReady;
}

sl::StringRef
PropertyType::getTypeModifierString() {
	sl::String string;

	if (m_flags & PropertyTypeFlag_Const)
		string += "const ";

	if (m_flags & PropertyTypeFlag_Bindable)
		string += "bindable ";

	// to make output cleaner: don't append 'indexed' to simple member properties
	// -- even though they ARE indexed

	size_t argCount = m_getterType->getArgArray().getCount();
	if (argCount >= 2 || argCount == 1 && !m_getterType->isMemberMethodType())
		string += "indexed ";

	if (!string.isEmpty())
		string.chop(1);

	return string;
}

void
PropertyType::prepareSignature() {
	sl::String signature;
	uint_t signatureFlags = createSignature(&signature, m_getterType, m_setterType, m_flags);
	m_signature = signature;
	m_flags |= signatureFlags & TypeFlag_SignatureMask;
}

sl::StringRef
PropertyType::createItemString(size_t index) {
	switch (index) {
	case TypeStringKind_Prefix:
	case TypeStringKind_DoxyLinkedTextPrefix: {
		Type* returnType = getReturnType();
		sl::String string = returnType->getItemString(index);
		sl::StringRef modifierString = getTypeModifierString();
		if (!modifierString.isEmpty()) {
			string.appendCu(' ');
			string += modifierString;
		}

		string += " property";
		return string;
		}

	case TypeStringKind_Suffix:
	case TypeStringKind_DoxyLinkedTextSuffix:
		return m_getterType->getItemString(index);

	case TypeStringKind_DoxyTypeString: {
		sl::String string = Type::createItemString(index);
		m_getterType->appendDoxyArgString(&string);
		return string;
		}

	default:
		return Type::createItemString(index);
	}
}

bool
PropertyType::resolveImports() {
	bool result =
		m_getterType->ensureNoImports() &&
		(m_setterType.isEmpty() || m_setterType.ensureNoImports());

	if (!result)
		return false;

	updateDualFlags();
	return true;
}

void
PropertyType::updateDualFlags() {
	uint_t flags = m_getterType->getFlags();
	size_t count = m_setterType.getOverloadCount();
	for (size_t i = 0; i < count; i++)
		flags |= m_setterType.getOverload(i)->getFlags();

	m_flags |= flags & TypeFlag_Dual;
}

bool
PropertyType::calcLayout() {
	return
		ensureNoImports() &&
		m_getterType->ensureLayout() &&
		(m_setterType.isEmpty() || m_setterType.ensureLayout());
}

Type*
PropertyType::calcFoldedDualType(
	AccessKind accessKind,
	ConstKind constKind
) {
	ASSERT(m_flags & TypeFlag_Dual);

	FunctionType* getterType = m_module->m_typeMgr.getFoldedTypeIfDual(m_getterType, accessKind, constKind);
	FunctionTypeOverload setterType;

	size_t count = m_setterType.getOverloadCount();
	for (size_t i = 0; i < count; i++) {
		FunctionType* overloadType = m_module->m_typeMgr.getFoldedTypeIfDual(m_setterType.getOverload(i), accessKind, constKind);
		setterType.forceAddOverload(overloadType);
	}

	return m_module->m_typeMgr.getPropertyType(
		getterType,
		setterType,
		m_flags & PropertyTypeFlag_All
	);
}

bool
PropertyType::deduceTemplateArgs(
	sl::Array<Type*>* templateArgTypeArray,
	Type* referenceType
) {
	if (referenceType->getTypeKind() != TypeKind_Property) {
		setTemplateArgDeductionError(referenceType);
		return false;
	}

	PropertyType* type = (PropertyType*)referenceType;
	return m_getterType->getReturnType()->deduceTemplateArgs(
		templateArgTypeArray,
		type->m_getterType->getReturnType()
	);
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

bool
checkPropertyAccessorTypes(
	FunctionType* getterType,
	const FunctionTypeOverload& setterType
) {
	const sl::RcArray<FunctionArg*>& getterArgArray = getterType->getShortType()->getArgArray();
	size_t count = setterType.getOverloadCount();
	for (size_t i = 0; i < count; i++) {
		const sl::RcArray<FunctionArg*>& setterArgArray = setterType.getOverload(i)->getShortType()->getArgArray();
		if (setterArgArray.isEmpty())
			return err::fail("'set' must have at least one argument");

		size_t count = getterArgArray.getCount();
		if (setterArgArray.getCount() != count + 1)
			return err::fail("index argument count mismatch in property accessors");

		for (size_t i = 0; i < count; i++)
			if (!setterArgArray[i]->getType()->isEqual(getterArgArray[i]->getType()))
				return err::fail("index argument type mismatch in property accessors");
	}

	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
