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

#include "jnc_ct_CastOp.h"
#include "jnc_ct_FunctionPtrType.h"

namespace jnc {
namespace ct {

//..............................................................................

class Cast_FunctionPtr_FromOverload: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	);

	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);

protected:
	bool
	chooseOverload( // the overload matching the target args, as seen through the closure's 'this'
		const Value& opValue,
		FunctionPtrType* type,
		Value* functionValue
	);
};

//..............................................................................

class Cast_FunctionPtr_FromMulticast: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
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

class Cast_FunctionPtr_FromDataPtr: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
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

class Cast_FunctionPtr_Base: public CastOperator {
public:
	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class Cast_FunctionPtr_FromFat: public Cast_FunctionPtr_Base {
public:
	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class Cast_FunctionPtr_Weak2Normal: public Cast_FunctionPtr_Base {
public:
	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class Cast_FunctionPtr_Thin2Fat: public Cast_FunctionPtr_Base {
public:
	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);

protected:
	bool
	llvmCast_NoThunkSimpleClosure(
		const Value& opValue,
		const Value& simpleClosureObjValue,
		FunctionType* srcFunctionType,
		FunctionPtrType* dstPtrType,
		Value* resultValue
	);

	bool
	llvmCast_DirectThunkNoClosure(
		Function* function,
		FunctionType* srcFunctionType,
		FunctionPtrType* dstPtrType,
		Value* resultValue
	);

	bool
	llvmCast_DirectThunkSimpleClosure(
		Function* function,
		const Value& simpleClosureObjValue,
		FunctionType* srcFunctionType,
		FunctionPtrType* dstPtrType,
		Value* resultValue
	);

	bool
	llvmCast_FullClosure(
		const Value& opValue,
		FunctionType* srcFunctionType,
		FunctionPtrType* dstPtrType,
		Value* resultValue
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class Cast_FunctionPtr_Thin2Thin: public Cast_FunctionPtr_Base {
public:
	virtual
	bool
	llvmCast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);
};

//..............................................................................

class Cast_FunctionPtr: public Cast_Master {
protected:
	Cast_FunctionPtr_FromOverload m_fromOverload;
	Cast_FunctionPtr_FromMulticast m_fromMulticast;
	Cast_FunctionPtr_FromDataPtr m_fromDataPtr;
	Cast_FunctionPtr_FromFat m_fromFat;
	Cast_FunctionPtr_Weak2Normal m_weak2Normal;
	Cast_FunctionPtr_Thin2Fat m_thin2Fat;
	Cast_FunctionPtr_Thin2Thin m_thin2Thin;

	CastOperator* m_operatorTable[FunctionPtrKind__Count][FunctionPtrKind__Count];

public:
	Cast_FunctionPtr();

	virtual
	bool
	cast(
		const Value& opValue,
		Type* type,
		Value* resultValue
	);

	virtual
	bool
	constCast(
		const Value& opValue,
		Type* type,
		void* dst
	);

	virtual
	CastOperator*
	getCastOperator(
		const Value& opValue,
		Type* type
	);

protected:
	static
	bool
	constCastThin2Thin(
		const void* src,
		FunctionPtrType* type,
		void* dst
	) {
		*(void**)dst = *(void**)src;
		return true;
	}

	static
	bool
	constCastFat2Fat(
		const void* src,
		FunctionPtrType* type,
		void* dst
	) {
		*(FunctionPtr*)dst = *(FunctionPtr*)src;
		return true;
	}

	static
	bool
	constCastWeak2Normal(
		const void* src,
		FunctionPtrType* type,
		void* dst
	);

	static
	bool
	constCastThin2Fat(
		const void* src,
		FunctionPtrType* type,
		void* dst
	);
};

//..............................................................................

// function ref (UnOpKind_Indir => function ptr cast => UnOpKind_Addr)

class Cast_FunctionRef: public CastOperator {
public:
	Cast_FunctionRef() {
		m_opFlags = OpFlag_KeepFunctionRef;
	}

	virtual
	CastKind
	getCastKind(
		const Value& opValue,
		Type* type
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

} // namespace ct
} // namespace jnc
