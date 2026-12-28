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

#include "jnc_ct_UnOp.h"
#include "jnc_ct_UnOp_Arithmetic.h"
#include "jnc_ct_UnOp_LogNot.h"
#include "jnc_ct_UnOp_Ptr.h"
#include "jnc_ct_UnOp_Inc.h"
#include "jnc_ct_BinOp.h"
#include "jnc_ct_BinOp_Arithmetic.h"
#include "jnc_ct_BinOp_Logic.h"
#include "jnc_ct_BinOp_Cmp.h"
#include "jnc_ct_BinOp_At.h"
#include "jnc_ct_BinOp_Idx.h"
#include "jnc_ct_BinOp_Match.h"
#include "jnc_ct_BinOp_Assign.h"
#include "jnc_ct_CastOp.h"
#include "jnc_ct_CastOp_Bool.h"
#include "jnc_ct_CastOp_Int.h"
#include "jnc_ct_CastOp_Fp.h"
#include "jnc_ct_CastOp_Variant.h"
#include "jnc_ct_CastOp_String.h"
#include "jnc_ct_CastOp_Array.h"
#include "jnc_ct_CastOp_Struct.h"
#include "jnc_ct_CastOp_DataPtr.h"
#include "jnc_ct_CastOp_ClassPtr.h"
#include "jnc_ct_CastOp_FunctionPtr.h"
#include "jnc_ct_CastOp_PropertyPtr.h"
#include "jnc_ct_DataPtrType.h"
#include "jnc_ct_ClassPtrType.h"
#include "jnc_ct_ClassType.h"
#include "jnc_ct_ArrayType.h"
#include "jnc_ct_StdFunction.h"
#include "jnc_ct_Property.h"
#include "jnc_ct_Closure.h"

namespace jnc {
namespace ct {

class Module;
class DynamicLibNamespace;
struct FunctionCompileContext;
struct DynamicLayoutStmt;

//..............................................................................

enum StdCast {
	StdCast_Copy,
	StdCast_PtrFromInt,
	StdCast_Int,
	StdCast_Fp,
	StdCast_FromVariant,
	StdCast__Count
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

enum OperatorDynamism {
	OperatorDynamism_Static = 0,
	OperatorDynamism_Dynamic,
};

//..............................................................................

class OperatorMgr {
	friend class Module;
	friend class Type;
	friend class VariableMgr;
	friend class FunctionMgr;
	friend class Parser;
	friend class Cast_FunctionPtr;

protected:
	typedef bool (OperatorMgr::*PrepareOperandFunc)(
		Value* opValue,
		uint_t opFlags
	);

protected:
	static PrepareOperandFunc m_prepareOperandTypeFuncTable[TypeKind__Count];
	static PrepareOperandFunc m_prepareOperandFuncTable[TypeKind__Count];
	static PrepareOperandFunc m_prepareOperandTypeFuncTable_dataRef[TypeKind__Count];
	static PrepareOperandFunc m_prepareOperandFuncTable_dataRef[TypeKind__Count];

protected:
	Module* m_module;

	// unary arithmetics

	UnOp_Plus m_unOp_Plus;
	UnOp_Minus m_unOp_Minus;
	UnOp_BwNot m_unOp_BwNot;
	UnOp_LogNot m_unOp_LogNot;

	// pointer operators

	UnOp_Addr m_unOp_Addr;
	UnOp_Indir m_unOp_Indir;
	UnOp_Ptr m_unOp_Ptr;

	// increment operators

	UnOp_Inc m_unOp_Inc;
	UnOp_Inc m_unOp_Dec;
	UnOp_PostInc m_unOp_PostInc;
	UnOp_PostInc m_unOp_PostDec;

	// binary arithmetics

	BinOp_Add m_binOp_Add;
	BinOp_Sub m_binOp_Sub;
	BinOp_Mul m_binOp_Mul;
	BinOp_Div m_binOp_Div;
	BinOp_Mod m_binOp_Mod;
	BinOp_Shl m_binOp_Shl;
	BinOp_Shr m_binOp_Shr;
	BinOp_BwAnd m_binOp_BwAnd;
	BinOp_BwXor m_binOp_BwXor;
	BinOp_BwOr m_binOp_BwOr;

	// special operators

	BinOp_At m_binOp_At;
	BinOp_Idx m_binOp_Idx;

	// binary logic operators

	BinOp_LogAnd m_binOp_LogAnd;
	BinOp_LogOr m_binOp_LogOr;

	// comparison operators

	BinOp_Eq m_binOp_Eq;
	BinOp_Ne m_binOp_Ne;
	BinOp_Lt m_binOp_Lt;
	BinOp_Le m_binOp_Le;
	BinOp_Gt m_binOp_Gt;
	BinOp_Ge m_binOp_Ge;
	BinOp_Match m_binOp_Match;
	BinOp_NotMatch m_binOp_NotMatch;

	// assignment operators

	BinOp_Assign m_binOp_Assign;
	BinOp_RefAssign m_binOp_RefAssign;
	BinOp_OpAssign m_binOp_AddAssign;
	BinOp_OpAssign m_binOp_SubAssign;
	BinOp_OpAssign m_binOp_MulAssign;
	BinOp_OpAssign m_binOp_DivAssign;
	BinOp_OpAssign m_binOp_ModAssign;
	BinOp_OpAssign m_binOp_ShlAssign;
	BinOp_OpAssign m_binOp_ShrAssign;
	BinOp_OpAssign m_binOp_AndAssign;
	BinOp_OpAssign m_binOp_XorAssign;
	BinOp_OpAssign m_binOp_OrAssign;
	BinOp_OpAssign m_binOp_AtAssign;

	// cast operators

	Cast_Default m_cast_Default;
	Cast_Typedef m_cast_Typedef;
	Cast_Void m_cast_Void;
	Cast_Copy m_cast_Copy;
	Cast_PtrFromInt m_cast_PtrFromInt;
	Cast_Bool m_cast_Bool;
	Cast_IntFromBool m_castIntFromBool;
	Cast_Int m_cast_Int;
	Cast_Fp m_cast_Fp;
	Cast_Variant m_cast_Variant;
	Cast_FromVariant m_cast_FromVariant;
	Cast_String m_cast_String;
	Cast_Array m_cast_Array;
	Cast_Enum m_cast_Enum;
	Cast_Struct m_cast_Struct;
	Cast_DataPtr m_cast_DataPtr;
	Cast_DataRef m_cast_DataRef;
	Cast_ClassPtr m_cast_ClassPtr;
	Cast_ClassRef m_cast_ClassRef;
	Cast_FunctionPtr m_cast_FunctionPtr;
	Cast_FunctionRef m_cast_FunctionRef;
	Cast_PropertyPtr m_cast_PropertyPtr;
	Cast_PropertyRef m_cast_PropertyRef;

	// tables

	UnaryOperator* m_unaryOperatorTable[UnOpKind__Count];
	BinaryOperator* m_binaryOperatorTable[BinOpKind__Count];
	CastOperator* m_castOperatorTable[TypeKind__Count];
	CastOperator* m_stdCastOperatorTable[StdCast__Count];

	// unsafe blocks

	intptr_t m_unsafeEnterCount;

public:
	OperatorMgr();

	Module*
	getModule() {
		return m_module;
	}

	void
	clear();

	void
	enterUnsafeRgn() {
		m_unsafeEnterCount++;
	}

	void
	leaveUnsafeRgn() {
		m_unsafeEnterCount--;
	}

	void
	resetUnsafeRgn() {
		m_unsafeEnterCount = 0;
	}

	bool
	isUnsafeRgn() {
		return m_unsafeEnterCount > 0;
	}

	void
	captureFunctionCompileContext(FunctionCompileContext* context);

	void
	restoreFunctionCompileContext(FunctionCompileContext* context);

	// ensure ptr/ref target layout, load ref, get property, enum->int, bool->int, array->ptr
	// all that unless specified otherwise with Flags

	bool
	prepareOperandType(
		const Value& opValue,
		Value* resultValue,
		uint_t opFlags = 0
	);

	bool
	prepareOperandType(
		Value* opValue,
		uint_t opFlags = 0
	) {
		return prepareOperandType(*opValue, opValue, opFlags);
	}

	bool
	prepareOperand(
		const Value& opValue,
		Value* resultValue,
		uint_t opFlags = 0
	);

	bool
	prepareOperand(
		Value* opValue,
		uint_t opFlags = 0
	) {
		return prepareOperand(*opValue, opValue, opFlags);
	}

	bool
	prepareDataPtr(
		const Value& value,
		Value* resultValue
	);

	bool
	prepareDataPtr(Value* value) {
		return prepareDataPtr(*value, value);
	}

	DataPtrType*
	prepareArrayRefType(DataPtrType* type)  {
		ASSERT(type->getTargetType()->getTypeKind() == TypeKind_Array);
		return ((ArrayType*)type->getTargetType())->getElementType()->getDataPtrType(TypeKind_DataPtr, type->getFlags() & PtrTypeFlag_All);
	}

	void
	prepareArrayRef(
		const Value& value,
		Value* resultValue
	);

	void
	prepareArrayRef(Value* value) {
		prepareArrayRef(*value, value);
	}

	void
	makeLeanDataPtr(
		const Value& value,
		Value* resultValue
	);

	void
	makeLeanDataPtr(Value* value) {
		makeLeanDataPtr(*value, value);
	}

	// unary operators

	bool
	unaryOperator(
		UnOpKind opKind,
		const Value& opValue,
		Value* resultValue = NULL
	);

	bool
	unaryOperator(
		UnOpKind opKind,
		Value* value
	) {
		return unaryOperator(opKind, *value, value);
	}

	// binary operators

	bool
	binaryOperator(
		BinOpKind opKind,
		const Value& opValue1,
		const Value& opValue2,
		Value* resultValue = NULL
	);

	bool
	logicalOrOperator(
		BasicBlock* opBlock1,
		BasicBlock* opBlock2,
		const Value& opValue1,
		const Value& opValue2,
		Value* resultValue = NULL
	);

	bool
	logicalAndOperator(
		BasicBlock* opBlock1,
		BasicBlock* opBlock2,
		const Value& opValue1,
		const Value& opValue2,
		Value* resultValue = NULL
	);

	bool
	binaryOperator(
		BinOpKind opKind,
		Value* value,
		const Value& opValue2
	) {
		return binaryOperator(opKind, *value, opValue2, value);
	}

	bool
	logicalOrOperator(
		BasicBlock* opBlock1,
		BasicBlock* opBlock2,
		Value* value,
		const Value& opValue2
	) {
		return logicalOrOperator(opBlock1, opBlock2, *value, opValue2, value);
	}

	bool
	logicalAndOperator(
		BasicBlock* opBlock1,
		BasicBlock* opBlock2,
		Value* value,
		const Value& opValue2
	) {
		return logicalAndOperator(opBlock1, opBlock2, *value, opValue2, value);
	}

	// conditional operator

	Type*
	getConditionalOperatorResultType(
		const Value& trueValue,
		const Value& falseValue
	);

	bool
	conditionalOperator(
		const Value& trueValue,
		const Value& falseValue,
		BasicBlock* thenBlock,
		BasicBlock* phiBlock,
		Value* resultValue = NULL
	);

	// cast operators

	void
	forceCast(
		const Value& value,
		Type* type,
		Value* resultValue
	);

	void
	forceCast(
		Value* value,
		Type* type
	) {
		forceCast(*value, type, value);
	}

	CastOperator*
	getStdCastOperator(StdCast castKind) {
		ASSERT((size_t)castKind < StdCast__Count);
		return m_stdCastOperatorTable[castKind];
	}

	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	);

	bool
	checkCastKind(
		const Value& opValue,
		Type* type
	);

	CastKind
	getArgCastKind(
		Closure* closure,
		FunctionType* functionType,
		FunctionArg* const* argArray,
		size_t argCount,
		bool isFunctionPtrCast = false
	);

	CastKind
	getArgCastKind(
		FunctionType* functionType,
		FunctionArg* const* argArray,
		size_t argCount,
		bool isFunctionPtrCast = false
	) {
		return getArgCastKind(NULL, functionType, argArray, argCount, isFunctionPtrCast);
	}

	CastKind
	getArgCastKind(
		FunctionType* functionType,
		const Value* argValueArray,
		size_t argCount,
		bool isFunctionPtrCast = false
	);

	CastKind
	getArgCastKind(
		FunctionType* functionType,
		const sl::ConstBoxList<Value>& argValueList,
		bool isFunctionPtrCast = false
	);

	CastKind
	getFunctionPtrCastKind(
		FunctionType* srcType,
		FunctionType* dstType
	);

	CastKind
	getPropertyPtrCastKind(
		PropertyType* srcType,
		PropertyType* dstType
	);

	bool
	castOperator(
		OperatorDynamism dynamism,
		const Value& opValue,
		Type* type,
		Value* resultValue = NULL
	);

	bool
	castOperator(
		OperatorDynamism dynamism,
		Value* value,
		Type* type
	) {
		return castOperator(dynamism, *value, type, value);
	}

	bool
	castOperator(
		OperatorDynamism dynamism,
		const Value& opValue,
		TypeKind typeKind,
		Value* resultValue = NULL
	);

	bool
	castOperator(
		OperatorDynamism dynamism,
		Value* value,
		TypeKind typeKind
	) {
		return castOperator(dynamism, *value, typeKind, value);
	}

	bool
	castOperator(
		const Value& opValue,
		Type* type,
		Value* resultValue = NULL
	) {
		return castOperator(OperatorDynamism_Static, opValue, type, resultValue);
	}

	bool
	castOperator(
		Value* value,
		Type* type
	) {
		return castOperator(OperatorDynamism_Static, *value, type, value);
	}

	bool
	castOperator(
		const Value& opValue,
		TypeKind typeKind,
		Value* resultValue = NULL
	) {
		return castOperator(OperatorDynamism_Static, opValue, typeKind, resultValue);
	}

	bool
	castOperator(
		Value* value,
		TypeKind typeKind
	) {
		return castOperator(OperatorDynamism_Static, *value, typeKind, value);
	}

	bool
	castErrorCodeValue(
		const Value& opValue,
		Type* type,
		Value* resultValue = NULL
	);

	bool
	castErrorCodeValue(
		Value* value,
		Type* type
	) {
		return castErrorCodeValue(*value, type, value);
	}

	void
	swapByteOrder(
		const Value& opValue,
		Value* resultValue
	);

	void
	swapByteOrder(Value* value) {
		swapByteOrder(*value, value);
	}

	// sizeof

	bool
	sizeofOperator(
		OperatorDynamism dynamism,
		const Value& opValue,
		Value* resultValue = NULL
	);

	bool
	sizeofOperator(
		OperatorDynamism dynamism,
		Value* value
	) {
		return sizeofOperator(dynamism, *value, value);
	}

	bool
	sizeofOperator(
		const Value& opValue,
		Value* resultValue = NULL
	) {
		return sizeofOperator(OperatorDynamism_Static, opValue, resultValue);
	}

	bool
	sizeofOperator(Value* value) {
		return sizeofOperator(OperatorDynamism_Static, *value, value);
	}

	// countof

	bool
	countofOperator(
		OperatorDynamism dynamism,
		const Value& opValue,
		Value* resultValue = NULL
	);

	bool
	countofOperator(
		OperatorDynamism dynamism,
		Value* value
	) {
		return countofOperator(dynamism, *value, value);
	}

	bool
	countofOperator(
		const Value& opValue,
		Value* resultValue = NULL
	) {
		return countofOperator(OperatorDynamism_Static, opValue, resultValue);
	}

	bool
	countofOperator(Value* value) {
		return countofOperator(OperatorDynamism_Static, *value, value);
	}

	// typeof

	bool
	typeofOperator(
		OperatorDynamism dynamism,
		const Value& opValue,
		Value* resultValue = NULL
	);

	bool
	typeofOperator(
		OperatorDynamism dynamism,
		Value* value
	) {
		return typeofOperator(dynamism, *value, value);
	}

	bool
	typeofOperator(
		const Value& opValue,
		Value* resultValue = NULL
	) {
		return typeofOperator(OperatorDynamism_Static, opValue, resultValue);
	}

	bool
	typeofOperator(Value* value) {
		return typeofOperator(OperatorDynamism_Static, *value, value);
	}

	// declof

	bool
	declofOperator(
		const Value& opValue,
		Value* resultValue = NULL
	);

	bool
	declofOperator(Value* value) {
		return declofOperator(*value, value);
	}

	// offsetof

	bool
	offsetofOperator(
		OperatorDynamism dynamism,
		const Value& value,
		Value* resultValue
	);

	bool
	offsetofOperator(
		OperatorDynamism dynamism,
		Value* value
	) {
		return offsetofOperator(dynamism, *value, value);
	}

	bool
	offsetofOperator(
		const Value& value,
		Value* resultValue
	) {
		return offsetofOperator(OperatorDynamism_Static, value, resultValue);
	}

	bool
	offsetofOperator(Value* value) {
		return offsetofOperator(OperatorDynamism_Static, *value, value);
	}

	// async/await

	bool
	awaitOperator(
		const Value& value,
		Value* resultValue = NULL
	);

	bool
	awaitOperator(Value* value) {
		return awaitOperator(*value, value);
	}

	// memory block ops

	void
	zeroInitialize(const Value& value);

	bool
	memSet(
		const Value& value,
		char c,
		size_t size,
		bool isVolatile = false
	);

	bool
	memCpy(
		StdFunc stdFunc,
		const Value& dstValue,
		const Value& srcValue,
		size_t size,
		bool isVolatile = false
	);

	bool
	memCpy(
		const Value& dstValue,
		const Value& srcValue,
		size_t size,
		bool isVolatile = false
	) {
		return memCpy(StdFunc_LlvmMemcpy, dstValue, srcValue, size, isVolatile);
	}

	bool
	memMove(
		const Value& dstValue,
		const Value& srcValue,
		size_t size,
		bool isVolatile = false
	) {
		return memCpy(StdFunc_LlvmMemmove, dstValue, srcValue, size, isVolatile);
	}

	bool
	construct(
		const Value& opValue,
		sl::BoxList<Value>* argValueList = NULL
	);

	bool
	initialize(
		const Value& value,
		sl::List<Token>* constructorTokenList,
		sl::List<Token>* initializerTokenList
	);

	bool
	parseReactiveInitializer(
		const Value& value,
		sl::List<Token>* tokenList
	);

	bool
	parseFunctionArgDefaultValue(
		ModuleItemDecl* decl,
		const sl::List<Token>& tokenList,
		Value* resultValue
	);

	bool
	parseFunctionArgDefaultValue(
		ModuleItemDecl* decl,
		const Value& thisValue,
		const sl::List<Token>& tokenList,
		Value* resultValue
	);

	bool
	parseFunctionArgDefaultValue(
		ModuleItemDecl* decl,
		Closure* closure,
		const sl::List<Token>& tokenList,
		Value* resultValue
	) {
		return closure && closure->isMemberClosure() ?
			parseFunctionArgDefaultValue(decl, closure->getThisArgValue(), tokenList, resultValue) :
			parseFunctionArgDefaultValue(decl, Value(), tokenList, resultValue);
	}

	bool
	parseExpression(
		sl::List<Token>* expressionTokenList,
		Value* resultValue
	);

	bool
	parseConstIntegerExpression(
		sl::List<Token>* expressionTokenList,
		int64_t* integer
	);

	size_t
	getAutoSizeArrayElementCount(
		ArrayType* arrayType,
		const sl::List<Token>& initializer
	);

	size_t
	getAutoSizeArrayElementCount_literal(const sl::List<Token>& initializer);

	size_t
	getAutoSizeArrayElementCount_curly(
		ArrayType* arrayType,
		const sl::List<Token>& initializer
	);

	size_t
	getAutoSizeArrayElementCount_curly(
		ArrayType* arrayType,
		const lex::LineColOffset& pos,
		const sl::StringRef& initializer
	);

	bool
	gcHeapAllocate(
		Type* type,
		const Value& rawElementCountValue,
		Value* resultValue
	);

	bool
	gcHeapAllocate(
		Type* type,
		Value* resultValue
	) {
		return gcHeapAllocate(type, Value(), resultValue);
	}

	bool
	newOperator(
		Type* type,
		const Value& elementCountValue,
		sl::BoxList<Value>* argValueList,
		Value* resultValue
	);

	bool
	newOperator(
		Type* type,
		Value* resultValue
	) {
		return newOperator(type, Value(), NULL, resultValue);
	}

	bool
	newOperator(
		Type* type,
		const Value& elementCountValue,
		Value* resultValue
	) {
		return newOperator(type, elementCountValue, NULL, resultValue);
	}

	bool
	newOperator(
		Type* type,
		sl::BoxList<Value>* argValueList,
		Value* resultValue
	) {
		return newOperator(type, Value(), argValueList, resultValue);
	}

	const void*
	createThinDataPtrToConst(const Value& value);

	DataPtr
	createDataPtrToConst(const Value& value);

	DataPtr
	createDataPtrToLiteral(const sl::StringRef& string);

	// member operators

	bool
	createMemberClosure(Value* value);

	void
	createMemberClosure(
		Value* value,
		const Value& thisValue
	) {
		value->createClosure()->insertThisArgValue(thisValue);
	}

	bool
	getPropertyThisValue( // reactor properties belong to the reactor itself
		Property* prop,
		Value* thisValue
	);


	Type*
	getThisValueType();

	bool
	getThisValue(Value* value);

	Namespace*
	getValueNamespace(const Value& opValue);

	bool
	memberOperator(
		const Value& opValue,
		size_t index,
		Value* resultValue
	);

	bool
	memberOperator(
		Value* value,
		size_t index
	) {
		return memberOperator(*value, index, value);
	}

	bool
	memberOperator(
		const Value& opValue,
		const sl::StringRef& name,
		Value* resultValue
	);

	bool
	memberOperator(
		Value* value,
		const sl::StringRef& name
	) {
		return memberOperator(*value, name, value);
	}

	bool
	baseTypeOperator(
		const Value& opValue,
		size_t baseTypeIdx,
		Value* resultValue
	);

	bool
	baseTypeOperator(
		Value* value,
		size_t baseTypeIdx
	) {
		return baseTypeOperator(*value, baseTypeIdx, value);
	}

	// call operators

#if (_JNC_DEBUG)
	void
	callTraceFunction(
		const sl::StringRef& functionName,
		const sl::StringRef& string
	);

	void
	traceBlock(BasicBlock* block);
#endif

	const FunctionTypeOverload*
	getValueFunctionTypeOverload(
		const Value& opValue,
		size_t* baseArgumentIdx,
		FunctionTypeOverload* typeOverloadBuffer
	);

	bool
	callOperator(
		const Value& opValue,
		sl::BoxList<Value>* argValueList,
		Value* resultValue = NULL
	);

	bool
	callOperator(
		Value* value,
		sl::BoxList<Value>* argValueList
	) {
		return callOperator(*value, argValueList, value);
	}

	bool
	callOperator(
		const Value& opValue,
		Value* resultValue = NULL
	) {
		sl::BoxList<Value> argValueList;
		return callOperator(opValue, &argValueList, resultValue);
	}

	bool
	callOperator(
		const Value& opValue,
		const Value& argValue,
		Value* resultValue = NULL
	) {
		sl::BoxList<Value> argValueList;
		argValueList.insertTail(argValue);
		return callOperator(opValue, &argValueList, resultValue);
	}

	bool
	callOperator(
		const Value& opValue,
		const Value& argValue1,
		const Value& argValue2,
		Value* resultValue = NULL
	) {
		sl::BoxList<Value> argValueList;
		argValueList.insertTail(argValue1);
		argValueList.insertTail(argValue2);
		return callOperator(opValue, &argValueList, resultValue);
	}

	bool
	callOperator(
		const Value& opValue,
		const Value& argValue1,
		const Value& argValue2,
		const Value& argValue3,
		Value* resultValue = NULL
	) {
		sl::BoxList<Value> argValueList;
		argValueList.insertTail(argValue1);
		argValueList.insertTail(argValue2);
		argValueList.insertTail(argValue3);
		return callOperator(opValue, &argValueList, resultValue);
	}

	bool
	callOperator(
		const Value& opValue,
		const Value& argValue1,
		const Value& argValue2,
		const Value& argValue3,
		const Value& argValue4,
		Value* resultValue = NULL
	) {
		sl::BoxList<Value> argValueList;
		argValueList.insertTail(argValue1);
		argValueList.insertTail(argValue2);
		argValueList.insertTail(argValue3);
		argValueList.insertTail(argValue4);
		return callOperator(opValue, &argValueList, resultValue);
	}

	void
	gcSafePoint();

	// closes groups down to the given group level of a dylayout; checks the result
	// (and throws on an error) unless it's closing on a throw

	bool
	closeDynamicGroups(
		DynamicLayoutStmt* stmt,
		size_t level,
		bool isThrow
	);

	bool
	setError(const Value& error);

	// closure operators

	bool
	closureOperator(
		const Value& opValue,
		sl::BoxList<Value>* argValueList,
		Value* resultValue
	);

	bool
	closureOperator(
		Value* value,
		sl::BoxList<Value>* argValueList
	) {
		return closureOperator(*value, argValueList, value);
	}

	bool
	closureOperator(
		const Value& opValue,
		const Value& argValue,
		Value* resultValue
	) {
		sl::BoxList<Value> argValueList;
		argValueList.insertTail(argValue);
		return closureOperator(opValue, &argValueList, resultValue);
	}

	// template operators

	bool
	templateInstantiateOperator(
		const Value& opValue,
		const sl::ArrayRef<Type*>& argArray,
		Value* resultValue
	);

	bool
	templateInstantiateOperator(
		Value* value,
		const sl::ArrayRef<Type*>& argArray
	) {
		return templateInstantiateOperator(*value, argArray, value);
	}

	// property

	bool
	prepareProperty(
		const Value& opValue,
		Value* resultValue
	);

	// property getter

	bool
	getPropertyGetter(
		const Value& opValue,
		Value* resultValue
	);

	bool
	getPropertyGetter(Value* value) {
		return getPropertyGetter(*value, value);
	}

	// property setter

	bool
	getPropertySetter(
		const Value& opValue,
		const Value& argValue,
		Value* resultValue
	);

	bool
	getPropertySetter(
		Value* value,
		const Value& argValue
	) {
		return getPropertySetter(*value, argValue, value);
	}

	bool
	getPropertySetter(
		const Value& opValue,
		Value* resultValue
	) {
		return getPropertySetter(opValue, Value(), resultValue);
	}

	bool
	getPropertySetter(Value* value) {
		return getPropertySetter(*value, Value(), value);
	}

	// property binder

	bool
	getPropertyBinder(
		const Value& opValue,
		Value* resultValue
	);

	bool
	getPropertyBinder(Value* value) {
		return getPropertyBinder(*value, value);
	}

	// autoget & onchanged

	Type*
	getPropertyAutoGetValueType(const Value& opValue);

	bool
	getPropertyAutoGetValueType(
		const Value& opValue,
		Value* resultValue
	);

	bool
	getPropertyAutoGetValueType(Value* value) {
		return getPropertyAutoGetValueType(*value, value);
	}

	bool
	getPropertyAutoGetValue(
		const Value& opValue,
		Value* resultValue
	);

	bool
	getPropertyAutoGetValue(Value* value) {
		return getPropertyAutoGetValue(*value, value);
	}

	Type*
	getPropertyOnChangedType(const Value& opValue);

	bool
	getPropertyOnChangedType(
		const Value& opValue,
		Value* resultValue
	);

	bool
	getPropertyOnChangedType(Value* value) {
		return getPropertyOnChangedType(*value, value);
	}

	bool
	getPropertyOnChanged(
		const Value& opValue,
		Value* resultValue
	);

	bool
	getPropertyOnChanged(Value* value) {
		return getPropertyOnChanged(*value, value);
	}

	bool
	addReactorBinding(const Value& opValue);

	// misc property functions

	bool
	getProperty(Value* value) {
		return getProperty(*value, value);
	}

	bool
	getProperty(
		const Value& opValue,
		Value* resultValue
	);

	bool
	setProperty(
		const Value& opValue,
		const Value& srcValue
	);

	bool
	getPropertyThinPtr(
		Property* prop,
		Closure* closure,
		PropertyPtrType* ptrType,
		Value* resultValue
	);

	bool
	getPropertyVtable(
		Property* prop,
		PropertyType* type, // folded
		Closure* closure,
		Value* resultValue
	);

	bool
	getPropertyVtable(
		const Value& opValue,
		Value* resultValue
	);

	// load & store operators

	bool
	loadDataRef(
		const Value& opValue,
		Value* resultValue
	);

	bool
	loadDataRef(Value* value) {
		return loadDataRef(*value, value);
	}

	bool
	storeDataRef(
		const Value& dstValue,
		const Value& srcValue
	);

	// bit fields

	Type*
	getBitFieldUnitType(Type* baseType);

	bool
	extractBitField(
		const Value& value,
		Type* type,
		uint_t bitOffset,
		uint_t bitCount,
		Value* resultValue
	);

	bool
	extractBitField(
		const Value& value,
		Type* type,
		const Value& bitOffsetValue,
		uint_t bitCount,
		Value* resultValue
	);

	bool
	mergeBitField(
		const Value& value,
		const Value& shadowValue,
		Type* type,
		uint_t bitOffset,
		uint_t bitCount,
		Value* resultValue
	);

	// fields

	// viaNamespace: the namespace the field is accessed through (the overloads without coord use the current one)

	bool
	getField(
		const Value& opValue,
		Type* type,
		Field* field,
		MemberCoord* coord, // can be NULL
		Namespace* viaNamespace,
		Value* resultValue
	);

	bool
	getField(
		const Value& opValue,
		Field* field,
		MemberCoord* coord,
		Namespace* viaNamespace,
		Value* resultValue
	);

	bool
	getField(
		const Value& opValue,
		Type* type,
		Field* field,
		Value* resultValue
	);

	bool
	getField(
		const Value& opValue,
		Field* field,
		Value* resultValue
	);

	bool
	getField(
		Value* value,
		Type* type,
		Field* field
	) {
		return getField(*value, type, field, value);
	}

	bool
	getField(
		Value* value,
		Field* field
	) {
		return getField(*value, field, value);
	}

	bool
	getPromiseField(
		const Value& promiseValue,
		const sl::String& name,
		Value* resultValue
	);

	// impl

	bool
	getFieldPtrImpl(
		const Value& opValue,
		Type* containerType,
		MemberCoord* coord,
		Type* resultType,
		Value* resultValue
	);

	bool
	getStructField(
		const Value& opValue,
		DerivableType* containerType,
		Field* field,
		MemberCoord* coord,
		Namespace* viaNamespace,
		Value* resultValue
	);

	bool
	getBitArrayProperty(
		const Value& opValue, // the first unit
		Type* type,
		const Value& bitOffsetValue,
		uint_t bitCount,
		const Value& elementCountValue,
		Value* resultValue
	);

	bool
	getBitArrayProperty(
		const Value& opValue,
		Field* field,
		Value* resultValue
	);

	bool
	getUnionField(
		const Value& opValue,
		Field* field,
		Namespace* viaNamespace,
		Value* resultValue
	);

	bool
	getClassField(
		const Value& opValue,
		ClassType* classType,
		Field* field,
		MemberCoord* coord,
		Namespace* viaNamespace,
		Value* resultValue
	);

	bool
	getClassField(
		const Value& opValue,
		ClassType* classType,
		Field* field,
		Value* resultValue
	);

	bool
	getPropertyField(
		const Value& opValue,
		ModuleItem* member,
		Value* resultValue
	);

	// misc

	bool
	getVirtualMethod(
		Function* function,
		FunctionType* type, // folded
		Closure* closure,
		Value* resultValue
	);

	bool
	getVirtualProperty(
		Property* prop,
		PropertyType* type, // folded
		Closure* closure,
		Value* resultValue
	);

	bool
	getRegexGroup(
		size_t index,
		Value* resultValue
	);

	// closures

	bool
	createClosureObject(
		const Value& opValue, // thin function or property ptr with closure
		Type* thunkType, // function or property type
		bool isWeak,
		Value* resultValue
	);

	bool
	createDataClosureObject(
		const Value& opValue, // data ptr
		PropertyType* thunkType, // function or property type
		Value* resultValue
	);

	// pointer checks

	void
	checkPtr(
		StdFunc stdCheckFunction,
		StdFunc stdTryCheckFunction,
		const Value* argValueArray,
		size_t argCount
	);

	bool
	checkDataPtrRange(const Value& value);

	void
	checkNullPtr(const Value& value);

	// access check

	bool
	checkAccess(
		ModuleItemDecl* decl,
		Namespace* viaNamespace
	);

	// dual types never enter values: fold a declared type as seen from the current context
	// (objectType is NULL when there is no object, e.g., globals and statics)

	AccessKind
	getMemberAccessKind(
		ModuleItemDecl* decl,
		Namespace* viaNamespace
	);

	static
	ConstKind
	getMemberConstKind(Type* objectType); // no object (globals, statics) or an rvalue object -> none

	template <typename T>
	T*
	getFoldedTypeIfDual( // a member's type as seen through the object (if any)
		T* type,
		Type* objectType,
		ModuleItemDecl* decl,
		Namespace* viaNamespace
	);

	const FunctionTypeOverload*
	getFoldedFunctionTypeOverloadIfDual( // must be laid out (all FunctionOverload values are)
		const FunctionTypeOverload& typeOverload,
		Type* objectType,
		ModuleItemDecl* decl,
		Namespace* viaNamespace,
		FunctionTypeOverload* typeOverloadBuffer
	);

protected:
	Type*
	foldDualType(Type* type); // inside a function body: as seen by an insider through 'this'

	Type*
	foldDualType(
		Type* type,
		Type* objectType,
		ModuleItemDecl* decl,
		Namespace* viaNamespace
	);

	const FunctionTypeOverload*
	foldDualFunctionTypeOverload(
		const FunctionTypeOverload& typeOverload,
		Type* objectType,
		ModuleItemDecl* decl,
		Namespace* viaNamespace,
		FunctionTypeOverload* typeOverloadBuffer
	);

protected:
	// operand pre-processing

	bool
	prepareOperand_nop(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_typedef(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_import(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_dataPtr(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperandType_dataRef_derivable(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperandType_dataRef_variant(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperandType_dataRef_string(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperandType_dataRef_array(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperandType_dataRef_default(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperandType_dataRef(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_dataRef_derivable(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_dataRef_variant(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_dataRef_string(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_dataRef_array(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_dataRef_default(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_dataRef(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_classPtr(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_classRef(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_functionRef(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperandType_propertyRef(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_propertyRef(
		Value* value,
		uint_t opFlags
	);

	bool
	prepareOperand_enum(
		Value* value,
		uint_t opFlags
	);

	// overloaded operators

	DerivableType*
	getOverloadedOperatorCandidateType(const Value& opValue);

	OverloadableFunction
	getOverloadedUnaryOperator(
		UnOpKind opKind,
		const Value& opValue
	) {
		DerivableType* type = getOverloadedOperatorCandidateType(opValue);
		return type ? type->getUnaryOperator(opKind) : OverloadableFunction();
	}

	OverloadableFunction
	getOverloadedBinaryOperator(
		BinOpKind opKind,
		const Value& opValue
	) {
		DerivableType* type = getOverloadedOperatorCandidateType(opValue);
		return type ? type->getBinaryOperator(opKind) : OverloadableFunction();
	}

	OverloadableFunction
	getOverloadedCallOperator(const Value& opValue) {
		DerivableType* type = getOverloadedOperatorCandidateType(opValue);
		return type ? type->getCallOperator() : OverloadableFunction();
	}

	// member operators

	bool
	getNamespaceMember(
		Namespace* nspace,
		const sl::StringRef& name,
		size_t baseFieldOffset,
		Value* resultValue
	);

	bool
	getNamedTypeMember(
		const Value& opValue,
		NamedType* namedType,
		const sl::StringRef& name,
		Value* resultValue
	);

	bool
	getEnumTypeMember(
		const Value& opValue,
		EnumType* enumType,
		const sl::StringRef& name,
		Value* resultValue
	);

	bool
	getVariantMember(
		const Value& opValue,
		size_t index,
		Value* resultValue
	);

	bool
	getVariantMember(
		const Value& opValue,
		const sl::StringRef& name,
		Value* resultValue
	);

	bool
	getStringMember(
		const Value& opValue,
		const sl::StringRef& name,
		Value* resultValue
	);

	bool
	getLibraryMember(
		DynamicLibNamespace* library,
		Closure* closure,
		const sl::StringRef& name,
		Value* resultValue
	);

	bool
	getClassVtable(
		const Value& opValue,
		ClassType* classType,
		Value* resultValue
	);

	bool
	callImpl(
		const Value& pfnValue,
		sl::BoxList<Value>* argValueList,
		Value* resultValue
	);

	bool
	callClosureFunctionPtr(
		const Value& opValue,
		sl::BoxList<Value>* argValueList,
		Value* resultValue
	);

	Function*
	findCastOperator(
		const Value& opValue,
		Type* type,
		CastKind* castKind
	);

	bool
	castArgValueList(
		FunctionType* functionType,
		Closure* closure,
		sl::BoxList<Value>* argValueList
	);

	Type*
	getCdeclVarArgType(Type* type);

	bool
	callOperatorVararg(
		Function* operatorVararg,
		DerivableType* type,
		const Value& value,
		Value* resultValue
	);

	bool
	callOperatorVararg(
		Function* operatorVararg,
		DerivableType* type,
		Value* value
	) {
		return callOperatorVararg(operatorVararg, type, *value, value);
	}

	bool
	dynamicCastDataPtr(
		const Value& opValue,
		DataPtrType* type,
		Value* resultValue
	);

	bool
	dynamicCastClassPtr(
		const Value& opValue,
		ClassPtrType* type,
		Value* resultValue
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
bool
OperatorMgr::checkCastKind(
	const Value& opValue,
	Type* type
) {
	CastKind castKind = getCastKind(opValue, type);
	if (castKind <= CastKind_Explicit) {
		setCastError(opValue, type, castKind);
		return false;
	}

	return true;
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
ConstKind
OperatorMgr::getMemberConstKind(Type* objectType) {
	return objectType && (objectType->getTypeKindFlags() & (TypeKindFlag_DataPtr | TypeKindFlag_ClassPtr)) ?
		getConstKindFromFlags(objectType->getFlags()) :
		ConstKind_None;
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

template <typename T>
T*
OperatorMgr::getFoldedTypeIfDual(
	T* type,
	Type* objectType,
	ModuleItemDecl* decl,
	Namespace* viaNamespace
) {
	return (type->getFlags() & TypeFlag_Dual) ? (T*)foldDualType(type, objectType, decl, viaNamespace) : type;
}

inline
const FunctionTypeOverload*
OperatorMgr::getFoldedFunctionTypeOverloadIfDual(
	const FunctionTypeOverload& typeOverload,
	Type* objectType,
	ModuleItemDecl* decl,
	Namespace* viaNamespace,
	FunctionTypeOverload* typeOverloadBuffer
) {
	ASSERT(typeOverload.getLayoutState() == LayoutState_Ready); // the dual flags are collected on layout
	return (typeOverload.getFlags() & TypeFlag_Dual) ?
		foldDualFunctionTypeOverload(typeOverload, objectType, decl, viaNamespace, typeOverloadBuffer) :
		&typeOverload;
}

//..............................................................................

} // namespace ct
} // namespace jnc
