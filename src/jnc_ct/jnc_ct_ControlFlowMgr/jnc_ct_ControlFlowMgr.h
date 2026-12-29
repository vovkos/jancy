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

#include "jnc_ct_Value.h"
#include "jnc_ct_BasicBlock.h"
#include "jnc_ct_StructType.h"
#include "jnc_ct_ReactorClassType.h"

namespace jnc {
namespace ct {

class FunctionType;
struct TryExpr;
struct FunctionCompileContext;

//..............................................................................

struct RegexCondStmt {
	uint_t m_regexFlags;
	uint_t m_attrRegexFlagMask;
	uint_t m_prevPragmaRegexFlags;
	uint_t m_prevPragmaRegexFlagMask;

	RegexCondStmt();
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
RegexCondStmt::RegexCondStmt() {
	m_regexFlags = 0;
	m_attrRegexFlagMask = 0;
	m_prevPragmaRegexFlags = 0;
	m_prevPragmaRegexFlagMask = 0;
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct ReactiveStmt {
	size_t m_reactionIdx;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct IfStmt:
	RegexCondStmt,
	ReactiveStmt {
	BasicBlock* m_thenBlock;
	BasicBlock* m_elseBlock;
	BasicBlock* m_followBlock;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct SwitchStmt: ReactiveStmt {
	Value m_value;
	BasicBlock* m_switchBlock;
	BasicBlock* m_defaultBlock;
	BasicBlock* m_followBlock;
	sl::SimpleHashTable<int64_t, BasicBlock*> m_caseMap;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct RegexSwitchStmt:
	RegexCondStmt,
	ReactiveStmt {
	Value m_textValue;       // string_t
	Value m_regexStateValue;
	re2::Regex m_regex;
	sl::StringRef m_execMethodName;
	BasicBlock* m_switchBlock;
	BasicBlock* m_defaultBlock;
	BasicBlock* m_followBlock;
	sl::SimpleHashTable<int64_t, BasicBlock*> m_caseMap;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct WhileStmt: RegexCondStmt {
	BasicBlock* m_conditionBlock;
	BasicBlock* m_bodyBlock;
	BasicBlock* m_followBlock;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct DoStmt {
	BasicBlock* m_conditionBlock;
	BasicBlock* m_bodyBlock;
	BasicBlock* m_followBlock;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct ForStmt: RegexCondStmt {
	Scope* m_scope;
	BasicBlock* m_conditionBlock;
	BasicBlock* m_bodyBlock;
	BasicBlock* m_loopBlock;
	BasicBlock* m_followBlock;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct OnceStmt {
	Variable* m_flagVariable;
	BasicBlock* m_followBlock;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// if the condition is constant, there are no branches (and no phi block):
// the selected operand goes to the current block, the other one is discarded

struct ConditionalExpr {
	ConstBool m_condition;
	BasicBlock* m_thenBlock;
	BasicBlock* m_elseBlock;
	BasicBlock* m_phiBlock;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// same here: if the first operand is constant, the second one goes to the current block or is discarded

struct LogicalExpr {
	ConstBool m_condition; // the first operand
	BasicBlock* m_opBlock1;
	BasicBlock* m_opBlock2;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct ReactorBody {
	sl::Array<BasicBlock*> m_reactionBlockArray;
	ReactorClassType* m_reactorType;
	BasicBlock* m_switchBlock;
	BasicBlock* m_bodyBlock;
	BasicBlock* m_followBlock;
	BasicBlock* m_reactionBlock;
	llvm::Instruction* m_llvmReactionInst;
	Value m_reactionIdxValue;
	Value m_userDataValue;
	size_t m_reactionBindingCount;
};

//..............................................................................

class ControlFlowMgr {
	friend class Module;
	friend class OperatorMgr;

protected:
	Module* m_module;

	sl::List<BasicBlock> m_blockList;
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

public:
	ControlFlowMgr();

	Module*
	getModule() {
		return m_module;
	}

	RegexCondStmt*
	getRegexCondStmt() {
		return m_regexCondStmt;
	}

	void
	clear();

	// emission lock

	bool
	isEmissionLocked() {
		return m_emissionLockCount != 0;
	}

	void
	lockEmission();

	void
	unlockEmission();

	// reactors

	bool
	isReactor() {
		return (bool)m_reactorBody;
	}

	std::unique_ptr<ReactorBody>
	setCurrentReactor(std::unique_ptr<ReactorBody>&& reactorBody) { // for switching parse context
		return std::exchange(m_reactorBody, std::move(reactorBody));
	}

	ReactorClassType*
	getReactorType() {
		ASSERT(m_reactorBody);
		return m_reactorBody->m_reactorType;
	}

	void
	enterReactor(
		ReactorClassType* reactorType,
		const Value& reactionIdxValue
	);

	bool
	leaveReactor();

	size_t
	getReactionIdx() {
		ASSERT(m_reactorBody);
		return m_reactorBody->m_reactionBlockArray.getCount();
	}

	bool
	isReactiveExpression() {
		return m_reactorBody && m_reactorBody->m_reactionBlock != NULL;
	}

	void
	enterReactiveExpression();

	size_t
	finalizeReactiveExpression() { // returns reaction index or -1 if non reactive
		return isReactor() ? finalizeReactiveExpressionImpl() : -1;
	}

	void
	finalizeReactiveExpressionStmt();

	void
	finalizeReactiveStmt(size_t reactionIdx);

	void
	finalizeReaction(size_t reactionIdx);

	Function*
	createOnEventHandler(
		const lex::LineCol& pos,
		const sl::RcArrayRef<FunctionArg*>& argArray
	);

	bool
	addOnEventBindings(
		Function* handler,
		const sl::BoxList<Value>& valueList
	);

	// blocks

	BasicBlock*
	createBlock(
		const sl::StringRef& name,
		uint_t flags = 0
	);

	BasicBlock*
	createAsyncBlock(Scope* scope);

	BasicBlock*
	getCurrentBlock() {
		return m_currentBlock;
	}

	BasicBlock*
	setCurrentBlock(BasicBlock* block); // returns prev

	void
	markUnreachable(BasicBlock* block);

	void
	leaveUnreachableCode(BasicBlock* followBlock);

	void
	markLandingPad(
		BasicBlock* block,
		Scope* scope,
		uint_t flags
	);

	void
	deleteUnreachableBlocks();

#if (_JNC_DEBUG)
	void
	traceAllBlocks();
#endif

	const sl::Array<BasicBlock*>&
	getAsyncBlockArray() {
		return m_asyncBlockArray;
	}

	void
	takeAsyncBlockArray(sl::Array<BasicBlock*>* array) {
		*array = std::move(m_asyncBlockArray);
	}

	const sl::Array<BasicBlock*>&
	getReturnBlockArray() {
		return m_returnBlockArray;
	}

	const sl::Array<BasicBlock*>&
	getLandingPadBlockArray() {
		return m_landingPadBlockArray;
	}

	void
	finalizeFunction();

	void
	captureFunctionCompileContext(FunctionCompileContext* context);

	void
	restoreFunctionCompileContext(FunctionCompileContext* context);

	// jumps

	void
	jump(
		BasicBlock* block,
		BasicBlock* followBlock = NULL
	);

	void
	follow(BasicBlock* block);

	bool
	conditionalJump(
		const Value& value,
		BasicBlock* thenBlock,
		BasicBlock* elseBlock,
		BasicBlock* followBlock = NULL // if NULL then follow with pThenBlock
	);

	bool
	breakJump(size_t level);

	// after a dynamic layout operation: awaits more data (if canAwait) and escapes
	// to the end of dylayout if a sink has stopped the layout

	bool
	checkDynamicLayoutState(
		Scope* layoutScope,
		bool canAwait
	);

	bool
	continueJump(size_t level);

	bool
	ret(
		const Value& value,
		bool isThrow = false
	);

	bool
	ret() {
		return ret(Value());
	}

	void
	asyncRet(BasicBlock* nextBlock);

	bool
	checkReturn();

	// exception handling

	TryExpr*
	beginTryOperator();

	bool
	endTryOperator(
		TryExpr* tryExpr,
		Value* value
	);

	void
	throwException(const Value& value);

	void
	throwException() {
		throwException(Value());
	}

	void
	checkErrorCode(
		const Value& returnValue,
		Type* returnType,
		BasicBlock* throwBlock = NULL
	);

	// returns the block the longjmp edge arrives from (different on win vs POSIX)

	BasicBlock*
	setJmp(
		BasicBlock* catchBlock,
		size_t sjljFrameIdx
	);

	void
	setJmpFinally(
		BasicBlock* finallyBlock,
		size_t sjljFrameIdx
	);

	void
	finalizeTryScope(Scope* scope);

	bool
	catchLabel(const lex::LineCol& pos);

	void
	finalizeCatchScope(Scope* scope);

	bool
	finallyLabel(const lex::LineCol& pos);

	void
	finalizeFinallyScope(Scope* scope);

	void
	finalizeDisposableScope(Scope* scope);

	bool
	disposeVariable(Variable* variable);

	// if stmt

	void
	ifStmt_Create(
		IfStmt* stmt,
		PragmaConfig* pragmaConfig,
		AttributeBlock* attributeBlock
	);

	bool
	ifStmt_Condition(
		IfStmt* stmt,
		const Value& value,
		const lex::LineCol& pos
	);

	void
	ifStmt_Else(
		IfStmt* stmt,
		const lex::LineCol& pos
	);

	void
	ifStmt_Follow(
		IfStmt* stmt,
		PragmaConfig* pragmaConfig
	);

	// switch stmt

	void
	switchStmt_Create(SwitchStmt* stmt);

	bool
	switchStmt_Condition(
		SwitchStmt* stmt,
		const Value& value,
		const lex::LineCol& pos
	);

	bool
	switchStmt_Case(
		SwitchStmt* stmt,
		int64_t value,
		const lex::LineCol& pos,
		uint_t scopeFlags
	);

	bool
	switchStmt_Default(
		SwitchStmt* stmt,
		const lex::LineCol& pos,
		uint_t scopeFlags
	);

	void
	switchStmt_Follow(SwitchStmt* stmt);

	// regex switch stmt

	void
	regexSwitchStmt_Create(
		RegexSwitchStmt* stmt,
		PragmaConfig* pragmaConfig,
		AttributeBlock* attributeBlock
	);

	bool
	regexSwitchStmt_Condition(
		RegexSwitchStmt* stmt,
		const Value& value1,
		const Value& value2,
		const lex::LineCol& pos
	);

	bool
	regexSwitchStmt_Case(
		RegexSwitchStmt* stmt,
		const sl::StringRef& regexSource,
		const lex::LineCol& pos,
		uint_t scopeFlags
	);

	bool
	regexSwitchStmt_Default(
		RegexSwitchStmt* stmt,
		const lex::LineCol& pos,
		uint_t scopeFlags
	);

	bool
	regexSwitchStmt_Finalize(
		RegexSwitchStmt* stmt,
		PragmaConfig* pragmaConfig
	);

	// while stmt

	bool
	whileStmt_Create(
		WhileStmt* stmt,
		PragmaConfig* pragmaConfig,
		AttributeBlock* attributeBlock
	);

	bool
	whileStmt_Condition(
		WhileStmt* stmt,
		const Value& value,
		const lex::LineCol& pos
	);

	void
	whileStmt_Follow(
		WhileStmt* stmt,
		PragmaConfig* pragmaConfig
	);

	// do stmt

	bool
	doStmt_Create(DoStmt* stmt);

	void
	doStmt_PreBody(
		DoStmt* stmt,
		const lex::LineCol& pos
	);

	void
	doStmt_PostBody(DoStmt* stmt);

	bool
	doStmt_Condition(
		DoStmt* stmt,
		const Value& value
	);

	// for stmt

	bool
	forStmt_Create(
		ForStmt* stmt,
		PragmaConfig* pragmaConfig,
		AttributeBlock* attributeBlock
	);

	void
	forStmt_PreInit(
		ForStmt* stmt,
		const lex::LineCol& pos
	);

	void
	forStmt_NoCondition(ForStmt* stmt);

	void
	forStmt_PreCondition(ForStmt* stmt);

	bool
	forStmt_PostCondition(
		ForStmt* stmt,
		const Value& value
	);

	void
	forStmt_PreLoop(ForStmt* stmt);

	void
	forStmt_PostLoop(ForStmt* stmt);

	void
	forStmt_PreBody(ForStmt* stmt);

	void
	forStmt_PostBody(
		ForStmt* stmt,
		PragmaConfig* pragmaConfig
	);

	// once stmt

	bool
	onceStmt_Create(
		OnceStmt* stmt,
		const lex::LineCol& pos,
		StorageKind storageKind = StorageKind_Static
	);

	void
	onceStmt_Create(
		OnceStmt* stmt,
		Variable* flagVariable
	);

	bool
	onceStmt_PreBody(
		OnceStmt* stmt,
		const lex::LineCol& pos
	);

	void
	onceStmt_PostBody(OnceStmt* stmt);

	// conditional & logical expressions

	bool
	conditionalExpr_Condition(
		ConditionalExpr* expr,
		const Value& value
	);

	void
	conditionalExpr_Else(ConditionalExpr* expr);

	bool
	logicalExpr_Op2(
		LogicalExpr* expr,
		BinOpKind opKind,
		const Value& opValue1
	);

	// finally

	Variable*
	getFinallyRouteIdxVariable();

	// stmts with regex conditions

	void
	setRegexFlags(
		RegexCondStmt* stmt,
		PragmaConfig* pragmaConfig,
		AttributeBlock* attributeBlock,
		uint_t defaultAnchorFlags = 0
	);

	void
	restoreRegexFlags(
		RegexCondStmt* stmt,
		PragmaConfig* pragmaConfig
	);

protected:
	// isThrow: escaping on a static throw -- closing dynamic groups must not throw again

	void
	escapeScope(
		Scope* targetScope,
		BasicBlock* targetBlock,
		bool isThrow
	);

	BasicBlock*
	getUnreachableBlock();

	BasicBlock*
	getReturnBlock();

	BasicBlock*
	getDynamicThrowBlock();

	Variable*
	getReturnValueVariable();

	void
	normalFinallyFlow(BasicBlock* finallyBlock);

	void
	preCreateSjljFrameArray();

	void
	finalizeSjljFrameArray();

	void
	setSjljFrame(size_t index);

	size_t
	finalizeReactiveExpressionImpl();
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
void
ControlFlowMgr::finalizeReactiveExpressionStmt() {
	size_t reactionIdx = finalizeReactiveExpression();
	if (reactionIdx != -1)
		finalizeReaction(reactionIdx);
}

//..............................................................................

} // namespace ct
} // namespace jnc
