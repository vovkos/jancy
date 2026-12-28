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
#include "jnc_ct_CastOp_FunctionPtr.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_MulticastClassType.h"
#include "jnc_ct_ClosureClassType.h"
#include "jnc_rt_Runtime.h"

namespace jnc {
namespace ct {

//..............................................................................

static
inline
bool
areCompatibleArgTypes(
	FunctionType* opType,
	FunctionType* type
) {
	if (opType->getArgSignature() == type->getArgSignature())
		return true;

	if ((opType->getCallConv()->getFlags() & CallConvFlag_Stdcall) ||
		opType->getArgArray().getCount() > type->getArgArray().getCount()
	)
		return false;

	size_t count = opType->getArgArray().getCount();
	for (size_t i = 0; i < count; i++)
		if (!opType->getArgArray()[i]->getType()->isEqual(type->getArgArray()[i]->getType()))
			return false;

	return true;
}

static
inline
bool
areCompatibleReturnTypes(
	Type* opType,
	Type* type
) {
	return
		opType->isEqual(type) ||
		!(opType->getFlags() & TypeFlag_StructRet) &&
		type->getTypeKind() == TypeKind_Void;
}

static
inline
bool
areCompatibleFunctionTypes(
	FunctionType* opType,
	FunctionType* type
) {
	return
		opType->isEqual(type) ||
		opType->getCallConv()->getCallConvKind() == type->getCallConv()->getCallConvKind() &&
		areCompatibleArgTypes(opType, type) &&
		areCompatibleReturnTypes(opType->getReturnType(), type->getReturnType());
}

//..............................................................................

CastKind
Cast_FunctionPtr_FromOverload::getCastKind(
	const Value& opValue,
	Type* type
) {
	ASSERT(opValue.getValueKind() == ValueKind_FunctionOverload);
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	Value functionValue;
	bool result = chooseOverload(opValue, (FunctionPtrType*)type, &functionValue);
	return result ? m_module->m_operatorMgr.getCastKind(functionValue, type) : CastKind_None;
}

bool
Cast_FunctionPtr_FromOverload::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getValueKind() == ValueKind_FunctionOverload);
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	Value functionValue;
	return
		chooseOverload(opValue, (FunctionPtrType*)type, &functionValue) &&
		m_module->m_operatorMgr.checkAccess(functionValue.getFunction(), opValue.getViaNamespace()) &&
		m_module->m_operatorMgr.castOperator(functionValue, type, resultValue);
}

bool
Cast_FunctionPtr_FromOverload::chooseOverload(
	const Value& opValue,
	FunctionPtrType* type,
	Value* functionValue
) {
	FunctionOverload* functionOverload = opValue.getFunctionOverload();
	Closure* closure = opValue.getClosure();
	FunctionTypeOverload typeOverloadBuffer;
	const FunctionTypeOverload* typeOverload = m_module->m_operatorMgr.getFoldedFunctionTypeOverloadIfDual(
		functionOverload->getTypeOverload(),
		closure && closure->isMemberClosure() ? closure->getThisArgValue().getType() : NULL,
		functionOverload,
		opValue.getViaNamespace(),
		&typeOverloadBuffer
	);

	size_t i = typeOverload->chooseOverload(closure, type->getTargetType()->getArgArray());
	if (i == -1)
		return false;

	functionValue->setFunction(functionOverload->getOverload(i), typeOverload->getOverload(i));
	functionValue->setClosure(closure);
	return true;
}

//..............................................................................

CastKind
Cast_FunctionPtr_FromMulticast::getCastKind(
	const Value& opValue,
	Type* type
) {
	ASSERT(isClassPtrType(opValue.getType(), ClassTypeKind_Multicast));
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	if (opValue.getType()->getFlags() & PtrTypeFlag_Event)
		return CastKind_None;

	MulticastClassType* mcType = (MulticastClassType*)((ClassPtrType*)opValue.getType())->getTargetType();
	return m_module->m_operatorMgr.getCastKind(mcType->getTargetType(), type);
}

bool
Cast_FunctionPtr_FromMulticast::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(isClassPtrType(opValue.getType(), ClassTypeKind_Multicast));
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	Value callValue;

	return
		m_module->m_operatorMgr.memberOperator(opValue, "call", &callValue) &&
		m_module->m_operatorMgr.castOperator(callValue, type, resultValue);
}

//..............................................................................

CastKind
Cast_FunctionPtr_FromDataPtr::getCastKind(
	const Value& opValue,
	Type* type
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_DataPtr);
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	FunctionPtrType* dstType = (FunctionPtrType*)type;
	DataPtrType* srcType = (DataPtrType*)opValue.getType();

	return
		srcType->getPtrKind() != DataPtrKind_Thin ? CastKind_None :
		dstType->getPtrKind() != FunctionPtrKind_Thin ? CastKind_None :
		dstType->getTargetType()->getTypeKind() == TypeKind_Void ? CastKind_ImplicitCrossFamily :
		CastKind_Explicit;
}

bool
Cast_FunctionPtr_FromDataPtr::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_DataPtr);
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	FunctionPtrType* dstType = (FunctionPtrType*)type;
	DataPtrType* srcType = (DataPtrType*)opValue.getType();

	if (srcType->getPtrKind() != DataPtrKind_Thin ||
		dstType->getPtrKind() != FunctionPtrKind_Thin) {
		setCastError(opValue, type);
		return false;
	}

	if (!m_module->m_operatorMgr.isUnsafeRgn()) {
		setUnsafeCastError(srcType, dstType);
		return false;
	}

	m_module->m_llvmIrBuilder.createBitCast(opValue, type, resultValue);
	return true;
}

//..............................................................................

CastKind
Cast_FunctionPtr_Base::getCastKind(
	const Value& opValue,
	Type* type
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_FunctionPtr);
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	FunctionPtrType* srcPtrType = (FunctionPtrType*)opValue.getClosureAwareType();
	if (!srcPtrType)
		return CastKind_None;

	FunctionType* dstType = ((FunctionPtrType*)type)->getTargetType();
	FunctionType* srcType = srcPtrType->getTargetType();
	CastKind castKind = m_module->m_operatorMgr.getFunctionPtrCastKind(srcType, dstType);
	if (castKind != CastKind_None)
		return castKind;

	// second attempt -- use non-closure-aware type

	srcType = ((FunctionPtrType*)opValue.getType())->getTargetType();
	return m_module->m_operatorMgr.getFunctionPtrCastKind(srcType, dstType);
}

//..............................................................................

bool
Cast_FunctionPtr_FromFat::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_FunctionPtr);
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	FunctionPtrType* srcPtrType = (FunctionPtrType*)opValue.getType();
	FunctionPtrType* dstPtrType = (FunctionPtrType*)type;
	FunctionType* srcFunctionType = srcPtrType->getTargetType();

	// no-op: all fat pointers share the llvm type, and extra args are ignored by the callee

	Closure* closure = opValue.getClosure();
	if (!closure &&
		srcPtrType->getPtrKind() == dstPtrType->getPtrKind() &&
		areCompatibleFunctionTypes(srcFunctionType, dstPtrType->getTargetType())
	) {
		resultValue->overrideType(opValue, type);
		return true;
	}

	FunctionPtrType* thinPtrType = srcFunctionType->getStdObjectMemberMethodType()->getFunctionPtrType(FunctionPtrKind_Thin);

	Value pfnValue;
	Value closureValue;
	m_module->m_llvmIrBuilder.createExtractValue(opValue, 0, NULL, &pfnValue);
	m_module->m_llvmIrBuilder.createBitCast(pfnValue, thinPtrType, &pfnValue);
	m_module->m_llvmIrBuilder.createExtractValue(opValue, 1, m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr), &closureValue);

	if (closure)
		pfnValue.setClosure(closure);
	else
		closure = pfnValue.createClosure();

	closure->insertThisArgValue(closureValue);
	return m_module->m_operatorMgr.castOperator(pfnValue, type, resultValue);
}

//..............................................................................

bool
Cast_FunctionPtr_Weak2Normal::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_FunctionPtr);
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr && ((FunctionPtrType*)type)->getPtrKind() == FunctionPtrKind_Normal);

	BasicBlock* initialBlock = m_module->m_controlFlowMgr.getCurrentBlock();
	BasicBlock* strengthenBlock = m_module->m_controlFlowMgr.createBlock("strengthen");
	BasicBlock* aliveBlock = m_module->m_controlFlowMgr.createBlock("alive");
	BasicBlock* deadBlock = m_module->m_controlFlowMgr.createBlock("dead");
	BasicBlock* phiBlock = m_module->m_controlFlowMgr.createBlock("phi");

	Type* closureType = m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr);
	Value nullClosureValue = closureType->getZeroValue();

	Value closureValue;
	m_module->m_llvmIrBuilder.createExtractValue(opValue, 1, closureType, &closureValue);

	Value cmpValue;
	m_module->m_operatorMgr.binaryOperator(BinOpKind_Ne, closureValue, nullClosureValue, &cmpValue);
	m_module->m_controlFlowMgr.conditionalJump(cmpValue, strengthenBlock, phiBlock);

	Function* strengthenFunction = m_module->m_functionMgr.getStdFunction(StdFunc_StrengthenClassPtr);

	Value strengthenedClosureValue;
	m_module->m_llvmIrBuilder.createCall(
		strengthenFunction,
		strengthenFunction->getType(),
		closureValue,
		&strengthenedClosureValue
	);

	m_module->m_operatorMgr.binaryOperator(BinOpKind_Ne, strengthenedClosureValue, nullClosureValue, &cmpValue);
	m_module->m_controlFlowMgr.conditionalJump(cmpValue, aliveBlock, deadBlock);
	m_module->m_controlFlowMgr.follow(phiBlock);

	m_module->m_controlFlowMgr.setCurrentBlock(deadBlock);
	m_module->m_controlFlowMgr.follow(phiBlock);

	Value valueArray[3] = {
		opValue,
		opValue,
		opValue.getType()->getZeroValue()
	};

	BasicBlock* blockArray[3] = {
		initialBlock,
		aliveBlock,
		deadBlock
	};

	Value intermediateValue;
	m_module->m_llvmIrBuilder.createPhi(valueArray, blockArray, 3, &intermediateValue);

	FunctionPtrType* intermediateType = ((FunctionPtrType*)opValue.getType())->getNonWeakPtrType();
	intermediateValue.overrideType(intermediateType);
	return m_module->m_operatorMgr.castOperator(intermediateValue, type, resultValue);
}

//..............................................................................

bool
Cast_FunctionPtr_Thin2Fat::llvmCast(
	const Value& rawOpValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(rawOpValue.getType()->getTypeKindFlags() & TypeKindFlag_FunctionPtr);
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	Value opValue = rawOpValue;

	FunctionPtrType* srcPtrType = (FunctionPtrType*)opValue.getType();
	FunctionPtrType* dstPtrType = (FunctionPtrType*)type;

	FunctionType* srcFunctionType = srcPtrType->getTargetType();
	FunctionType* dstFunctionType = dstPtrType->getTargetType();

	Closure* closure = opValue.getClosure();

	Value simpleClosureValue;

	bool isSimpleClosure = closure && closure->isSimpleClosure();
	if (isSimpleClosure)
		simpleClosureValue = *closure->getArgValueList()->getHead();

	if (opValue.getValueKind() == ValueKind_Function && opValue.getFunction()->isVirtual()) {
		bool result = m_module->m_operatorMgr.getVirtualMethod(opValue.getFunction(), srcFunctionType, closure, &opValue);
		if (!result)
			return false;
	}

	// case 1: no conversion required, no closure object needs to be created

	if (isSimpleClosure &&
		srcFunctionType->isMemberMethodType() &&
		srcFunctionType->getShortType()->isEqual(dstFunctionType)
	) {
		return llvmCast_NoThunkSimpleClosure(
			opValue,
			simpleClosureValue,
			srcFunctionType,
			dstPtrType,
			resultValue
		);
	}

	if (opValue.getValueKind() == ValueKind_Function) {
		Function* function = opValue.getFunction();
		ASSERT(!function->isVirtual());

		// case 2.1: conversion is required, but no closure object needs to be created (closure arg is null)

		if (!closure)
			return llvmCast_DirectThunkNoClosure(
				function,
				srcFunctionType,
				dstPtrType,
				resultValue
			);

		// case 2.2: same as above, but simple closure is passed as closure arg

		if (isSimpleClosure && srcFunctionType->isMemberMethodType())
			return llvmCast_DirectThunkSimpleClosure(
				function,
				simpleClosureValue,
				srcFunctionType,
				dstPtrType,
				resultValue
			);
	}

	// case 3: closure object needs to be created (so conversion is required even if function signatures match)

	return llvmCast_FullClosure(
		opValue,
		srcFunctionType,
		dstPtrType,
		resultValue
	);
}

bool
Cast_FunctionPtr_Thin2Fat::llvmCast_NoThunkSimpleClosure(
	const Value& opValue,
	const Value& simpleClosureObjValue,
	FunctionType* srcFunctionType,
	FunctionPtrType* dstPtrType,
	Value* resultValue
) {
	Type* thisArgType = srcFunctionType->getThisArgType();

	Value thisArgValue;
	bool result = m_module->m_operatorMgr.castOperator(simpleClosureObjValue, thisArgType, &thisArgValue);
	if (!result)
		return false;

	m_module->m_llvmIrBuilder.createClosureFunctionPtr(opValue, thisArgValue, dstPtrType, resultValue);
	return true;
}

bool
Cast_FunctionPtr_Thin2Fat::llvmCast_DirectThunkNoClosure(
	Function* function,
	FunctionType* srcFunctionType,
	FunctionPtrType* dstPtrType,
	Value* resultValue
) {
	Function* thunkFunction = m_module->m_functionMgr.getDirectThunkFunction(
		function,
		srcFunctionType,
		dstPtrType->getTargetType(),
		true
	);

	Value nullValue = m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr)->getZeroValue();
	m_module->m_llvmIrBuilder.createClosureFunctionPtr(thunkFunction, nullValue, dstPtrType, resultValue);
	return true;
}

bool
Cast_FunctionPtr_Thin2Fat::llvmCast_DirectThunkSimpleClosure(
	Function* function,
	const Value& simpleClosureObjValue,
	FunctionType* srcFunctionType,
	FunctionPtrType* dstPtrType,
	Value* resultValue
) {
	Type* thisArgType = srcFunctionType->getThisArgType();
	DerivableType* thisTargetType = srcFunctionType->getThisTargetType();

	Value thisArgValue;
	bool result = m_module->m_operatorMgr.castOperator(simpleClosureObjValue, thisArgType, &thisArgValue);
	if (!result)
		return false;

	Function* thunkFunction = m_module->m_functionMgr.getDirectThunkFunction(
		function,
		srcFunctionType,
		m_module->m_typeMgr.getMemberMethodType(thisTargetType, dstPtrType->getTargetType())
	);

	m_module->m_llvmIrBuilder.createClosureFunctionPtr(thunkFunction, thisArgValue, dstPtrType, resultValue);
	return true;
}

bool
Cast_FunctionPtr_Thin2Fat::llvmCast_FullClosure(
	const Value& opValue,
	FunctionType* srcFunctionType,
	FunctionPtrType* dstPtrType,
	Value* resultValue
) {
	Value closureValue;
	bool result = m_module->m_operatorMgr.createClosureObject(
		opValue,
		dstPtrType->getTargetType(),
		dstPtrType->getPtrKind() == FunctionPtrKind_Weak,
		&closureValue
	);

	if (!result)
		return false;

	ASSERT(isClassPtrType(closureValue.getType(), ClassTypeKind_FunctionClosure));

	FunctionClosureClassType* closureType = (FunctionClosureClassType*)((ClassPtrType*)closureValue.getType())->getTargetType();
	m_module->m_llvmIrBuilder.createClosureFunctionPtr(closureType->getThunkFunction(), closureValue, dstPtrType, resultValue);
	return true;
}

//..............................................................................

bool
Cast_FunctionPtr_Thin2Thin::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_FunctionPtr);
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	if (opValue.getClosure())
		return err::fail("cannot create thin function pointer to a closure");

	FunctionType* srcType = ((FunctionPtrType*)opValue.getType())->getTargetType();
	FunctionType* dstType = ((FunctionPtrType*)type)->getTargetType();
	if (srcType->isEqual(dstType)) {
		resultValue->overrideType(opValue, type);
		return true;
	}

	if (opValue.getValueKind() != ValueKind_Function)
		return err::fail("can only create thin pointer thunk to a function, not a function pointer");

	Function* thunkFunction = m_module->m_functionMgr.getDirectThunkFunction(opValue.getFunction(), srcType, dstType);

	resultValue->setFunction(thunkFunction);
	resultValue->overrideType(type);
	return true;
}

//..............................................................................

Cast_FunctionPtr::Cast_FunctionPtr() {
	memset(m_operatorTable, 0, sizeof(m_operatorTable));

	// FunctionPtrKind_Normal - [0]
	// FunctionPtrKind_Weak   - [1]
	// FunctionPtrKind_Thin   - [2]

	m_operatorTable[0][0] = &m_fromFat;
	m_operatorTable[0][1] = &m_fromFat;
	m_operatorTable[1][0] = &m_weak2Normal;
	m_operatorTable[1][1] = &m_fromFat;
	m_operatorTable[2][0] = &m_thin2Fat;
	m_operatorTable[2][1] = &m_thin2Fat;
	m_operatorTable[2][2] = &m_thin2Thin;
}

bool
Cast_FunctionPtr::cast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	if (opValue.getValueKind() == ValueKind_Const) { // e.g. from variants
		if (constCastImpl(opValue, type, resultValue))
			return true;

		if (m_module->getCompileState() >= ModuleCompileState_Compiled) { // no code generation at runtime
			setCastError(opValue, type);
			return false;
		}
	}

	return Cast_Master::cast(opValue, type, resultValue);
}

bool
Cast_FunctionPtr::constCast(
	const Value& opValue,
	Type* type,
	void* dst
) {
	typedef
	bool
	ConstCastFunc(
		const void* src,
		FunctionPtrType* type,
		void* dst
	);

	static ConstCastFunc* const funcTable[FunctionPtrKind__Count][FunctionPtrKind__Count] = {
		// FunctionPtrKind_Normal
		{
			constCastFat2Fat, // FunctionPtrKind_Normal
			constCastFat2Fat, // FunctionPtrKind_Weak
			NULL,             // FunctionPtrKind_Thin
		},

		// FunctionPtrKind_Weak
		{
			constCastWeak2Normal, // FunctionPtrKind_Normal
			constCastFat2Fat,     // FunctionPtrKind_Weak
			NULL,                 // FunctionPtrKind_Thin
		},

		// FunctionPtrKind_Thin
		{
			constCastThin2Fat,  // FunctionPtrKind_Normal
			constCastThin2Fat,  // FunctionPtrKind_Weak
			constCastThin2Thin, // FunctionPtrKind_Thin
		},
	};

	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	TypeKind typeKind = opValue.getType()->getTypeKind();
	if (typeKind != TypeKind_FunctionPtr &&
		typeKind != TypeKind_FunctionRef)
		return false;

	FunctionPtrType* dstType = (FunctionPtrType*)type;
	FunctionPtrType* srcType = (FunctionPtrType*)opValue.getType();

	if (!areCompatibleFunctionTypes(srcType->getTargetType(), dstType->getTargetType()) ||
		(dstType->getFlags() & PtrTypeFlag_Safe) && !(srcType->getFlags() & PtrTypeFlag_Safe)
	)
		return false;

	size_t i = srcType->getPtrKind() >> PtrTypeFlag__PtrKindBit;
	size_t j = dstType->getPtrKind() >> PtrTypeFlag__PtrKindBit;
	ASSERT(i < FunctionPtrKind__Count && j < FunctionPtrKind__Count);

	ConstCastFunc* func = funcTable[i][j];
	return func && func(opValue.getConstData(), dstType, dst);
}

bool
Cast_FunctionPtr::constCastWeak2Normal(
	const void* src,
	FunctionPtrType* type,
	void* dst
) {
	FunctionPtr* ptr = (FunctionPtr*)src;
	bool isAlive = !ptr->m_closure || strengthenClassPtr(ptr->m_closure);
	*(FunctionPtr*)dst = isAlive ? *ptr : g_nullFunctionPtr;
	return true;
}

bool
Cast_FunctionPtr::constCastThin2Fat(
	const void* src,
	FunctionPtrType* type,
	void* dst
) {
	if (type->getModule()->getCompileState() < ModuleCompileState_Compiled) // only at runtime (e.g. from variants)
		return false;

	FunctionClosureClassType* closureType = type->getTargetType()->getThin2FatClosureType(); // prepared at compile-time
	if (!closureType)
		return false;

	FunctionPtr* ptr = (FunctionPtr*)dst;
	void* pfn = *(void**)src;
	if (!pfn) {
		*ptr = g_nullFunctionPtr;
		return true;
	}

	IfaceHdr* closure = getCurrentThreadGcHeap()->allocateClass(closureType);
	*(void**)((char*)closure + closureType->getFieldArray()[0]->getOffset()) = pfn; // m_target
	ptr->m_p = closureType->getThunkFunction()->getMachineCode();
	ptr->m_closure = closure;
	return true;
}

CastOperator*
Cast_FunctionPtr::getCastOperator(
	const Value& opValue,
	Type* type
) {
	ASSERT(type->getTypeKind() == TypeKind_FunctionPtr);

	Type* srcType = opValue.getType();
	TypeKind typeKind = srcType->getTypeKind();
	switch (typeKind) {
	case TypeKind_Void:
		ASSERT(opValue.getValueKind() == ValueKind_FunctionOverload);
		return &m_fromOverload;

	case TypeKind_FunctionPtr:
	case TypeKind_FunctionRef:
		break;

	case TypeKind_ClassPtr:
	case TypeKind_ClassRef:
		return isClassPtrType(srcType, ClassTypeKind_Multicast) ? &m_fromMulticast : NULL;

	case TypeKind_DataPtr:
	case TypeKind_DataRef:
		return &m_fromDataPtr;

	default:
		return NULL;
	}

	size_t i = ((FunctionPtrType*)srcType)->getPtrKind() >> PtrTypeFlag__PtrKindBit;
	size_t j = ((FunctionPtrType*)type)->getPtrKind() >> PtrTypeFlag__PtrKindBit;
	ASSERT(i < FunctionPtrKind__Count && j < FunctionPtrKind__Count);
	return m_operatorTable[i][j];
}

//..............................................................................

CastKind
Cast_FunctionRef::getCastKind(
	const Value& opValue,
	Type* type
) {
	ASSERT(type->getTypeKind() == TypeKind_FunctionRef);

	Type* intermediateSrcType = UnOp_Addr::getResultType(opValue);
	if (!intermediateSrcType)
		return CastKind_None;

	FunctionPtrType* ptrType = (FunctionPtrType*)type;
	FunctionPtrType* intermediateDstType = ptrType->getTargetType()->getFunctionPtrType(ptrType->getFlags() & PtrTypeFlag_All);
	return m_module->m_operatorMgr.getCastKind(intermediateSrcType, intermediateDstType);
}

bool
Cast_FunctionRef::llvmCast(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	ASSERT(type->getTypeKind() == TypeKind_FunctionRef);

	FunctionPtrType* ptrType = (FunctionPtrType*)type;
	FunctionPtrType* intermediateType = ptrType->getTargetType()->getFunctionPtrType(ptrType->getFlags() & PtrTypeFlag_All);
	Value intermediateValue;

	return
		m_module->m_operatorMgr.unaryOperator(UnOpKind_Addr, opValue, &intermediateValue) &&
		m_module->m_operatorMgr.castOperator(&intermediateValue, intermediateType) &&
		m_module->m_operatorMgr.unaryOperator(UnOpKind_Indir, intermediateValue, resultValue);
}

//..............................................................................

} // namespace ct
} // namespace jnc
