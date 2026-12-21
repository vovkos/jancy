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

#include "jnc_ct_Namespace.h"
#include "jnc_ct_Value.h"
#include "jnc_ct_LlvmIrInsertPoint.h"
#include "jnc_ct_Function.h"

namespace jnc {
namespace ct {

class BasicBlock;
class Variable;
class GcShadowStackFrameMap;

//..............................................................................

struct ScopeExtension {
	virtual
	~ScopeExtension() {}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct TryExpr: ScopeExtension {
	TryExpr* m_prevTryExpr;
	BasicBlock* m_prevCatchBlock;
	BasicBlock* m_catchBlock;
	sl::BoxList<PhiEdge> m_phiEdgeList;
	size_t m_sjljFrameIdx;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

struct DynamicLayoutStmt: ScopeExtension {
	Value m_layoutValue;            // jnc.DynamicLayout
	Variable* m_groupDepthVariable; // group depth on entry (groups are closed by depth)
	BasicBlock* m_stopBlock;        // escape target on a sink stop (follows the dylayout)
	size_t m_groupLevel;            // the current group nesting (compile-time)
	BasicBlock* m_structBlock;      // where the last struct section was added
	sl::Array<Value> m_offsetValueArray; // struct section offsets (by m_dynamicLayoutStructSectionId)
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

enum ScopeFlag {
	ScopeFlag_Function       = 0x00000100,
	ScopeFlag_Unsafe         = 0x00000200,
	ScopeFlag_Nested         = 0x00000400,
	ScopeFlag_Else           = 0x00000800,
	ScopeFlag_Try            = 0x00001000,
	ScopeFlag_Catch          = 0x00002000,
	ScopeFlag_Finally        = 0x00004000,
	ScopeFlag_CatchAhead     = 0x00020000,
	ScopeFlag_FinallyAhead   = 0x00040000,
	ScopeFlag_Finalizable    = 0x00100000, // scope or one of its parents has finally
	ScopeFlag_Disposable     = 0x00200000, // this scope contains disposable variables
	ScopeFlag_HasCatch       = 0x00400000, // this scope or some of its parents have catch
	ScopeFlag_FrameMapReady  = 0x00800000, // gc shadow stack frame map for this scope is ready (can be NULL)
	ScopeFlag_DynamicGroup   = 0x01000000, // this scope is a dynamic layout group (close on escape)
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class Scope: public ModuleItemWithNamespace<> {
	friend class NamespaceMgr;
	friend class ControlFlowMgr;
	friend class FunctionMgr;
	friend class Parser;

protected:
	Function* m_function;
	Variable* m_disposeLevelVariable;
	sl::Array<Variable*> m_disposableVariableArray;
	llvm::DIScope_vn m_llvmDiScope;

public:
	BasicBlock* m_breakBlock;
	BasicBlock* m_continueBlock;
	BasicBlock* m_catchBlock;
	BasicBlock* m_finallyBlock;
	TryExpr* m_tryExpr;
	DynamicLayoutStmt* m_dynamicLayoutStmt;
	size_t m_dynamicGroupLevel; // for dynamic groups: the number of enclosing groups in the same dylayout
	size_t m_sjljFrameIdx;

	LlvmIrInsertPoint m_gcShadowStackFrameMapInsertPoint;
	GcShadowStackFrameMap* m_gcShadowStackFrameMap;
	Variable* m_firstStackVariable; // we have to set frame map BEFORE the very first stack variable lift point
	Variable* m_regexMatchVariable; // for getting regex groups via $0, $1, etc

public:
	Scope();

	Function*
	getFunction() {
		return m_function;
	}

	Scope*
	getParentScope();

	GcShadowStackFrameMap*
	findGcShadowStackFrameMap();

	Variable*
	getDisposeLevelVariable() {
		return m_disposeLevelVariable;
	}

	const sl::Array<Variable*>&
	getDisposableVariableArray() {
		return m_disposableVariableArray;
	}

	size_t
	addDisposableVariable(Variable* variable) {
		m_disposableVariableArray.append(variable);
		return m_disposableVariableArray.getCount();
	}

	llvm::DIScope_vn
	getLlvmDiScope() {
		return m_llvmDiScope;
	}

	bool
	canCatch() {
		return m_tryExpr != NULL || (m_flags & ScopeFlag_HasCatch);
	}

	bool
	canStaticThrow() {
		return canCatch() || (m_function->getType()->getFlags() & FunctionTypeFlag_ErrorCode);
	}

	BasicBlock*
	getCatchBlock() {
		return m_catchBlock;
	}

protected:
	virtual
	sl::StringRef
	createLinkId() {
		return sl::StringRef();
	}

	virtual
	sl::StringRef
	createItemString(size_t index);

	virtual
	bool
	parseBody() {
		ASSERT(false);
		return true;
	}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
Scope::Scope() {
	m_itemKind = ModuleItemKind_Scope;
	m_namespaceKind = NamespaceKind_Scope;
	m_namespaceStatus = NamespaceStatus_Ready;
	m_function = NULL;
	m_breakBlock = NULL;
	m_continueBlock = NULL;
	m_catchBlock = NULL;
	m_finallyBlock = NULL;
	m_tryExpr = NULL;
	m_dynamicLayoutStmt = NULL;
	m_dynamicGroupLevel = 0;
	m_firstStackVariable = NULL;
	m_regexMatchVariable = NULL;
	m_disposeLevelVariable = NULL;
	m_gcShadowStackFrameMap = NULL;
	m_sjljFrameIdx = -1;
}

inline
Scope*
Scope::getParentScope() {
	if (!m_parentNamespace || m_parentNamespace->getNamespaceKind() != NamespaceKind_Scope)
		return NULL;

	Scope* scope = static_cast<Scope*>(m_parentNamespace);
	return scope->m_function == m_function ? scope : NULL;
}

//..............................................................................

} // namespace ct
} // namespace jnc
