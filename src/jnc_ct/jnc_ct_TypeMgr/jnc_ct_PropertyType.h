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

#include "jnc_PropertyType.h"
#include "jnc_ct_FunctionTypeOverload.h"
#include "jnc_ct_StructType.h"

namespace jnc {
namespace ct {

class PropertyPtrType;
class ClassType;

//..............................................................................

struct PropertyPtrTypeTuple {
	PropertyPtrType* m_ptrTypeArray[2][PropertyPtrKind__Count][ConstKind__Count][2]; // ref x ptrkind x constkind x safe

	PropertyPtrTypeTuple():
		m_ptrTypeArray() {}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class PropertyType: public Type {
	friend class TypeMgr;

protected:
	FunctionType* m_getterType;
	FunctionTypeOverload m_setterType;
	FunctionType* m_binderType;
	PropertyType* m_stdObjectMemberPropertyType;
	PropertyType* m_shortType;
	StructType* m_vtableStructType;
	std::unique_ptr<PropertyPtrTypeTuple> m_propertyPtrTypeTuple;

	sl::String m_bindableEventName;

public:
	PropertyType();

	bool
	isConst() {
		return m_setterType.isEmpty();
	}

	bool
	isIndexed() {
		return !m_getterType->getArgArray().isEmpty();
	}

	bool
	isMemberPropertyType() {
		return m_getterType->isMemberMethodType();
	}

	Type*
	getThisArgType() {
		return m_getterType->getThisArgType();
	}

	DerivableType*
	getThisTargetType() {
		return m_getterType->getThisTargetType();
	}

	FunctionType*
	getGetterType() {
		return m_getterType;
	}

	FunctionTypeOverload*
	getSetterType() {
		return &m_setterType;
	}

	FunctionType*
	getBinderType() {
		return m_binderType;
	}

	Type*
	getReturnType() {
		ASSERT(m_getterType);
		return m_getterType->getReturnType();
	}

	PropertyType*
	getMemberPropertyType(ClassType* type);

	PropertyType*
	getStdObjectMemberPropertyType();

	PropertyType*
	getShortType();

	PropertyPtrType*
	getPropertyPtrType(
		TypeKind typeKind,
		uint_t flags = 0
	);

	PropertyPtrType*
	getPropertyPtrType(uint_t flags = 0) {
		return getPropertyPtrType(TypeKind_PropertyPtr, flags);
	}

	StructType*
	getVtableStructType();

	const sl::String&
	getBindableEventName() {
		return m_bindableEventName;
	}

	sl::StringRef
	getTypeModifierString();

	// createSignature returns TypeFlag_SignatureFinal or 0

	static
	uint_t
	createSignature(
		sl::String* signature,
		FunctionType* getterType,
		const FunctionTypeOverload& setterType,
		uint_t flags
	);

	virtual
	bool
	deduceTemplateArgs(
		sl::Array<Type*>* templateArgTypeArray,
		Type* referenceType
	);

protected:
	virtual
	void
	prepareSignature();

	virtual
	sl::StringRef
	createItemString(size_t index);

	virtual
	void
	prepareLlvmType() {
		ASSERT(false);
	}

	virtual
	void
	prepareTypeVariable() {
		prepareSimpleTypeVariable(StdType_PropertyType);
	}

	virtual
	bool
	resolveImports() {
		return
			m_getterType->ensureNoImports() &&
			(m_setterType.isEmpty() || m_setterType.ensureNoImports());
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
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
PropertyType::PropertyType() {
	m_typeKind = TypeKind_Property;
	m_getterType = NULL;
	m_binderType = NULL;
	m_stdObjectMemberPropertyType = NULL;
	m_shortType = NULL;
	m_vtableStructType = NULL;
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

bool
checkPropertyAccessorTypes( // index arguments must match the getter
	FunctionType* getterType,
	const FunctionTypeOverload& setterType
);

//..............................................................................

} // namespace ct
} // namespace jnc
