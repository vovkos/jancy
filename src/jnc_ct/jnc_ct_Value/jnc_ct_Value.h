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

#include "jnc_Function.h"
#include "jnc_ct_Type.h"
#include "jnc_ct_GlobalNamespace.h"

namespace jnc {
namespace ct {

class Template;
class Scope;
class Variable;
class Function;
class FunctionTypeOverload;
class Property;
class Field;
class ClassType;
class Closure;
class LeanDataPtrValidator;

//..............................................................................

enum ConstBool {
	ConstBool_Undefined = -1, // not a constant (or an error)
	ConstBool_False     = 0,
	ConstBool_True      = 1,
};

//..............................................................................

enum ValueKind {
	ValueKind_Void = 0,
	ValueKind_Null,
	ValueKind_Namespace,
	ValueKind_Template,
	ValueKind_Type,
	ValueKind_Const,
	ValueKind_Variable,
	ValueKind_Function,
	ValueKind_FunctionOverload,
	ValueKind_Property,
	ValueKind_Field,
	ValueKind_LlvmRegister,
	ValueKind_BoolNot,
	ValueKind_BoolAnd,
	ValueKind_BoolOr,
	ValueKind__Count,
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

const char*
getValueKindString(ValueKind valueKind);

// dual types never enter values

bool
isValidValueType(Type* type);

//..............................................................................

class Value {
	friend class Parser;

protected:
	ValueKind m_valueKind;
	Type* m_type;

	union {
		ModuleItem* m_item;
		Namespace* m_namespace;
		Template* m_template;
		Variable* m_variable;
		Function* m_function;
		FunctionOverload* m_functionOverload;
		Property* m_property;
		Field* m_field;
	};

	rc::Buf<char> m_data; // const data/field offset/via-namespace (depends on m_valueKind)
	rc::Ptr<Closure> m_closure;

	// codegen-only

	mutable rc::Ptr<LeanDataPtrValidator> m_leanDataPtrValidator;
	mutable llvm::Value* m_llvmValue;

public:
	Value() {
		init();
	}

	Value(
		const Value& value,
		Type* type
	) {
		init();
		overrideType(value, type);
	}

	Value(
		int64_t value,
		Type* type
	) {
		init();
		createConst(&value, type);
	}

	Value(
		const void* p,
		Type* type
	) {
		init();
		createConst(p, type);
	}

	Value(Type* type) {
		init();
		setType(type);
	}

	Value(GlobalNamespace* nspace) {
		init();
		setNamespace(nspace);
	}

	Value(Template* templ) {
		init();
		setTemplate(templ);
	}

	Value(Variable* variable) {
		init();
		setVariable(variable);
	}

	Value(Function* function) {
		init();
		setFunction(function);
	}

	Value(FunctionOverload* functionOverload) {
		init();
		setFunctionOverload(functionOverload);
	}

	Value(OverloadableFunction function) {
		init();
		setOverloadableFunction(function);
	}

	Value(Property* prop) {
		init();
		setProperty(prop);
	}

	Value(EnumConst* enumConst) {
		init();
		setEnumConst(enumConst);
	}

	Value(
		llvm::Value* llvmValue,
		Type* type = NULL,
		ValueKind valueKind = ValueKind_LlvmRegister
	) {
		init();
		setLlvmValue(llvmValue, type, valueKind);
	}

	explicit operator bool() const {
		return !isEmpty();
	}

	ValueKind
	getValueKind() const {
		return m_valueKind;
	}

	bool
	isEmpty() const {
		return m_valueKind == ValueKind_Void;
	}

	bool
	isNull() const {
		return m_valueKind == ValueKind_Null;
	}

	Type*
	getType() const {
		return m_type;
	}

	ModuleItem*
	getModuleItem() const {
		return m_item;
	}

	Namespace*
	getNamespace() const {
		ASSERT(m_valueKind == ValueKind_Namespace);
		return m_namespace;
	}

	Template*
	getTemplate() const {
		ASSERT(m_valueKind == ValueKind_Template);
		return m_template;
	}

	Variable*
	getVariable() const {
		ASSERT(m_valueKind == ValueKind_Variable);
		return m_variable;
	}

	Function*
	getFunction() const {
		ASSERT(m_valueKind == ValueKind_Function);
		return m_function;
	}

	FunctionOverload*
	getFunctionOverload() const {
		ASSERT(m_valueKind == ValueKind_FunctionOverload);
		return m_functionOverload;
	}

	Property*
	getProperty() const {
		ASSERT(m_valueKind == ValueKind_Property);
		return m_property;
	}

	Field*
	getField() const {
		ASSERT(m_valueKind == ValueKind_Field);
		return m_field;
	}

	Namespace*
	getViaNamespace() const;

	const void*
	getConstData() const {
		ASSERT(m_valueKind == ValueKind_Const || m_valueKind == ValueKind_Field);
		return m_data.cp();
	}

	void*
	getConstData() {
		ASSERT(m_valueKind == ValueKind_Const);
		return m_data.p();
	}

	bool
	getBool() const {
		ASSERT(m_valueKind == ValueKind_Const && m_type->getSize() >= sizeof(bool));
		return *(const bool*)m_data.cp();
	}

	int
	getInt() const {
		ASSERT(m_valueKind == ValueKind_Const && m_type->getSize() >= sizeof(int));
		return *(const int*)m_data.cp();
	}

	intptr_t
	getIntPtr() const {
		ASSERT(m_valueKind == ValueKind_Const && m_type->getSize() >= sizeof(intptr_t));
		return *(const intptr_t*)m_data.cp();
	}

	int32_t
	getInt32() const {
		ASSERT(m_valueKind == ValueKind_Const && m_type->getSize() >= sizeof(int32_t));
		return *(const int32_t*)m_data.cp();
	}

	int64_t
	getInt64() const {
		ASSERT(m_valueKind == ValueKind_Const && m_type->getSize() >= sizeof(int64_t));
		return *(const int64_t*)m_data.cp();
	}

	size_t
	getSizeT() const {
		ASSERT(m_valueKind == ValueKind_Const && m_type->getSize() >= sizeof(size_t));
		return *(const size_t*)m_data.cp();
	}

	int32_t
	integerCast32() const;

	int64_t
	integerCast64() const;

	intptr_t
	integerCastToIntPtr() const {
#if (JNC_PTR_BITS == 64)
		return integerCast64();
#else
		return integerCast32();
#endif
	}

	size_t
	integerCastToSizeT() const {
		return integerCastToIntPtr();
	}

	float
	getFloat() const {
		ASSERT(m_valueKind == ValueKind_Const && m_type->getSize() >= sizeof(float));
		return *(const float*)m_data.cp();
	}

	double
	getDouble() const {
		ASSERT(m_valueKind == ValueKind_Const && m_type->getSize() >= sizeof(double));
		return *(const double*)m_data.cp();
	}

	size_t
	getFieldOffset() const {
		ASSERT(m_valueKind == ValueKind_Field && m_data.getSize() >= sizeof(size_t));
		return *(const size_t*)m_data.cp();
	}

	bool
	hasLlvmValue() const {
		return m_llvmValue != NULL || m_valueKind == ValueKind_Const;
	}

	llvm::Value*
	getLlvmValue() const;

	sl::String
	getLlvmTypeString() const {
		llvm::Value* llvmValue = getLlvmValue();
		return llvmValue ? ct::getLlvmTypeString(llvmValue->getType()) : sl::String();
	}

	static
	llvm::Constant*
	getLlvmConst(
		Type* type,
		const void* p
	);

	Closure*
	getClosure() const {
		return m_closure;
	}

	Closure*
	createClosure();

	void
	setClosure(Closure* closure);

	void
	clearClosure() {
		m_closure = rc::g_nullPtr;
	}

	Type*
	getClosureAwareType() const;

	void
	overrideType(Type* type) {
		ASSERT(isValidValueType(type));
		m_type = type;
	}

	void
	overrideType(
		const Value& value,
		Type* type
	) {
		*this = value;
		overrideType(type);
	}

	void
	overrideType(
		Value&& value,
		Type* type
	) {
		*this = std::move(value);
		overrideType(type);
	}

	void
	clear();

	bool
	isZero() const {
		return
			m_valueKind == ValueKind_Const &&
			m_type->getTypeKind() == TypeKind_Int8 &&
			*(char*)m_data.cp() == 0;
	}

	ConstBool
	getConstBool() const;

	void
	setVoid(Module* module);

	void
	setNull(Module* module);

	void
	setNamespace(GlobalNamespace* nspace) {
		setNamespace(nspace, nspace->getModule());
	}

	void
	setNamespace(NamedType* type) {
		setNamespace(type, type->getModule());
	}

	void
	setNamespace(
		Namespace* nspace,
		Module* module
	);

	void
	setTemplate(Template* templ); // accessed via its own namespace

	void
	setTemplate(
		Template* templ,
		Namespace* viaNamespace
	);

	void
	setType(Type* type);

	void
	setVariable(Variable* variable) {
		bool result = trySetVariable(variable);
		ASSERT(result);
	}

	bool
	trySetVariable(Variable* variable); // accessed via the current namespace

	bool
	trySetVariable( // folds the variable's dual type (variables have no object)
		Variable* variable,
		Namespace* viaNamespace
	);

	void
	setFunction(Function* function) {
		bool result = trySetFunction(function);
		ASSERT(result);
	}

	void
	setFunction(
		Function* function,
		FunctionType* functionType
	);

	bool
	trySetFunction( // accessed via the current namespace
		Function* function,
		Type* objectType = NULL // NULL: no object
	);

	bool
	trySetFunction( // folds the function's dual type as seen through the object (NULL if none)
		Function* function,
		Type* objectType,
		Namespace* viaNamespace
	);

	void
	setFunctionOverload(FunctionOverload* functionOverload) {
		bool result = trySetFunctionOverload(functionOverload);
		ASSERT(result);
	}

	bool
	trySetFunctionOverload(FunctionOverload* functionOverload); // accessed via its own namespace

	bool
	trySetFunctionOverload(
		FunctionOverload* functionOverload,
		Namespace* viaNamespace
	);

	void
	setOverloadableFunction(OverloadableFunction function) {
		bool result = trySetOverloadableFunction(function);
		ASSERT(result);
	}

	void
	setOverloadableFunction(
		OverloadableFunction function,
		const FunctionTypeOverload& typeOverload
	);

	bool
	trySetOverloadableFunction(OverloadableFunction function) {
		return function->getItemKind() == ModuleItemKind_Function ?
			trySetFunction(function.getFunction()) :
			trySetFunctionOverload(function.getFunctionOverload());
	}

	void
	setProperty(Property* prop) {
		bool result = trySetProperty(prop);
		ASSERT(result);
	}

	void
	setProperty(
		Property* prop,
		PropertyType* propertyType,
		ConstKind constKind = ConstKind_None
	);

	bool
	trySetProperty( // accessed via the current namespace
		Property* prop,
		Type* objectType = NULL // NULL: no object
	);

	bool
	trySetProperty( // folds the property's dual type as seen through the object (NULL if none)
		Property* prop,
		Type* objectType,
		Namespace* viaNamespace
	);

	void
	setEnumConst(EnumConst* enumConst) {
		bool result = trySetEnumConst(enumConst);
		ASSERT(result);
	}

	bool
	trySetEnumConst(EnumConst* enumConst);

	void
	setField(
		Field* field,
		size_t baseOffset
	);

	void
	setLlvmValue(
		llvm::Value* llvmValue,
		Type* type,
		ValueKind valueKind = ValueKind_LlvmRegister
	);

	LeanDataPtrValidator*
	getLeanDataPtrValidator() const;

	void
	setLeanDataPtrValidator(LeanDataPtrValidator* validator);

	void
	setLeanDataPtrValidator(const Value& originValue);

	void
	setLeanDataPtrValidator(
		const Value& originValue,
		const Value& rangeBeginValue,
		size_t rangeLength
	);

	void
	setLeanDataPtr(
		llvm::Value* llvmValue,
		DataPtrType* type,
		LeanDataPtrValidator* validator
	) {
		setLlvmValue(llvmValue, (Type*)type);
		setLeanDataPtrValidator(validator);
	}

	void
	setLeanDataPtr(
		llvm::Value* llvmValue,
		DataPtrType* type,
		const Value& originValue
	) {
		setLlvmValue(llvmValue, (Type*)type);
		setLeanDataPtrValidator(originValue);
	}

	void
	setLeanDataPtr(
		llvm::Value* llvmValue,
		DataPtrType* type,
		const Value& originValue,
		const Value& rangeBeginValue,
		size_t rangeLength
	) {
		setLlvmValue(llvmValue, (Type*)type);
		setLeanDataPtrValidator(originValue, rangeBeginValue, rangeLength);
	}

	bool
	createConst(
		const void* p,
		Type* type
	);

	void
	setConstBool1(
		bool value,
		Module* module
	) {
		createConst(&value, getSimpleType(TypeKind_Bool1, module));
	}

	void
	setConstBool8(
		bool value,
		Module* module
	) {
		createConst(&value, getSimpleType(TypeKind_Bool8, module));
	}

	void
	setConstInt32(
		int32_t value,
		Type* type
	) {
		createConst(&value, type);
	}

	void
	setConstInt32(
		int32_t value,
		Module* module
	) {
		Type* type = getSimpleType(getInt32TypeKind(value), module);
		setConstInt32(value, type);
	}

	void
	setConstInt32_u(
		uint32_t value,
		Module* module
	) {
		Type* type = getSimpleType(getInt32TypeKind_u(value), module);
		setConstInt32(value, type);
	}

	void
	setConstInt64(
		int64_t value,
		Type* type
	) {
		createConst(&value, type);
	}

	void
	setConstInt64(
		int64_t value,
		Module* module
	) {
		Type* type = getSimpleType(getInt64TypeKind(value), module);
		setConstInt64(value, type);
	}

	void
	setConstInt64_u(
		uint64_t value,
		Module* module
	) {
		Type* type = getSimpleType(getInt64TypeKind_u(value), module);
		setConstInt64(value, type);
	}

	void
	setConstSizeT(
		size_t value,
		Type* type
	) {
		createConst(&value, type);
	}

	void
	setConstSizeT(
		size_t value,
		Module* module
	) {
		createConst(&value, getSimpleType(TypeKind_SizeT, module));
	}

	void
	setConstFloat(
		float value,
		Module* module
	) {
		createConst(&value, getSimpleType(TypeKind_Float, module));
	}

	void
	setConstDouble(
		double value,
		Module* module
	) {
		createConst(&value, getSimpleType(TypeKind_Double, module));
	}

	void
	setEmptyCharArray(Module* module) {
		setCharArray("", 1, module);
	}

	void
	setCharArray(
		const sl::StringRef& string,
		Module* module
	) {
		if (string.isEmpty())
			setEmptyCharArray(module);
		else {
			setCharArray(NULL, string.getLength() + 1, module);
			memcpy(m_data.p(), string.cp(), string.getLength());
		}
	}

	void
	setCharArray(
		const void* p,
		size_t count,
		Module* module
	);

protected:
	void
	init();

	void
	setViaNamespace(Namespace* viaNamespace); // overloads & templates are resolved later

	void
	prepareLlvmValue() const {
		ASSERT(!m_llvmValue && m_valueKind == ValueKind_Const);
		m_llvmValue = getLlvmConst(m_type, getConstData()); // mutable
	}
};

extern AXL_SELECT_ANY const Value g_nullValue = Value();

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
void
Value::init() {
	m_valueKind = ValueKind_Void;
	m_type = NULL;
	m_variable = NULL;
	m_llvmValue = NULL;
}

inline
void
Value::clear() {
	m_valueKind = ValueKind_Void;
	m_type = NULL;
	m_item = NULL;
	m_llvmValue = NULL;
	m_closure = rc::g_nullPtr;
	m_leanDataPtrValidator = rc::g_nullPtr;
}

inline
Namespace*
Value::getViaNamespace() const {
	ASSERT(m_valueKind == ValueKind_FunctionOverload || m_valueKind == ValueKind_Template);
	ASSERT(m_data.getSize() >= sizeof(Namespace*));
	return *(Namespace* const*)m_data.cp();
}

inline
void
Value::setViaNamespace(Namespace* viaNamespace) {
	m_data.createBuffer(sizeof(Namespace*));
	*(Namespace**)m_data.p() = viaNamespace;
}

inline
llvm::Value*
Value::getLlvmValue() const {
	if (!m_llvmValue)
		prepareLlvmValue();

	return m_llvmValue;
}

//..............................................................................

inline
Value
Type::getZeroValue() {
	Value value;
	value.createConst(NULL, this);
	return value;
}

inline
Value
Type::getUndefValue() {
	llvm::Value* llvmValue = llvm::UndefValue::get(getLlvmType());
	return Value(llvmValue, this);
}

inline
Value
Type::getErrorCodeValue() {
	ASSERT(isErrorCodeType(this));

	uint_t typeKindFlags = getTypeKindFlags();
	if ((typeKindFlags & (TypeKindFlag_Bool | TypeKindFlag_Integer)) != TypeKindFlag_Integer)
		return getZeroValue();

	Value errorCodeValue;
	uint64_t minusOne = -1;
	errorCodeValue.createConst(&minusOne, this);
	return errorCodeValue;
}

//..............................................................................

} // namespace ct
} // namespace jnc
