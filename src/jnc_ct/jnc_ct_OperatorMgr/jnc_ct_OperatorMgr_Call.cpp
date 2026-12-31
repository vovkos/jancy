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
#include "jnc_ct_ArrayType.h"

namespace jnc {
namespace ct {

//..............................................................................

#if (_JNC_DEBUG)
void
OperatorMgr::callTraceFunction(
	const sl::StringRef& functionName,
	const sl::StringRef& string
) {
	Function* function = (Function*)m_module->m_namespaceMgr.getGlobalNamespace()->findItem(functionName).m_item;
	ASSERT(function && function->getItemKind() == ModuleItemKind_Function);

	Value literalValue;
	literalValue.setCharArray(string, m_module);
	m_module->m_operatorMgr.callOperator(function, literalValue);
}

void
OperatorMgr::traceBlock(BasicBlock* block) {
	llvm::BasicBlock* llvmBlock = block->getLlvmBlock();
	llvm::BasicBlock::iterator it = llvmBlock->begin();

	m_module->m_llvmIrBuilder.setInsertPoint(&*it);
	m_module->m_operatorMgr.callTraceFunction("print_u", block->getName() + "\n------------\n");

	for (; it != llvmBlock->end() && !it->isTerminator(); it++) {
		std::string s;
		llvm::raw_string_ostream stream(s);
		it->print(stream);
		stream.flush();
		s += '\n';

		m_module->m_llvmIrBuilder.setInsertPoint(&*it);
		m_module->m_operatorMgr.callTraceFunction("print_u", s.c_str ());
	}
}
#endif

bool
OperatorMgr::closureOperator(
	const Value& rawOpValue,
	sl::BoxList<Value>* argValueList,
	Value* resultValue
) {
	if (argValueList->isEmpty())
		return err::fail("closure operator without arguments has no effect");

	Value opValue;
	bool result = prepareOperand(rawOpValue, &opValue);
	if (!result)
		return false;

	TypeKind typeKind = opValue.getType()->getTypeKind();
	if (typeKind != TypeKind_FunctionRef && typeKind != TypeKind_FunctionPtr)
		return err::fail(
			"closure operator cannot be applied to '%s'",
			opValue.getType()->getTypeString().sz()
		);

	*resultValue = std::move(opValue);

	Closure* closure = resultValue->getClosure();
	if (!closure)
		closure = resultValue->createClosure();

	closure->append(argValueList);
	return true;
}

Type*
OperatorMgr::getCdeclVarArgType(Type* type) {
	for (;;) {
		Type* prevType = type;

		TypeKind typeKind = type->getTypeKind();
		switch (typeKind) {
		case TypeKind_DataRef:
			type = ((DataPtrType*)type)->getTargetType();
			break;

		case TypeKind_ClassRef:
			type = ((ClassPtrType*)type)->getTargetType()->getClassPtrType(type->getFlags() & PtrTypeFlag_All);
			break;

		case TypeKind_FunctionRef:
			type = ((FunctionPtrType*)type)->getTargetType()->getFunctionPtrType(type->getFlags() & PtrTypeFlag_All);
			break;

		case TypeKind_PropertyRef:
			type = ((PropertyPtrType*)type)->getTargetType()->getReturnType();
			break;

		case TypeKind_Enum:
			type = ((EnumType*)type)->getBaseType();
			break;

		case TypeKind_Float:
			type = m_module->m_typeMgr.getPrimitiveType(TypeKind_Double);
			break;

		case TypeKind_Array:
			type = ((ArrayType*)type)->getElementType()->getDataPtrType(DataPtrKind_Thin | ConstKind_Const);
			break;

		case TypeKind_DataPtr:
			type = ((DataPtrType*)type)->getTargetType()->getDataPtrType(DataPtrKind_Thin | ConstKind_Const);
			break;

		case TypeKind_String:
			type = m_module->m_typeMgr.getStdType(StdType_CharConstThinPtr);
			break;

		default:
			if (type->getTypeKindFlags() & TypeKindFlag_Integer) {
				type = type->getSize() > 4 ?
					m_module->m_typeMgr.getPrimitiveType(TypeKind_Int64) :
					m_module->m_typeMgr.getPrimitiveType(TypeKind_Int32);
			}
		}

		if (type == prevType)
			return type;
	}
}

bool
OperatorMgr::callOperator(
	const Value& rawOpValue,
	sl::BoxList<Value>* argValueList,
	Value* resultValue
) {
	bool result;

	Value opValue;
	Value unusedReturnValue;
	sl::BoxList<Value> emptyArgValueList;

	if (!resultValue)
		resultValue = &unusedReturnValue;

	if (!argValueList)
		argValueList = &emptyArgValueList;

	result = prepareOperand(rawOpValue, &opValue, OpFlag_KeepDerivableRef);
	if (!result)
		return false;

	OverloadableFunction opFunc = getOverloadedCallOperator(opValue);
	if (opFunc) {
		if ((opFunc->getFlags() & MulticastMethodFlag_InaccessibleViaEventPtr) &&
			(opValue.getType()->getFlags() & PtrTypeFlag_Event)
		) {
			return err::fail("'call' is inaccessible via 'event' pointer");
		}

		Value thisValue;

		if (opFunc->getItemKind() == ModuleItemKind_Function) {
			Function* function = opFunc.getFunction();
			Type* objectType = NULL;
			if (function->isMember()) {
				thisValue = opValue;
				objectType = opValue.getType();
			}

			result = opValue.trySetFunction(function, objectType, function->getParentNamespace());
			if (!result)
				return false;
		} else {
			if (opFunc->getFlags() & FunctionOverloadFlag_HasMembers)
				thisValue = opValue;

			result = opValue.trySetFunctionOverload(opFunc.getFunctionOverload());
			if (!result)
				return false;
		}

		if (thisValue) {
			Closure* closure = opValue.createClosure();
			closure->insertThisArgValue(thisValue);
		}
	}

	ValueKind valueKind = opValue.getValueKind();
	Closure* closure = opValue.getClosure();
	if (closure) {
		result = closure->apply(argValueList);
		if (!result)
			return false;
	}

	if (valueKind == ValueKind_Template) {
		Template* templ = opValue.getTemplate();

		sl::SmallArray<Type*> argTypeArray;
		result = templ->deduceArgs(
			&argTypeArray,
			closure ? sl::ArrayRef<Type*>(closure->getTemplateArgArray()) : sl::ArrayRef<Type*>(),
			*argValueList
		);

		if (!result)
			return false;

		ModuleItem* item = templ->instantiate(argTypeArray);
		if (!item)
			return false;

		ModuleItemKind itemKind = item->getItemKind();
		switch (itemKind) {
		case ModuleItemKind_Function: {
			Function* function = (Function*)item;
			result = opValue.trySetFunction(
				function,
				closure && closure->isMemberClosure() ? closure->getThisArgValue().getType() : NULL,
				opValue.getViaNamespace()
			);

			if (!result)
				return false;

			break;
			}

		default:
			return err::fail("cannot call '%s'", item->getItemName().sz());
		}

		closure = NULL; // template closure carries template type args
	}

	switch (valueKind) {
	case ValueKind_FunctionOverload: {
		FunctionOverload* functionOverload = opValue.getFunctionOverload();
		Namespace* viaNamespace = opValue.getViaNamespace();
		FunctionTypeOverload typeOverloadBuffer;
		const FunctionTypeOverload* typeOverload = getFoldedFunctionTypeOverloadIfDual(
			functionOverload->getTypeOverload(),
			closure && closure->isMemberClosure() ? closure->getThisArgValue().getType() : NULL,
			functionOverload,
			viaNamespace,
			&typeOverloadBuffer
		);

		size_t i = typeOverload->chooseOverload(*argValueList);
		if (i == -1)
			return false;

		Function* function = functionOverload->getOverload(i);
		if (!checkAccess(function, viaNamespace))
			return false;

		opValue.setFunction(function, typeOverload->getOverload(i));
		opValue.setClosure(closure);
		break;
		}

	case ValueKind_Function: {
		Function* function = opValue.getFunction();
		if (function->isVirtual()) {
			result = getVirtualMethod(function, ((FunctionPtrType*)opValue.getType())->getTargetType(), closure, &opValue);
			if (!result)
				return false;
		}

		return callImpl(opValue, argValueList, resultValue);
		}

	case ValueKind_Namespace: {
		Namespace* nspace = opValue.getNamespace();
		if (nspace->getNamespaceKind() != NamespaceKind_Type)
			return err::fail("cannot call '%s'", nspace->getDeclItem()->getItemName().sz());

		NamedType* type = static_cast<NamedType*>(nspace);
		if (type->getStdType() == StdType_StringStruct) {
			opValue = m_module->m_functionMgr.getStdFunction(StdFunc_StringCreate);
			break;
		}

		StorageKind storageKind = (type->getFlags() & TypeFlag_NoStack) ? StorageKind_Heap : StorageKind_Stack;
		Variable* variable = m_module->m_variableMgr.createVariable(storageKind, "temporary", type);
		result = m_module->m_variableMgr.allocateVariable(variable);
		if (!result)
			return false;

		if (storageKind == StorageKind_Stack && m_module->hasCodeGen())
			m_module->m_variableMgr.preInitializeStackVariable(variable);

		result = m_module->m_operatorMgr.construct(variable, argValueList);
		if (!result)
			return false;

		resultValue->setVariable(variable);
		return true;
		}
	}

	Type* opType = opValue.getType();
	if (!(opType->getTypeKindFlags() & TypeKindFlag_FunctionPtr) ||
		((FunctionPtrType*)opType)->getPtrKind() == FunctionPtrKind_Weak
	) {
		return err::fail("cannot call '%s'", opType->getTypeString().sz());
	}

	FunctionPtrType* functionPtrType = (FunctionPtrType*)opValue.getType();
	return functionPtrType->hasClosure() ?
		callClosureFunctionPtr(opValue, argValueList, resultValue) :
		callImpl(opValue, argValueList, resultValue);
}

const FunctionTypeOverload*
OperatorMgr::getValueFunctionTypeOverload(
	const Value& rawOpValue,
	size_t* baseArgumentIdx,
	FunctionTypeOverload* typeOverloadBuffer
) {
	Value opValue;

	bool result = prepareOperand(rawOpValue, &opValue);
	if (!result)
		return NULL;

	*baseArgumentIdx = 0;

	if (opValue.getType()->getTypeKind() == TypeKind_ClassPtr) {
		ClassPtrType* ptrType = (ClassPtrType*)opValue.getType();
		OverloadableFunction callOperator = ptrType->getTargetType()->getCallOperator();
		if (!callOperator)
			return NULL;

		*baseArgumentIdx = 1;

		if (callOperator->getItemKind() == ModuleItemKind_FunctionOverload)
			return &callOperator.getFunctionOverload()->getTypeOverload();

		*typeOverloadBuffer = callOperator.getFunction()->getType();
		return typeOverloadBuffer;
	}

	Closure* closure = opValue.getClosure();
	if (closure)
		*baseArgumentIdx = closure->getArgValueList()->getCount();

	if (opValue.getValueKind() == ValueKind_FunctionOverload)
		return &opValue.getFunctionOverload()->getTypeOverload();
	else if (opValue.getValueKind() == ValueKind_Function) {
		*typeOverloadBuffer = opValue.getFunction()->getType();
		return typeOverloadBuffer;
	}

	Type* opType = opValue.getType();
	if (!(opType->getTypeKindFlags() & TypeKindFlag_FunctionPtr))
		return NULL;

	FunctionPtrType* functionPtrType = ((FunctionPtrType*)opType);
	if (functionPtrType->hasClosure())
		(*baseArgumentIdx)++;

	*typeOverloadBuffer = functionPtrType->getTargetType();
	return typeOverloadBuffer;
}

bool
OperatorMgr::callOperatorVararg(
	Function* operatorVararg,
	DerivableType* type,
	const Value& value,
	Value* resultValue
) {
	Value tmpValue;

	Type* valueType = value.getType();

	if (valueType->getTypeKind() == TypeKind_DataRef &&
		((DataPtrType*)valueType)->getTargetType() == type) {
		return
			unaryOperator(UnOpKind_Addr, value, &tmpValue) &&
			callOperator(operatorVararg, tmpValue, resultValue);
	} else {
		Variable* tmpVariable = m_module->m_variableMgr.createSimpleStackVariable("tmpStruct", type);

		return
			storeDataRef(tmpVariable, value) &&
			unaryOperator(UnOpKind_Addr, tmpVariable, &tmpValue) &&
			callOperator(operatorVararg, tmpValue, resultValue);
	}
}

bool
OperatorMgr::castArgValueList(
	FunctionType* functionType,
	Closure* closure,
	sl::BoxList<Value>* argValueList
) {
	bool result;

	const sl::RcArray<FunctionArg*>& argArray = functionType->getArgArray();

	size_t formalArgCount = argArray.getCount();
	size_t actualArgCount = argValueList->getCount();

	bool isVarArg = (functionType->getFlags() & FunctionTypeFlag_VarArg) != 0;
	bool isCdeclVarArg = (functionType->getCallConv()->getFlags() & CallConvFlag_Cdecl) != 0;

	size_t commonArgCount;

	if (actualArgCount <= formalArgCount) {
		commonArgCount = actualArgCount;
	} else if (isVarArg) {
		commonArgCount = formalArgCount;
	} else {
		return err::fail("too many arguments in a call to '%s'", functionType->getTypeString().sz());
	}

	size_t i = 0;
	sl::BoxIterator<Value> argValueIt = argValueList->getHead();

	// common for both formal and actual

	for (; i < commonArgCount; argValueIt++, i++) {
		Value argValue = *argValueIt;

		FunctionArg* arg = argArray[i];
		if (argValue.isEmpty()) {
			if (!arg->hasInitializer())
				return err::fail(
					"argument (%d) of '%s' has no default value",
					i + 1,
					functionType->getTypeString().sz()
				);

			result = parseFunctionArgDefaultValue(arg, closure, arg->getInitializer(), &argValue);
			if (!result)
				return false;
		}

		Type* formalArgType = arg->getType();

		result =
			checkCastKind(argValue, formalArgType) &&
			castOperator(argValue, formalArgType, &*argValueIt); // store it in the same list entry

		if (!result)
			return false;
	}

	// default formal arguments

	for (; i < formalArgCount; i++) {
		Value argValue;

		FunctionArg* arg = argArray[i];
		if (!arg->hasInitializer())
			return err::fail(
				"argument (%d) of '%s' has no default value",
				i + 1,
				functionType->getTypeString().sz()
			);

		result = parseFunctionArgDefaultValue(arg, closure, arg->getInitializer(), &argValue);
		if (!result)
			return false;

		Type* formalArgType = arg->getType();

		result =
			checkCastKind(argValue, formalArgType) &&
			castOperator(&argValue, formalArgType);

		if (!result)
			return false;

		argValueList->insertTail(argValue);
	}

	if (!isVarArg)
		return true;

	// vararg arguments

	if (!isCdeclVarArg)
		return err::fail("only 'cdecl' vararg is currently supported");

	for (; argValueIt; argValueIt++) {
		Value argValue = *argValueIt;
		if (argValue.isEmpty())
			return err::fail("vararg arguments cannot be skipped");

		Value typeValue;
		bool result = prepareOperandType(argValue, &typeValue);
		if (!result)
			return false;

		Type* type = typeValue.getType();
		if (type->getTypeKindFlags() & TypeKindFlag_Derivable) {
			DerivableType* derivableType = (DerivableType*)type;

			Function* operatorVararg = derivableType->getOperatorCdeclVararg();
			if (!operatorVararg)
				operatorVararg = derivableType->getOperatorVararg();

			if (operatorVararg) {
				result = callOperatorVararg(operatorVararg, derivableType, &argValue);
				if (!result)
					return false;
			}
		}

		Type* formalArgType = argValue.isNull() ?
			m_module->m_typeMgr.getStdType(StdType_ByteThinPtr) :
			getCdeclVarArgType(argValue.getType());

		result = castOperator(argValue, formalArgType, &*argValueIt); // store it in the same list entry
		if (!result)
			return false;
	}

	return true;
}

bool
OperatorMgr::callClosureFunctionPtr(
	const Value& opValue,
	sl::BoxList<Value>* argValueList,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_FunctionPtr);
	FunctionType* functionType = ((FunctionPtrType*)opValue.getType())->getTargetType();
	FunctionType* abstractMethodType = functionType->getStdObjectMemberMethodType();
	FunctionPtrType* functionThinPtrType = abstractMethodType->getFunctionPtrType(FunctionPtrKind_Thin);

	Value pfnValue;
	Value ifaceValue;

	if (!m_module->hasCodeGen()) {
		pfnValue.setType(functionThinPtrType);
		ifaceValue.setType(m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr));
	} else {
		m_module->m_llvmIrBuilder.createExtractValue(opValue, 0, NULL, &pfnValue);
		m_module->m_llvmIrBuilder.createExtractValue(opValue, 1, m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr), &ifaceValue);
		m_module->m_llvmIrBuilder.createBitCast(pfnValue, functionThinPtrType, &pfnValue);
	}

	argValueList->insertHead(ifaceValue);
	return callImpl(pfnValue, argValueList, resultValue);
}

bool
OperatorMgr::callImpl(
	const Value& pfnValue,
	sl::BoxList<Value>* argValueList,
	Value* resultValue
) {
	ASSERT(pfnValue.getType()->getTypeKindFlags() & TypeKindFlag_FunctionPtr);
	FunctionType* functionType = ((FunctionPtrType*)pfnValue.getType())->getTargetType();
	uint_t flags = functionType->getFlags();

	if ((flags & FunctionTypeFlag_Unsafe) && !isUnsafeRgn())
		return err::fail("can only call unsafe functions from unsafe regions");

	bool result =
		m_module->m_dynamicLayoutMgr.finalizeStructSection() && // we spill dylayout structs on every call (callees can potentially modify dylayout)
		castArgValueList(functionType, pfnValue.getClosure(), argValueList);

	if (!result)
		return false;

	if (!m_module->hasCodeGen()) {
		resultValue->setType(functionType->getReturnType());
		return true;
	}

	llvm::CallInst* llvmInst = functionType->getCallConv()->call(
		pfnValue,
		functionType,
		argValueList,
		resultValue
	);

	if (flags & FunctionTypeFlag_IntExtArgs)
		CallConv::addIntExtAttributes(llvmInst, *argValueList);

	if (resultValue->getType()->getFlags() & TypeFlag_GcRoot)
		m_module->m_gcShadowStackMgr.createTmpGcRoot(*resultValue);

	if (functionType->getFlags() & FunctionTypeFlag_ErrorCode)
		m_module->m_controlFlowMgr.checkErrorCode(*resultValue, functionType->getReturnType());

	return true;
}

void
OperatorMgr::gcSafePoint() {
	if (!m_module->hasCodeGen())
		return;

	if (m_module->getCompileFlags() & ModuleCompileFlag_SimpleGcSafePoint) {
		Function* function = m_module->m_functionMgr.getStdFunction(StdFunc_GcSafePoint);
		m_module->m_llvmIrBuilder.createCall(function, function->getType(), NULL);
	} else {
#if (LLVM_VERSION < 0x030900)
		llvm::AtomicOrdering orderingKind = llvm::SequentiallyConsistent;
#else
		llvm::AtomicOrdering orderingKind = llvm::AtomicOrdering::SequentiallyConsistent;
#endif

		Variable* variable = m_module->m_variableMgr.getStdVariable(StdVariable_GcSafePointTrigger);
		Type* type = m_module->m_typeMgr.getPrimitiveType(TypeKind_IntPtr);

		Value ptrValue;
		Value value;
		m_module->m_llvmIrBuilder.createLoad(variable, variable->getType(), &ptrValue);
		m_module->m_llvmIrBuilder.createFence(orderingKind, llvm::SingleThreadSynchronizationScope_vn); // compiler fence
		m_module->m_llvmIrBuilder.createLoad(ptrValue, type, &value, true);
		// volatile read from guard page parks thread here for GC run
		// parkAtSafePoint will force a CPU fence with atomicDec
		m_module->m_llvmIrBuilder.createFence(orderingKind, llvm::SingleThreadSynchronizationScope_vn); // compiler fence
	}
}

bool
OperatorMgr::closeDynamicGroups(
	DynamicLayoutStmt* stmt,
	size_t level,
	bool isThrow
) {
	// groups are closed by depth (idempotent), so a throw out of a failed close
	// (or out of a normal escape) can safely close the same groups again

	if (!m_module->hasCodeGen())
		return true;

	ASSERT(stmt->m_groupDepthVariable);

	Type* sizeType = m_module->m_typeMgr.getPrimitiveType(TypeKind_SizeT);
	Value depthValue;
	Value funcValue;
	Value resultValue;

	m_module->disableAccessChecks();

	bool result =
		binaryOperator(BinOpKind_Add, stmt->m_groupDepthVariable, Value(level, sizeType), &depthValue) &&
		memberOperator(stmt->m_layoutValue, "closeGroupsTo", &funcValue) &&
		callOperator(funcValue, depthValue, &resultValue);

	m_module->enableAccessChecks();

	if (!result)
		return false;

	// on a throw, close errors are ignored (otherwise, it's infinite recursion)

	if (!isThrow)
		m_module->m_controlFlowMgr.checkErrorCode(resultValue, resultValue.getType());

	return true;
}

bool
OperatorMgr::setError(const Value& value) {
	FindModuleItemResult findResult = m_module->m_namespaceMgr.getStdNamespace(StdNamespace_Std)->findDirectChildItem("setError");
	if (!findResult.m_item || findResult.m_item->getItemKind() != ModuleItemKind_FunctionOverload)
		return err::fail("missing or invalid `std.setError`");

	Value funcValue;

	return
		funcValue.trySetFunctionOverload((jnc::FunctionOverload*)findResult.m_item) &&
		m_module->m_operatorMgr.callOperator(funcValue, value);
}

//..............................................................................

} // namespace ct
} // namespace jnc
