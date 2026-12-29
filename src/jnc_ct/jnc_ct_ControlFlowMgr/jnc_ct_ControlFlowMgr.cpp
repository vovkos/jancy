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
#include "jnc_ct_ControlFlowMgr.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_AsyncSequencerFunction.h"

namespace jnc {
namespace ct {

//..............................................................................

ControlFlowMgr::ControlFlowMgr() {
	m_module = Module::getCurrentConstructedModule();
	ASSERT(m_module);

	m_currentBlock = NULL;
	m_unreachableBlock = NULL;
	m_returnBlock = NULL;
	m_dynamicThrowBlock = NULL;
	m_catchFinallyFollowBlock = NULL;
	m_emissionLockBlock = NULL;
	m_finallyRouteIdxVariable = NULL;
	m_returnValueVariable = NULL;
	m_regexCondStmt = NULL;
	m_emissionLockCount = 0;
	m_finallyRouteIdx = -1;
	m_sjljFrameCount = 0;
}

void
ControlFlowMgr::clear() {
	m_blockList.clear();
	m_asyncBlockArray.clear();
	m_returnBlockArray.clear();
	m_landingPadBlockArray.clear();
	m_currentBlock = NULL;
	m_unreachableBlock = NULL;
	m_catchFinallyFollowBlock = NULL;
	m_returnBlock = NULL;
	m_dynamicThrowBlock = NULL;
	m_emissionLockBlock = NULL;
	m_finallyRouteIdxVariable = NULL;
	m_returnValueVariable = NULL;
	m_regexCondStmt = NULL;
	m_reactorBody.reset();
	m_emissionLockCount = 0;
	m_finallyRouteIdx = -1;
	m_sjljFrameCount = 0;
	m_sjljFrameArrayValue.clear();
	m_prevSjljFrameValue.clear();
}

void
ControlFlowMgr::lockEmission() {
	if (++m_emissionLockCount != 1 || !m_module->m_functionMgr.getCurrentFunction())
		return;

	ASSERT(!m_emissionLockBlock);
	m_emissionLockBlock = setCurrentBlock(getUnreachableBlock());
}

void
ControlFlowMgr::unlockEmission() {
	if (--m_emissionLockCount || !m_module->m_functionMgr.getCurrentFunction())
		return;

	ASSERT(m_emissionLockBlock);
	leaveUnreachableCode(m_emissionLockBlock);
	m_emissionLockBlock = NULL;
}

void
ControlFlowMgr::finalizeFunction() {
	if (m_sjljFrameArrayValue && m_module->hasCodeGen())
		finalizeSjljFrameArray();

	m_asyncBlockArray.clear();
	m_returnBlockArray.clear();
	m_landingPadBlockArray.clear();
	m_currentBlock = NULL;
	m_unreachableBlock = NULL;
	m_catchFinallyFollowBlock = NULL;
	m_returnBlock = NULL;
	m_dynamicThrowBlock = NULL;
	m_emissionLockBlock = NULL;
	m_returnValueVariable = NULL;
	m_finallyRouteIdxVariable = NULL;
	m_regexCondStmt = NULL;
	m_emissionLockCount = 0;
	m_finallyRouteIdx = -1;
	m_sjljFrameCount = 0;
	m_sjljFrameArrayValue.clear();
	m_prevSjljFrameValue.clear();
}

void
ControlFlowMgr::captureFunctionCompileContext(FunctionCompileContext* context) {
	context->m_currentBlock = setCurrentBlock(NULL); // saves the debug location, too
	context->m_asyncBlockArray = std::move(m_asyncBlockArray);
	context->m_returnBlockArray = std::move(m_returnBlockArray);
	context->m_landingPadBlockArray = std::move(m_landingPadBlockArray);
	context->m_unreachableBlock = m_unreachableBlock;
	context->m_catchFinallyFollowBlock = m_catchFinallyFollowBlock;
	context->m_returnBlock = m_returnBlock;
	context->m_dynamicThrowBlock = m_dynamicThrowBlock;
	context->m_emissionLockBlock = m_emissionLockBlock;
	context->m_returnValueVariable = m_returnValueVariable;
	context->m_finallyRouteIdxVariable = m_finallyRouteIdxVariable;
	context->m_regexCondStmt = m_regexCondStmt;
	context->m_reactorBody = std::move(m_reactorBody);
	context->m_emissionLockCount = m_emissionLockCount;
	context->m_finallyRouteIdx = m_finallyRouteIdx;
	context->m_sjljFrameCount = m_sjljFrameCount;
	context->m_sjljFrameArrayValue = m_sjljFrameArrayValue;
	context->m_prevSjljFrameValue = m_prevSjljFrameValue;

	m_unreachableBlock = NULL;
	m_catchFinallyFollowBlock = NULL;
	m_returnBlock = NULL;
	m_dynamicThrowBlock = NULL;
	m_emissionLockBlock = NULL;
	m_returnValueVariable = NULL;
	m_finallyRouteIdxVariable = NULL;
	m_regexCondStmt = NULL;
	m_emissionLockCount = 0;
	m_finallyRouteIdx = -1;
	m_sjljFrameCount = 0;
	m_sjljFrameArrayValue.clear();
	m_prevSjljFrameValue.clear();
}

void
ControlFlowMgr::restoreFunctionCompileContext(FunctionCompileContext* context) {
	m_asyncBlockArray = std::move(context->m_asyncBlockArray);
	m_returnBlockArray = std::move(context->m_returnBlockArray);
	m_landingPadBlockArray = std::move(context->m_landingPadBlockArray);
	m_unreachableBlock = context->m_unreachableBlock;
	m_catchFinallyFollowBlock = context->m_catchFinallyFollowBlock;
	m_returnBlock = context->m_returnBlock;
	m_dynamicThrowBlock = context->m_dynamicThrowBlock;
	m_emissionLockBlock = context->m_emissionLockBlock;
	m_returnValueVariable = context->m_returnValueVariable;
	m_finallyRouteIdxVariable = context->m_finallyRouteIdxVariable;
	m_regexCondStmt = context->m_regexCondStmt;
	m_reactorBody = std::move(context->m_reactorBody);
	m_emissionLockCount = context->m_emissionLockCount;
	m_finallyRouteIdx = context->m_finallyRouteIdx;
	m_sjljFrameCount = context->m_sjljFrameCount;
	m_sjljFrameArrayValue = context->m_sjljFrameArrayValue;
	m_prevSjljFrameValue = context->m_prevSjljFrameValue;
	setCurrentBlock(context->m_currentBlock); // restores the insert point and the debug location
}

BasicBlock*
ControlFlowMgr::createBlock(
	const sl::StringRef& name,
	uint_t flags
) {
	BasicBlock* block = new BasicBlock(m_module, name, flags);
	if (m_module->hasCodeGen())
		block->m_llvmBlock = llvm::BasicBlock::Create(*m_module->getLlvmContext(), name >> toLlvm);

	m_blockList.insertTail(block);
	return block;
}

BasicBlock*
ControlFlowMgr::createAsyncBlock(Scope* scope) {
	BasicBlock* block = createBlock("async_block");
	block->m_flags |= BasicBlockFlag_Jumped | BasicBlockFlag_Reachable | BasicBlockFlag_AsyncLandingPad;
	block->m_landingPadScope = scope;
	m_landingPadBlockArray.append(block);
	m_asyncBlockArray.append(block);
	return block;
}

BasicBlock*
ControlFlowMgr::setCurrentBlock(BasicBlock* block) {
	if (m_currentBlock == block)
		return block;

	BasicBlock* prevCurrentBlock = m_currentBlock;
	m_currentBlock = block;

	if (!m_module->hasCodeGen())
		return prevCurrentBlock;

	if (prevCurrentBlock)
		prevCurrentBlock->m_llvmDebugLoc = m_module->m_llvmIrBuilder.getCurrentDebugLoc();

	if (!block)
		return prevCurrentBlock;

	if (!block->m_function) {
		Function* function = m_module->m_functionMgr.getCurrentFunction();
		ASSERT(function);

#if (LLVM_VERSION_MAJOR < 16)
		function->getLlvmFunction()->getBasicBlockList().push_back(block->m_llvmBlock);
#else
		function->getLlvmFunction()->insert(function->getLlvmFunction()->end(), block->m_llvmBlock);
#endif
		block->m_function = function;
	}

	m_module->m_llvmIrBuilder.setInsertPoint(block);

#if (LLVM_VERSION < 0x030700)
	bool hasDebugLoc = !block->m_llvmDebugLoc.isUnknown();
#else
	bool hasDebugLoc = (bool)block->m_llvmDebugLoc;
#endif

	if (hasDebugLoc)
		m_module->m_llvmIrBuilder.setCurrentDebugLoc(block->m_llvmDebugLoc);

	return prevCurrentBlock;
}

void
ControlFlowMgr::deleteUnreachableBlocks() {
	sl::Iterator<BasicBlock> it = m_blockList.getHead();
	while (it) {
		BasicBlock* block = *it++;
		if (block->m_flags & BasicBlockFlag_Reachable)
			continue;

		// llvm blocks may have uses even when they are actually unreachable,
		// and llvm doesn't like to delete values with uses.
		// hence, we'll simply leave used llvm blocks hanging until the
		// llvm::UnreachableBlockElim optimization pass

		if (block->m_llvmBlock->use_empty())
			if (block->m_function)
				block->m_llvmBlock->eraseFromParent();
			else
				delete block->m_llvmBlock;

		m_blockList.erase(block);
	}

	m_unreachableBlock = NULL;
	m_currentBlock = NULL;
}

#if (_JNC_DEBUG)
void
ControlFlowMgr::traceAllBlocks() {
	sl::Iterator<BasicBlock> it = m_blockList.getHead();
	for (; it; it++)
		m_module->m_operatorMgr.traceBlock(*it);
}
#endif

BasicBlock*
ControlFlowMgr::getUnreachableBlock() {
	if (m_unreachableBlock)
		return m_unreachableBlock;

	m_unreachableBlock = createBlock("unreachable_block");
	markUnreachable(m_unreachableBlock);
	return m_unreachableBlock;
}

BasicBlock*
ControlFlowMgr::getReturnBlock() {
	if (m_returnBlock)
		return m_returnBlock;

	m_returnBlock = createBlock("return_block");
	BasicBlock* prevBlock = setCurrentBlock(m_returnBlock);

	Function* function = m_module->m_functionMgr.getCurrentFunction();
	FunctionType* functionType = m_module->m_functionMgr.getCurrentFunctionType();

	if (function->getFunctionKind() == FunctionKind_AsyncSequencer) {
		Type* returnType = function->getAsyncLauncher()->getType()->getAsyncReturnType();
		Value returnValue = returnType->getTypeKind() == TypeKind_Void ?
			m_module->m_typeMgr.getPrimitiveType(TypeKind_Variant)->getZeroValue() :
			getReturnValueVariable();

		Function* retFunc = m_module->m_functionMgr.getStdFunction(StdFunc_AsyncRet);
		Value promiseValue = m_module->m_functionMgr.getPromiseValue();
		bool result = m_module->m_operatorMgr.callOperator(retFunc, promiseValue, returnValue);
		ASSERT(result);

		m_module->m_llvmIrBuilder.createRet();
	} else {
		Type* returnType = functionType->getReturnType();
		if (returnType->getTypeKind() == TypeKind_Void)
			m_module->m_llvmIrBuilder.createRet();
		else {
			Value returnValue;
			m_module->m_llvmIrBuilder.createLoad(getReturnValueVariable(), returnType, &returnValue);
			functionType->getCallConv()->ret(function, returnValue);
		}
	}

	ASSERT(m_currentBlock == m_returnBlock);
	m_returnBlock->m_flags |= BasicBlockFlag_Return;
	m_returnBlockArray.append(m_returnBlock);
	setCurrentBlock(prevBlock);
	return m_returnBlock;
}

Variable*
ControlFlowMgr::getReturnValueVariable() {
	if (m_returnValueVariable)
		return m_returnValueVariable;

	Function* function = m_module->m_functionMgr.getCurrentFunction();
	Type* returnType = function->getFunctionKind() == FunctionKind_AsyncSequencer ?
		function->getAsyncLauncher()->getType()->getAsyncReturnType() :
		m_module->m_functionMgr.getCurrentFunctionType()->getReturnType();

	ASSERT(returnType->getTypeKind() != TypeKind_Void);

	BasicBlock* prevBlock = setCurrentBlock(function->getPrologueBlock());
	m_returnValueVariable = m_module->m_variableMgr.createSimpleStackVariable("savedReturnValue", returnType);
	setCurrentBlock(prevBlock);
	return m_returnValueVariable;
}

void
ControlFlowMgr::markUnreachable(BasicBlock* block) {
	if (!m_module->hasCodeGen())
		return;

	ASSERT(block->isEmpty() && block->m_flags == 0);
	BasicBlock* prevCurrentBlock = setCurrentBlock(block);
	m_module->m_llvmIrBuilder.createUnreachable();
	setCurrentBlock(prevCurrentBlock);
}

// unreachable code starts in the unreachable block, but might end in another one (e.g. in an async block after await)

void
ControlFlowMgr::leaveUnreachableCode(BasicBlock* followBlock) {
	if (m_module->hasCodeGen() && m_currentBlock && !m_currentBlock->hasTerminator())
		m_module->m_llvmIrBuilder.createUnreachable();

	setCurrentBlock(followBlock);
}

void
ControlFlowMgr::jump(
	BasicBlock* block,
	BasicBlock* followBlock
) {
	block->m_flags |= BasicBlockFlag_Jumped | (m_currentBlock->m_flags & BasicBlockFlag_Reachable);

	if (m_module->hasCodeGen())
		m_module->m_llvmIrBuilder.createBr(block);

	if (!followBlock)
		followBlock = getUnreachableBlock();

	setCurrentBlock(followBlock);
}

void
ControlFlowMgr::follow(BasicBlock* block) {
	if (m_module->hasCodeGen() && !m_currentBlock->hasTerminator()) {
		m_module->m_llvmIrBuilder.createBr(block);
		block->m_flags |= BasicBlockFlag_Jumped | (m_currentBlock->m_flags & BasicBlockFlag_Reachable);
	}

	setCurrentBlock(block);
}

bool
ControlFlowMgr::conditionalJump(
	const Value& value,
	BasicBlock* thenBlock,
	BasicBlock* elseBlock,
	BasicBlock* followBlock
) {
	Value boolValue;
	bool result = m_module->m_operatorMgr.castOperator(value, TypeKind_Bool1, &boolValue);
	if (!result)
		return false;

	uint_t reachableFlag = m_currentBlock->m_flags & BasicBlockFlag_Reachable;
	thenBlock->m_flags |= BasicBlockFlag_Jumped | reachableFlag;
	elseBlock->m_flags |= BasicBlockFlag_Jumped | reachableFlag;

	if (m_module->hasCodeGen())
		m_module->m_llvmIrBuilder.createCondBr(boolValue, thenBlock, elseBlock);

	if (!followBlock)
		followBlock = thenBlock;

	setCurrentBlock(followBlock);
	return true;
}

bool
ControlFlowMgr::breakJump(size_t level) {
	Scope* targetScope = m_module->m_namespaceMgr.findBreakScope(level);
	if (!targetScope)
		return err::fail("illegal break");

	escapeScope(targetScope, targetScope->m_breakBlock, false);
	return true;
}

bool
ControlFlowMgr::checkDynamicLayoutState(
	Scope* layoutScope,
	bool canAwait
) {
	// a single load & compare on the fast path; after an add, the only state to await is
	// AwaitSize (AwaitChar is only set by asyncScanTo, which is awaited explicitly)

	ASSERT(layoutScope && layoutScope->m_dynamicLayoutStmt);

	if (!m_module->hasCodeGen())
		return true;

	DynamicLayoutStmt* stmt = layoutScope->m_dynamicLayoutStmt;
	if (!stmt->m_stopBlock)
		stmt->m_stopBlock = createBlock("dylayout_stop");

	BasicBlock* escapeBlock = createBlock("dylayout_stop_escape");
	BasicBlock* followBlock = createBlock("dylayout_follow");
	OperatorMgr* operatorMgr = &m_module->m_operatorMgr;
	Value stateValue;
	Value condValue;

	m_module->disableAccessChecks();

	bool result =
		operatorMgr->memberOperator(stmt->m_layoutValue, "m_state", &stateValue) &&
		operatorMgr->prepareOperand(&stateValue); // enum -> int

	if (!result) {
		m_module->enableAccessChecks();
		return false;
	}

	Type* stateType = stateValue.getType();
	Value stoppedValue(DynamicLayoutState_Stopped, stateType);

	if (!canAwait) {
		result =
			operatorMgr->binaryOperator(BinOpKind_Eq, stateValue, stoppedValue, &condValue) &&
			conditionalJump(condValue, escapeBlock, followBlock);
	} else {
		ASSERT(m_module->m_functionMgr.getCurrentFunction()->getFunctionKind() == FunctionKind_AsyncSequencer);

		BasicBlock* slowBlock = createBlock("dylayout_slow");
		BasicBlock* awaitBlock = createBlock("dylayout_await");
		BasicBlock* noAwaitBlock = createBlock("dylayout_no_await");
		Value isStoppedValue;
		Value promiseValue;

		result =
			operatorMgr->binaryOperator(BinOpKind_Ne, stateValue, Value((int64_t)DynamicLayoutState_Normal, stateType), &condValue) &&
			conditionalJump(condValue, slowBlock, followBlock) &&
			operatorMgr->binaryOperator(BinOpKind_Eq, stateValue, stoppedValue, &isStoppedValue) &&
			operatorMgr->binaryOperator(BinOpKind_Eq, stateValue, Value(DynamicLayoutState_AwaitSize, stateType), &condValue) &&
			conditionalJump(condValue, awaitBlock, noAwaitBlock) &&
			operatorMgr->memberOperator(stmt->m_layoutValue, "m_promise", &promiseValue) &&
			operatorMgr->awaitOperator(promiseValue) &&
			operatorMgr->memberOperator(stmt->m_layoutValue, "m_state", &stateValue) && // resume() may have stopped it
			operatorMgr->prepareOperand(&stateValue) &&
			operatorMgr->binaryOperator(BinOpKind_Eq, stateValue, stoppedValue, &condValue) &&
			conditionalJump(condValue, escapeBlock, followBlock) &&
			(setCurrentBlock(noAwaitBlock), true) && // no await -- the state hasn't changed
			conditionalJump(isStoppedValue, escapeBlock, followBlock);
	}

	m_module->enableAccessChecks();

	if (!result)
		return false;

	escapeScope(layoutScope->getParentScope(), stmt->m_stopBlock, false); // the stop block follows the dylayout
	setCurrentBlock(followBlock);
	return true;
}

bool
ControlFlowMgr::continueJump(size_t level) {
	Scope* targetScope = m_module->m_namespaceMgr.findContinueScope(level);
	if (!targetScope)
		return err::fail("illegal continue");

	escapeScope(targetScope, targetScope->m_continueBlock, false);
	return true;
}

void
ControlFlowMgr::escapeScope(
	Scope* targetScope,
	BasicBlock* targetBlock,
	bool isThrow
) {
	if (!m_module->hasCodeGen())
		return;

	size_t routeIdx = ++m_finallyRouteIdx;

	BasicBlock* firstFinallyBlock = NULL;
	BasicBlock* prevFinallyBlock = NULL;

	Scope* outerGroupScope = NULL; // the outermost escaped group of the current dylayout

	Scope* scope = m_module->m_namespaceMgr.getCurrentScope();
	while (scope && scope != targetScope) {
		if (scope->m_flags & ScopeFlag_FinallyAhead) {
			ASSERT(scope->m_finallyBlock);

			if (!firstFinallyBlock) {
				firstFinallyBlock = scope->m_finallyBlock;
			} else {
				ASSERT(prevFinallyBlock);
				prevFinallyBlock->m_finallyRouteMap[routeIdx] = scope->m_finallyBlock;
			}

			prevFinallyBlock = scope->m_finallyBlock;
		}

		if (scope->m_flags & ScopeFlag_DynamicGroup)
			outerGroupScope = scope;
		else if (scope->m_dynamicLayoutStmt && outerGroupScope) {
			bool result = m_module->m_operatorMgr.closeDynamicGroups(
				scope->m_dynamicLayoutStmt,
				outerGroupScope->m_dynamicGroupLevel,
				isThrow
			);

			ASSERT(result);
			outerGroupScope = NULL;
		}

		scope = scope->getParentScope();
	}

	if (outerGroupScope) { // the target is inside the dylayout
		if (scope)
			scope = m_module->m_namespaceMgr.findDynamicLayoutScope(scope);

		if (!scope) {
			TRACE("-- WARNING: dynamic layout scope not found (broken scope structure)");
		} else {
			bool result = m_module->m_operatorMgr.closeDynamicGroups(
				scope->m_dynamicLayoutStmt,
				outerGroupScope->m_dynamicGroupLevel,
				isThrow
			);

			ASSERT(result);
		}
	}

	if (!targetBlock) { // escape before normal return
		ASSERT(!firstFinallyBlock); // if we have finally then we return via return-block

		scope = m_module->m_namespaceMgr.getCurrentScope();
		if (scope->m_sjljFrameIdx != -1)
			setSjljFrame(-1);

		return;
	}

	markLandingPad(targetBlock, targetScope, BasicBlockFlag_EscapeScopeLandingPad);

	if (!firstFinallyBlock) {
		jump(targetBlock);
		return;
	}

	prevFinallyBlock->m_finallyRouteMap[routeIdx] = targetBlock;

	Variable* routeIdxVariable = getFinallyRouteIdxVariable();
	Value routeIdxValue(routeIdx, m_module->m_typeMgr.getPrimitiveType(TypeKind_IntPtr));
	m_module->m_llvmIrBuilder.createStore(routeIdxValue, routeIdxVariable);

	jump(firstFinallyBlock);
}

void
ControlFlowMgr::asyncRet(BasicBlock* nextBlock) {
	if (nextBlock) {
		ASSERT(m_module->m_namespaceMgr.getCurrentScope()->m_sjljFrameIdx != -1);
		setSjljFrame(-1);
	}

	m_module->m_llvmIrBuilder.createRet();

	ASSERT(!(m_currentBlock->m_flags & BasicBlockFlag_Return) || m_currentBlock == m_unreachableBlock);
	m_currentBlock->m_flags |= BasicBlockFlag_Return;
	m_returnBlockArray.append(m_currentBlock);
	setCurrentBlock(nextBlock ? nextBlock : getUnreachableBlock());
}

bool
ControlFlowMgr::ret(
	const Value& value,
	bool isThrow
) {
	Function* function = m_module->m_functionMgr.getCurrentFunction();
	ASSERT(function);

	bool isAsync = function->getFunctionKind() == FunctionKind_AsyncSequencer;
	FunctionType* functionType = m_module->m_functionMgr.getCurrentFunctionType();

	Type* returnType = isAsync ?
		function->getAsyncLauncher()->getType()->getAsyncReturnType() :
		functionType->getReturnType();

	Scope* scope = m_module->m_namespaceMgr.getCurrentScope();
	ASSERT(scope);

	if (!value) {
		if (returnType->getTypeKind() != TypeKind_Void)
			return err::fail(
				"function '%s' must return '%s' value",
				function->getItemName().sz(),
				returnType->getTypeString().sz()
			);

		if ((scope->m_flags & ScopeFlag_Finalizable) || isAsync) {
			escapeScope(function->getScope(), getReturnBlock(), isThrow);
			return true;
		}

		escapeScope(NULL, NULL, isThrow);

		if (m_module->hasCodeGen())
			m_module->m_llvmIrBuilder.createRet();
	} else {
		if (returnType->getTypeKind() == TypeKind_Void)
			return err::fail(
				"void function '%s' returning '%s' value",
				function->getItemName().sz(),
				value.getType()->getTypeString().sz()
			);

		Value returnValue;
		bool result = m_module->m_operatorMgr.castOperator(value, returnType, &returnValue);
		if (!result)
			return false;

		if (isAsync && (functionType->getFlags() & FunctionTypeFlag_AsyncErrorCode))
			checkErrorCode(
				returnValue,
				returnType,
				((AsyncSequencerFunction*)function)->getCatchBlock()
			);

		if ((scope->getFlags() & ScopeFlag_Finalizable) || isAsync) {
			if (!m_module->hasCodeGen())
				return true;

			m_module->m_llvmIrBuilder.createStore(returnValue, getReturnValueVariable());
			escapeScope(function->getScope(), getReturnBlock(), isThrow);
			return true;
		}

		escapeScope(NULL, NULL, isThrow);

		if (m_module->hasCodeGen())
			functionType->getCallConv()->ret(function, returnValue);
	}

	ASSERT(!(m_currentBlock->m_flags & BasicBlockFlag_Return) || m_currentBlock == m_unreachableBlock);
	m_currentBlock->m_flags |= BasicBlockFlag_Return;
	m_returnBlockArray.append(m_currentBlock);
	setCurrentBlock(getUnreachableBlock());
	return true;
}

bool
ControlFlowMgr::checkReturn() {
	if (!m_module->hasCodeGen() || m_currentBlock->hasTerminator())
		return true;

	Function* function = m_module->m_functionMgr.getCurrentFunction();
	Type* returnType;

	if (function->getFunctionKind() == FunctionKind_AsyncSequencer) {
		function = function->getAsyncLauncher();
		returnType = function->getType()->getAsyncReturnType();
	} else {
		returnType = m_module->m_functionMgr.getCurrentFunctionType()->getReturnType();
	}

	if (!(m_currentBlock->m_flags & BasicBlockFlag_Reachable))
		m_module->m_llvmIrBuilder.createUnreachable(); // just to make LLVM happy
	else if (returnType->getTypeKind() == TypeKind_Void)
		ret();
	else if (m_returnBlockArray.isEmpty()) {
		return err::fail(
			"function '%s' must return '%s' value",
			function->getItemName().sz(),
			returnType->getTypeString().sz()
		);
	} else {
		return err::fail(
			"not all control paths in function '%s' return a value",
			function->getItemName().sz()
		);
	}

	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
