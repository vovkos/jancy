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
#include "jnc_ct_AsyncSequencerFunction.h"
#include "jnc_ct_AsyncRegionMgr.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_ParseContext.h"
#include "jnc_ct_Parser.llk.h"

namespace jnc {
namespace ct {

//..............................................................................

bool
AsyncSequencerFunction::compile() {
	ASSERT(m_parentUnit && m_parentNamespace);

	if (!m_module->hasCodeGen())
		return true;

	bool result;

	ParseContext parseContext(ParseContextKind_Body, m_module, *this);

	Value promiseValue;
	m_module->m_functionMgr.internalPrologue(this, &promiseValue, 1, &m_bodyPos);
	m_module->m_functionMgr.m_promiseValue = promiseValue;

	Scope* scope = m_module->m_namespaceMgr.openScope(
		m_bodyPos,
		ScopeFlag_CatchAhead | ScopeFlag_HasCatch
	);

	m_catchBlock = scope->m_catchBlock;

	ASSERT(!m_promiseType);
	m_promiseType = ((ClassPtrType*)promiseValue.getType())->getTargetType();

	const sl::Array<Field*>& promiseFieldArray = m_promiseType->getFieldArray();
	size_t argCount = promiseFieldArray.getCount();

	size_t i = 0;

	if (isMember()) {
		// add this arg

		Field* argField = promiseFieldArray[0];
		Value argFieldValue;

		result = m_module->m_operatorMgr.getField(promiseValue, m_promiseType, argField, &argFieldValue);
		ASSERT(result);

		m_module->m_llvmIrBuilder.createLoad(argFieldValue, m_thisType, &m_module->m_functionMgr.m_thisValue);

		if (m_thisType->getTypeKind() == TypeKind_DataPtr)
			m_module->m_operatorMgr.makeLeanDataPtr(&m_module->m_functionMgr.m_thisValue);

		i = 1;
	}

	// add arg fields to the scope

	scope->createConst("thisPromise", promiseValue);

	for (; i < argCount; i++) {
		Field* argField = promiseFieldArray[i];

		Value argFieldValue;
		result = m_module->m_operatorMgr.getField(promiseValue, m_promiseType, argField, &argFieldValue);
		ASSERT(result);

		Variable* argVar = m_module->m_variableMgr.createAsyncArgVariable(
			argField->getName(),
			argField->getType(),
			argFieldValue
		);

		scope->addItem(argVar);
	}

	BasicBlock* asyncBlock0 = m_module->m_controlFlowMgr.createAsyncBlock(scope);
	BasicBlock* asyncBlock1 = m_module->m_controlFlowMgr.createAsyncBlock(scope);
	BasicBlock* switchBlock = m_module->m_controlFlowMgr.setCurrentBlock(asyncBlock0);

	// if we have a scheduler, re-schedule this async sequencer

	Value schedulerValue;
	Value resumeFuncValue;
	Value stateIdValue;
	Value stateValue;

	stateIdValue.setConstSizeT(1, m_module);

	BasicBlock* schedulerBlock = m_module->m_controlFlowMgr.createBlock("scheduler_block");

	result =
		m_module->m_operatorMgr.getPromiseField(promiseValue, "m_state", &stateValue) &&
		m_module->m_operatorMgr.storeDataRef(stateValue, stateIdValue);
		m_module->m_operatorMgr.getPromiseField(promiseValue, "m_scheduler", &schedulerValue) &&
		m_module->m_operatorMgr.loadDataRef(&schedulerValue) &&
		m_module->m_controlFlowMgr.conditionalJump(schedulerValue, schedulerBlock, asyncBlock1, schedulerBlock) &&
		m_module->m_operatorMgr.binaryOperator(BinOpKind_At, this, schedulerValue, &resumeFuncValue) &&
		m_module->m_operatorMgr.closureOperator(resumeFuncValue, promiseValue, &resumeFuncValue) &&
		m_module->m_operatorMgr.callOperator(resumeFuncValue);

	ASSERT(result);

	m_module->m_controlFlowMgr.asyncRet(asyncBlock1);

	// parse body

	Parser parser(m_module, m_pragmaConfig, Parser::Mode_Compile);

	result =
		parser.parseBody(SymbolKind_compound_stmt, m_bodyPos, m_body) &&
		m_module->m_controlFlowMgr.checkReturn();

	if (!result)
		return false;

	scope = m_module->m_namespaceMgr.getCurrentScope();
	if (!scope || !(scope->getFlags() & ScopeFlag_Function)) {
		err::setError("invalid scope structure due to previous errors");
		ensureSrcPosError();
		return false;
	}

	if (!m_module->hasCodeGen()) { // codegen was gone while parsing the body
		m_module->m_namespaceMgr.closeScope();
		m_module->m_functionMgr.internalEpilogue();
		return true;
	}

	// extract state and switch-jump accordingly

	BasicBlock* prevBlock = m_module->m_controlFlowMgr.setCurrentBlock(switchBlock);

	result =
		m_module->m_operatorMgr.getPromiseField(promiseValue, "m_state", &stateValue) &&
		m_module->m_operatorMgr.loadDataRef(&stateValue);

	ASSERT(result);

	// a copy: internalEpilogue() below clears the original
	sl::Array<BasicBlock*> asyncBlockArray = m_module->m_controlFlowMgr.getAsyncBlockArray();
	size_t count = asyncBlockArray.getCount();

	char buffer[256];
	sl::Array<int64_t> stateIdArray(rc::BufKind_Stack, buffer, sizeof(buffer));
	stateIdArray.setCount(count);
	sl::Array<int64_t>::Rwi rwi = stateIdArray;

	for (size_t i = 0; i < count; i++)
		rwi[i] = i;

	m_module->m_llvmIrBuilder.createSwitch(
		stateValue,
		m_catchBlock,
		rwi.p(),
		asyncBlockArray,
		count
	);

	// sync-catch and async-throw

	m_module->m_controlFlowMgr.setCurrentBlock(prevBlock);
	result = m_module->m_controlFlowMgr.catchLabel(m_module->m_namespaceMgr.getSourcePos());
	ASSERT(result);

	Function* throwFunc = m_module->m_functionMgr.getStdFunction(StdFunc_AsyncThrow);
	m_module->m_llvmIrBuilder.createGep2(promiseValue, m_promiseType->getIfaceStructType(), 0, NULL, &promiseValue);
	m_module->m_llvmIrBuilder.createCall(throwFunc, throwFunc->getType(), promiseValue, NULL);
	m_module->m_controlFlowMgr.asyncRet(NULL);
	m_module->m_namespaceMgr.closeScope();
	m_module->m_functionMgr.internalEpilogue();

	// preserve values used across async-returns

	AsyncRegionMgr regionMgr(m_module);
	regionMgr.calcRegions(asyncBlockArray);
	regionMgr.preserveCrossRegionValues();
	return true;
}

void
AsyncSequencerFunction::replaceAllocas() {
	// replace all alloca's with GEPs

	llvm::Function::arg_iterator llvmArg = m_llvmFunction->arg_begin();
	llvm::Value* llvmPromiseValue = &*llvmArg;
	llvm::BasicBlock* llvmAllocaBlock = m_allocaBlock->getLlvmBlock();
	llvm::BasicBlock::iterator it = llvmAllocaBlock->begin();
#if (LLVM_VERSION >= 0x030500 && LLVM_VERSION < 0x030700)
	llvm::DataLayout llvmDataLayout(m_module->getLlvmModule());
#else
	llvm::DataLayout llvmDataLayout(m_module->getLlvmModule()->getDataLayout());
#endif
	Type* byteType = m_module->m_typeMgr.getPrimitiveType(TypeKind_Byte);

	Value bufferValue;
	m_module->m_llvmIrBuilder.setInsertPoint(&*it);
	m_module->m_llvmIrBuilder.createBitCast(llvmPromiseValue, byteType->getDataPtrType(DataPtrKind_Thin), &bufferValue);

	size_t offset = m_promiseType->m_ifaceStructType->m_size;

	while (it != llvmAllocaBlock->end()) {
		if (!llvm::isa<llvm::AllocaInst>(it)) {
			it++;
			continue;
		}

		llvm::AllocaInst* llvmAlloca = (llvm::AllocaInst*)&*it++;
		llvm::Type* llvmPtrType = llvmAlloca->getType();
		llvm::Type* llvmType = llvmAlloca->getAllocatedType();
		size_t size = (size_t) llvmDataLayout.getTypeAllocSize(llvmType);

#if (LLVM_VERSION_MAJOR < 20)
	size_t typeAlign = llvmDataLayout.getPrefTypeAlignment(llvmType);
#else
	size_t typeAlign = llvmDataLayout.getPrefTypeAlign(llvmType).value();
#endif

#if (LLVM_VERSION_MAJOR < 15)
		size_t allocaAlign = llvmAlloca->getAlignment();
#else
		size_t allocaAlign = llvmAlloca->getAlign().value();
#endif

		offset = sl::align(offset, AXL_MAX(typeAlign, allocaAlign));

		Value gepValue;
		m_module->m_llvmIrBuilder.setInsertPoint(llvmAlloca);
		m_module->m_llvmIrBuilder.createGep(bufferValue, byteType, offset, NULL, &gepValue);
		m_module->m_llvmIrBuilder.createBitCast(gepValue.getLlvmValue(), llvmPtrType, &gepValue);
		llvmAlloca->replaceAllUsesWith(gepValue.getLlvmValue());
		llvmAlloca->eraseFromParent();

		offset += size;
	}

	size_t delta = offset - m_promiseType->m_ifaceStructType->m_size;

	m_promiseType->m_ifaceStructType->m_size = offset;
	m_promiseType->m_classStructType->m_size += delta;
	m_promiseType->m_size += delta;
}

//..............................................................................

} // namespace ct
} // namespace jnc
