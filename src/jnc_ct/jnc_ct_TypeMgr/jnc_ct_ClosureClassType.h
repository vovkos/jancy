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

#include "jnc_ct_ClassType.h"
#include "jnc_ct_Property.h"

namespace jnc {
namespace ct {

//..............................................................................

class ClosureClassType: public ClassType {
	friend class TypeMgr;

protected:
	// thin-to-fat closures never change and hold no gc roots, so keep them off gc-heap

	struct StaticClosure {
		Box m_box;
		IfaceHdr m_ifaceHdr;
		void* m_target;

		StaticClosure() {
			m_box.m_type = NULL;
		}
	};

public:
	sl::Array<size_t> m_closureMap;
	size_t m_thisArgFieldIdx;

protected:
	sys::Lock m_staticClosureLock;
	sl::SimpleHashTable<void*, StaticClosure> m_staticClosureMap; // entries have stable addresses

public:
	ClosureClassType();

	size_t
	getThisArgFieldIdx() {
		return m_thisArgFieldIdx;
	}

	static
	sl::String
	createSignature(
		Type* targetType, // function or property
		Type* thunkType, // function or property
		Type* const* argTypeArray,
		const size_t* closureMap,
		size_t closureArgCount,
		size_t thisArgIdx
	);

	IfaceHdr*
	strengthen(IfaceHdr* p);

	IfaceHdr*
	getStaticClosure(void* target); // thin function or property ptr

protected:
	void
	buildArgValueList(
		const Value& closureValue,
		const Value* thunkArgValueArray,
		size_t thunkArgCount,
		sl::BoxList<Value>* argValueList
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
ClosureClassType::ClosureClassType() {
	m_namespaceStatus = NamespaceStatus_Ready;
	m_flags |= ClassTypeFlag_Closure;
	m_thisArgFieldIdx = -1;
}

//..............................................................................

class FunctionClosureClassType: public ClosureClassType {
	friend class TypeMgr;

protected:
	class ThunkFunction: public CompilableFunction {
	public:
		virtual
		bool
		compile() {
			return static_cast<FunctionClosureClassType*>(m_parentNamespace)->compileThunkFunction(this);
		}
	};

protected:
	Function* m_thunkFunction;

public:
	FunctionClosureClassType();

	Function*
	getThunkFunction() {
		return m_thunkFunction;
	}

protected:
	bool
	compileThunkFunction(Function* function);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
FunctionClosureClassType::FunctionClosureClassType() {
	m_classTypeKind = ClassTypeKind_FunctionClosure;
	m_thunkFunction = NULL;
}

//..............................................................................

class PropertyClosureClassType: public ClosureClassType {
	friend class TypeMgr;

protected:
	class ThunkProperty: public Property {
	protected:
		virtual
		Function*
		createAccessor(
			FunctionKind functionKind,
			FunctionType* type
		);
	};

	class Accessor: public CompilableFunction {
	public:
		virtual
		bool
		compile() {
			Property* prop = static_cast<Property*>(m_parentNamespace);
			return static_cast<PropertyClosureClassType*>(prop->getParentNamespace())->compileAccessor(this);
		}
	};

protected:
	Property* m_thunkProperty;

public:
	PropertyClosureClassType();

	Property*
	getThunkProperty() {
		return m_thunkProperty;
	}

protected:
	bool
	compileAccessor(Function* accessor);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
PropertyClosureClassType::PropertyClosureClassType() {
	m_classTypeKind = ClassTypeKind_PropertyClosure;
	m_thunkProperty = NULL;
}

//..............................................................................

class DataClosureClassType: public ClassType {
	friend class TypeMgr;

protected:
	class ThunkProperty: public Property {
	protected:
		virtual
		Function*
		createAccessor(
			FunctionKind functionKind,
			FunctionType* type
		);
	};

	class Getter: public CompilableFunction {
	public:
		virtual
		bool
		compile() {
			Property* prop = static_cast<Property*>(m_parentNamespace);
			return static_cast<DataClosureClassType*>(prop->getParentNamespace())->compileGetter(this);
		}
	};

	class Setter: public CompilableFunction {
	public:
		virtual
		bool
		compile() {
			Property* prop = static_cast<Property*>(m_parentNamespace);
			return static_cast<DataClosureClassType*>(prop->getParentNamespace())->compileSetter(this);
		}
	};

protected:
	Property* m_thunkProperty;

public:
	DataClosureClassType();

	Property*
	getThunkProperty() {
		return m_thunkProperty;
	}

	static
	sl::String
	createSignature(
		Type* targetType,
		PropertyType* thunkType
	);

protected:
	bool
	compileGetter(Function* getter);

	bool
	compileSetter(Function* setter);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
DataClosureClassType::DataClosureClassType() {
	m_classTypeKind = ClassTypeKind_DataClosure;
	m_thunkProperty = NULL;
}

//..............................................................................

} // namespace ct
} // namespace jnc
