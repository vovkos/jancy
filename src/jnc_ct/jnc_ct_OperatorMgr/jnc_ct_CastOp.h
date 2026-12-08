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

namespace jnc {
namespace ct {

class FunctionType;
class FunctionPtrType;

//..............................................................................

// ordered from the worst to the best

enum CastKind {
	CastKind_None,
	CastKind_Dynamic,
	CastKind_Explicit,
	CastKind_ImplicitLossyFuntionCall, // only for function pointers
	CastKind_ImplicitCrossFamily,
	CastKind_ImplicitCrossConst,
	CastKind_Implicit,
	CastKind_Identity,
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

CastKind
calcCastKindFromConstCast(
	ConstKind srcConstKind,
	ConstKind dstConstKind
);

void
setCastError(
	const Value& opValue,
	Type* type,
	CastKind castKind = CastKind_None
);

void
setUnsafeCastError(
	Type* srcType,
	Type* dstType
);

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// these are sometimes needed for inlining casts before jnc_Module.h is included

bool
castOperator(
	Module* module,
	const Value& opValue,
	Type* type,
	Value* resultValue
);

inline
bool
castOperator(
	Module* module,
	Value* opValue,
	Type* type
) {
	return castOperator(module, *opValue, type, opValue);
}

//..............................................................................

class CastOperator {
	friend class OperatorMgr;

protected:
	Module* m_module;
	uint_t m_opFlags;

public:
	CastOperator();

	Module*
	getModule() {
		return m_module;
	}

	int
	getOpFlags() {
		return m_opFlags;
	}

	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	) = 0;

	virtual
	bool
	constCast(
		const Value& opValue,
		Type* type,
		void* dst
	) {
		ASSERT(false);
		return err::fail(err::SystemErrorCode_NotImplemented);
	}

	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	) {
		ASSERT(false);
		return err::fail(err::SystemErrorCode_NotImplemented);
	}

	virtual
	bool
	cast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);

protected:
	bool
	constCastImpl(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);

	// const -> non-const pointer casts are only permitted in unsafe regions
	bool
	checkConstCast(
		Type* srcType,
		Type* dstType
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
bool
CastOperator::constCastImpl(
	const Value& opValue,
	Type* type,
	Value* resultValue
) {
	char buffer[256];
	sl::Array<char> constData(mem::StorageKind_Transient, buffer, sizeof(buffer));
	constData.setCount(type->getSize());

	bool result = constCast(opValue, type, constData.p());
	if (!result)
		return false;

	resultValue->createConst(constData, type);
	return true;
}

//..............................................................................

// fail by default

class Cast_Default: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	) {
		return CastKind_None;
	}

	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	) {
		setCastError(opValue, type);
		return false;
	}
};

//..............................................................................

// we keep typedef shadows during code-assist

class Cast_Typedef: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	);

	virtual
	bool
	constCast(
		const Value& opValue,
		Type* type,
		void* dst
	);

	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);
};

//..............................................................................

// cast to void

class Cast_Void: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	) {
		return opValue.getType()->isEqual(type) ? CastKind_Identity : CastKind_Implicit;
	}

	virtual
	bool
	constCast(
		const Value& opValue,
		Type* type,
		void* dst
	) {
		return true;
	}

	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	) {
		resultValue->setVoid(m_module);
		return true;
	}
};

//..............................................................................

// simple copy

class Cast_Copy: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	) {
		return opValue.getType()->isEqual(type) ? CastKind_Identity : CastKind_Implicit;
	}

	virtual
	bool
	constCast(
		const Value& opValue,
		Type* type,
		void* dst
	);

	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);
};

//..............................................................................

// master cast chooses particular implementation

class Cast_Master: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	);

	virtual
	bool
	cast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);

	virtual
	CastOperator*
	getCastOperator(
		const Value& opValue,
		Type* type
	) = 0;
};

//..............................................................................

// master cast capable of performing superposition of casts

class Cast_SuperMaster: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	);

	virtual
	bool
	cast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);

	virtual
	bool
	getCastOperators(
		const Value& opValue,
		Type* type,
		CastOperator** operator1,
		CastOperator** operator2,
		Type** intermediateType
	) = 0;
};

//..............................................................................

} // namespace ct
} // namespace jnc
