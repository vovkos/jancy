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

#include "jnc_ct_Function.h"
#include "jnc_ct_LambdaFunction.h"
#include "jnc_ct_FunctionOverload.h"
#include "jnc_ct_Property.h"
#include "jnc_ct_StdFunction.h"

namespace jnc {
namespace ct {

class DerivableType;
class AsyncSequencerFunction;
class ClassType;
struct RegexCondStmt;
struct ReactorBody;

//..............................................................................

enum GlobalCtorDtorKind {
	GlobalCtorDtorKind_VariablePrimer,
	GlobalCtorDtorKind_VariableInitializer,
	GlobalCtorDtorKind_Constructor,
	GlobalCtorDtorKind_Destructor,
	GlobalCtorDtorKind__Count,
};

//..............................................................................

struct FunctionCompileContext {
	// FunctionMgr

	Function* m_currentFunction;
	FunctionType* m_currentFunctionType;
	Value m_thisValue;
	Value m_promiseValue;

	// OperatorMgr

	intptr_t m_unsafeEnterCount;

	// VariableMgr

	sl::Array<Variable*> m_liftedStackVariableArray;
	sl::Array<Variable*> m_argVariableArray;
	sl::Array<Variable*> m_reactorVariableArray;

	// GcShadowStackMgr

	Variable* m_frameVariable;
	Value m_gcRootArrayValue;
	sl::Array<GcShadowStackFrameMap*> m_functionFrameMapArray;
	size_t m_gcRootCount;

	// ControlFlowMgr

	sl::Array<BasicBlock*> m_asyncBlockArray;
	sl::Array<BasicBlock*> m_returnBlockArray;
	sl::Array<BasicBlock*> m_landingPadBlockArray;
	BasicBlock* m_currentBlock;
	BasicBlock* m_unreachableBlock;
	BasicBlock* m_catchFinallyFollowBlock;
	BasicBlock* m_returnBlock;
	BasicBlock* m_dynamicThrowBlock;
	BasicBlock* m_emissionLockBlock;
	Variable* m_returnValueVariable;
	Variable* m_finallyRouteIdxVariable;
	RegexCondStmt* m_regexCondStmt;
	std::unique_ptr<ReactorBody> m_reactorBody;
	size_t m_emissionLockCount;
	size_t m_finallyRouteIdx;
	size_t m_sjljFrameCount;
	Value m_sjljFrameArrayValue;
	Value m_prevSjljFrameValue;
};


// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class FunctionMgr {
	friend class Module;
	friend class DerivableType;
	friend class ClassType;
	friend class Function;
	friend class Parser;
	friend class AsyncLauncherFunction;
	friend class AsyncSequencerFunction;
	friend class LambdaFunction;

protected:
	Module* m_module;

	sl::List<Function> m_functionList;
	sl::List<FunctionOverload> m_functionOverloadList;
	sl::List<Property> m_propertyList;

	sl::StringHashTable<Function*> m_thunkFunctionMap;
	sl::StringHashTable<Property*> m_thunkPropertyMap;
	sl::StringHashTable<Function*> m_schedLauncherFunctionMap;

	sl::Array<AsyncSequencerFunction*> m_asyncSequencerFunctionArray;
	sl::Array<Function*> m_globalCtorDtorArrayTable[GlobalCtorDtorKind__Count];
	sl::Array<Function*> m_requiredExternalFunctionArray;

	Function* m_stdFunctionArray[StdFunc__Count];
	Property* m_stdPropertyArray[StdProp__Count];

	Function* m_currentFunction;
	FunctionType* m_currentFunctionType; // folded
	Value m_thisValue;
	Value m_promiseValue;

public:
	FunctionMgr();

	Module*
	getModule() {
		return m_module;
	}

	Function*
	getCurrentFunction() {
		return m_currentFunction;
	}

	FunctionType*
	getCurrentFunctionType() {
		ASSERT(m_currentFunctionType);
		return m_currentFunctionType;
	}

	Function*
	setCurrentFunction(Function* function);

	Property*
	getCurrentProperty() {
		return m_currentFunction ? m_currentFunction->getProperty() : NULL;
	}

	Value
	getThisValue() { // the actual 'this' arg (for lambdas, the closure)
		return m_thisValue;
	}

	Value
	getPromiseValue() {
		return m_promiseValue;
	}

	Value
	overrideThisValue(const Value& value);

	void
	clear();

	const sl::List<Function>&
	getFunctionList() {
		return m_functionList;
	}

	const sl::List<Property>&
	getPropertyList() {
		return m_propertyList;
	}

	const sl::Array<Function*>&
	getGlobalCtorDtorArray(GlobalCtorDtorKind kind) {
		ASSERT((size_t)kind < countof(m_globalCtorDtorArrayTable));
		return m_globalCtorDtorArrayTable[kind];
	}

	bool
	addGlobalCtorDtor(
		GlobalCtorDtorKind kind,
		Function* function
	);

	template <typename T>
	T*
	createFunction(
		const sl::StringRef& name,
		FunctionType* type
	);

	Function*
	createFunction(
		const sl::StringRef& name,
		FunctionType* type
	) {
		return createFunction<Function>(name, type);
	}

	template <typename T>
	T*
	createFunction(
		FunctionKind functionKind,
		FunctionType* type
	);

	Function*
	createFunction(
		FunctionKind functionKind,
		FunctionType* type
	) {
		return createFunction<Function>(functionKind, type);
	}

	template <typename T>
	T*
	createFunction(FunctionType* type) {
		return createFunction<T>(sl::String(), type);
	}

	Function*
	createFunction(FunctionType* type) {
		return createFunction<Function>(type);
	}

	template <typename T>
	T*
	createInternalFunction(
		const sl::StringRef& name,
		FunctionType* type
	);

	Function*
	createInternalFunction(
		const sl::StringRef& name,
		FunctionType* type
	) {
		return createInternalFunction<Function>(name, type);
	}

	FunctionOverload*
	createFunctionOverload(Function* function);

	template <typename T>
	T*
	createProperty(const sl::StringRef& name);

	Property*
	createProperty(const sl::StringRef& name) {
		return createProperty<Property>(name);
	}

	template <typename T>
	T*
	createInternalProperty(const sl::StringRef& name);

	Property*
	createInternalProperty(const sl::StringRef& name) {
		return createInternalProperty<Property>(name);
	}

	void
	prologue(
		Function* function,
		const lex::LineCol& pos
	);

	bool
	epilogue();

	bool
	fireOnChanged();

	void
	internalPrologue(
		Function* function,
		Value* argValueArray = NULL,
		size_t argCount = 0,
		const lex::LineCol* pos = NULL
	);

	void
	internalEpilogue();

	void
	replaceFieldVariableAllocas();

	void
	replaceAsyncAllocas();

	void
	makeSjljAllocasVolatile(); // after replacing all placeholder allocas!

	bool
	jitFunctions();

	// std functions & properties

	bool
	isStdFunctionUsed(StdFunc func) {
		ASSERT(func < StdFunc__Count);
		return m_stdFunctionArray[func] != NULL;
	}

	Function*
	getStdFunction(StdFunc func);

	bool
	isStdPropertyUsed(StdProp prop) {
		ASSERT(prop < StdProp__Count);
		return m_stdPropertyArray[prop] != NULL;
	}

	Property*
	getStdProperty(StdProp prop);

	Function*
	getDirectThunkFunction(
		Function* targetFunction,
		FunctionType* targetFunctionType, // folded
		FunctionType* thunkFunctionType,
		bool hasUnusedClosure = false
	);

	Property*
	getDirectThunkProperty(
		Property* targetProperty,
		PropertyType* targetPropertyType, // folded
		PropertyType* thunkPropertyType,
		bool hasUnusedClosure = false
	);

	Property*
	getDirectDataThunkProperty(
		Variable* targetVariable,
		PropertyType* thunkPropertyType,
		bool hasUnusedClosure = false
	);

	Function*
	getSchedLauncherFunction(FunctionPtrType* targetFunctionPtrType);

	void
	createThisValue();

	bool
	finalizeNamespaceProperties(const sl::ConstIterator<Property>& prevIt);

protected:
	void
	replaceFieldVariableAllocas(Function* function);

	void
	finalizeFunction(
		Function* function,
		bool wasNamespaceOpened
	);

	void
	captureFunctionCompileContext(FunctionCompileContext* context);

	void
	restoreFunctionCompileContext(FunctionCompileContext* context);


	Function*
	parseStdFunction(StdFunc func);

	Function*
	parseStdFunction(
		StdNamespace stdNamespace,
		const sl::StringRef& source
	);

	void
	addFunction(
		Function* function,
		const sl::StringRef& name,
		FunctionType* type
	);

	void
	addProperty(
		Property* prop,
		const sl::StringRef& name
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

template <typename T>
T*
FunctionMgr::createFunction(
	const sl::StringRef& name,
	FunctionType* type
) {
	T* function = new T;
	addFunction(function, name, type);
	return function;
}

template <typename T>
T*
FunctionMgr::createFunction(
	FunctionKind functionKind,
	FunctionType* type
) {
	T* function = createFunction<T>(sl::String(), type);
	function->m_functionKind = functionKind;
	return function;
}

template <typename T>
T*
FunctionMgr::createInternalFunction(
	const sl::StringRef& name,
	FunctionType* type
) {
	T* function = createFunction<T>(name, type);
	function->m_functionKind = FunctionKind_Internal;
	return function;
}

template <typename T>
T*
FunctionMgr::createProperty(const sl::StringRef& name) {
	T* prop = new T;
	addProperty(prop, name);
	return prop;
}

template <typename T>
T*
FunctionMgr::createInternalProperty(const sl::StringRef& name) {
	T* prop = createProperty<T>(name);
	prop->m_propertyKind = PropertyKind_Internal;
	return prop;
}

//..............................................................................

} // namespace ct
} // namespace jnc
