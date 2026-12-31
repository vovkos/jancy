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
#include "jnc_Variant.h"

#ifdef _JNC_DYNAMIC_EXTENSION_LIB
#	include "jnc_ExtensionLib.h"
#elif defined(_JNC_CORE)
#	include "jnc_ct_Module.h"
#	include "jnc_ct_ArrayType.h"
#	include "jnc_ct_EnumType.h"
#	include "jnc_rt_Runtime.h"
#endif

#include "jnc_Runtime.h"

//..............................................................................

#ifdef _JNC_DYNAMIC_EXTENSION_LIB

JNC_EXTERN_C
bool_t
jnc_Variant_create(
	jnc_Variant* variant,
	const void* p,
	jnc_Type* type
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_createFunc(variant, p, type);
}

JNC_EXTERN_C
bool_t
jnc_Variant_cast(
	const jnc_Variant* variant,
	jnc_Type* type,
	void* buffer
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_castFunc(variant, type, buffer);
}

JNC_EXTERN_C
bool_t
jnc_Variant_unaryOperator(
	const jnc_Variant* variant,
	jnc_UnOpKind opKind,
	jnc_Variant* result
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_unaryOperatorFunc(variant, opKind, result);
}

JNC_EXTERN_C
bool_t
jnc_Variant_binaryOperator(
	const jnc_Variant* variant,
	const jnc_Variant* variant2,
	jnc_BinOpKind opKind,
	jnc_Variant* result
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_binaryOperatorFunc(variant, variant2, opKind, result);
}

JNC_EXTERN_C
bool_t
jnc_Variant_relationalOperator(
	const jnc_Variant* variant,
	const jnc_Variant* variant2,
	jnc_BinOpKind opKind,
	bool_t* result
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_relationalOperatorFunc(variant, variant2, opKind, result);
}

JNC_EXTERN_C
bool_t
jnc_Variant_getMember(
	const jnc_Variant* variant,
	const char* name,
	jnc_Variant* result
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_getMemberFunc(variant, name, result);
}

JNC_EXTERN_C
bool_t
jnc_Variant_setMember(
	jnc_Variant* variant,
	const char* name,
	jnc_Variant value
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_setMemberFunc(variant, name, value);
}

JNC_EXTERN_C
bool_t
jnc_Variant_getElement(
	const jnc_Variant* variant,
	size_t index,
	jnc_Variant* result
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_getElementFunc(variant, index, result);
}

JNC_EXTERN_C
bool_t
jnc_Variant_setElement(
	jnc_Variant* variant,
	size_t index,
	jnc_Variant value
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_setElementFunc(variant, index, value);
}

JNC_EXTERN_C
size_t
jnc_Variant_hash(const jnc_Variant* variant) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_hashFunc(variant);
}

JNC_EXTERN_C
const char*
jnc_Variant_format_v(
	const jnc_Variant* variant,
	const char* fmtSpecifier
) {
	return jnc_g_dynamicExtensionLibHost->m_variantFuncTable->m_formatFunc(variant, fmtSpecifier);
}

#else // _JNC_DYNAMIC_EXTENSION_LIB

static
int64_t
loadInteger(
	const void* p,
	jnc::Type* type
) {
	bool isSigned = (type->getTypeKindFlags() & jnc::TypeKindFlag_Signed) != 0;
	switch (type->getSize()) {
	case 1:
		return isSigned ? (int64_t)*(int8_t*)p : (int64_t)*(uint8_t*)p;
	case 2:
		return isSigned ? (int64_t)*(int16_t*)p : (int64_t)*(uint16_t*)p;
	case 4:
		return isSigned ? (int64_t)*(int32_t*)p : (int64_t)*(uint32_t*)p;
	default:
		ASSERT(type->getSize() == 8);
		return *(int64_t*)p;
	}
}

static
void
storeInteger(
	void* p,
	size_t size,
	int64_t value
) {
	switch (size) {
	case 1:
		*(uint8_t*)p = (uint8_t)value;
		break;
	case 2:
		*(uint16_t*)p = (uint16_t)value;
		break;
	case 4:
		*(uint32_t*)p = (uint32_t)value;
		break;
	default:
		ASSERT(size == 8);
		*(int64_t*)p = value;
	}
}


JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_Variant_create(
	jnc_Variant* variant,
	const void* p,
	jnc_Type* type
) {
	using namespace jnc;

	size_t size = type->getSize();
	if (size <= jnc::Variant::DataSize) {
		memcpy(variant, p, size);
		variant->m_type = type;
		return true;
	}

	GcHeap* gcHeap = getCurrentThreadGcHeap();
	if (!gcHeap)
		return err::fail("not inside Jancy call-site");

	DataPtr ptr = gcHeap->tryAllocateData(type);
	if (!ptr.m_p)
		return false;

	memcpy(ptr.m_p, p, size);

	variant->m_type = type->getDataPtrType(TypeKind_DataRef, ConstKind_Const);
	variant->m_dataPtr = ptr;
	return true;
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_Variant_cast(
	const jnc_Variant* variant,
	jnc_Type* type,
	void* buffer
) {
	using namespace jnc;

	Type* srcType = variant->m_type;
	if (srcType == type) { // exact match, no need for a cast operator
		ASSERT(type->getSize() <= Variant::DataSize);
		memcpy(buffer, variant, type->getSize());
		return true;
	}

	// fast paths (the generic path below goes through the compile-time cast operator machinery)

	if (!srcType) {
		memset(buffer, 0, type->getSize());
		return true;
	}

	uint_t typeKindFlags = type->getTypeKindFlags();
	if (srcType->getTypeKindFlags() & typeKindFlags & TypeKindFlag_Integer) {
		if (srcType->getTypeKind() == TypeKind_Enum)
			srcType = ((ct::EnumType*)srcType)->getRootType();

		int64_t value = loadInteger(variant, srcType);
		if (typeKindFlags & TypeKindFlag_Bool)
			value = value ? true : false;

		storeInteger(buffer, type->getSize(), value);
		return true;
	}

	if (variant->m_type->isEqual(type)) {
		ASSERT(type->getSize() <= Variant::DataSize);
		memcpy(buffer, variant, type->getSize());
		return true;
	}

	ct::Module* module = type->getModule();
	ct::Value opValue(variant, module->m_typeMgr.getPrimitiveType(TypeKind_Variant));
	ct::CastOperator* castOp = module->m_operatorMgr.getStdCastOperator(ct::StdCast_FromVariant);

	memset(buffer, 0, type->getSize());

	return castOp->constCast(opValue, type, buffer);
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_Variant_unaryOperator(
	const jnc_Variant* variant,
	jnc_UnOpKind opKind,
	jnc_Variant* resultVariant
) {
	using namespace jnc;
	ct::Value opValue;

	if (variant->m_type) {
		opValue.createConst(variant, variant->m_type);
	} else {
		*resultVariant = *variant;
		return true;
	}

	ct::Module* module = variant->m_type->getModule();
	ct::Value resultValue;

	bool result = module->m_operatorMgr.unaryOperator(
		opKind,
		opValue,
		&resultValue
	) &&
		module->m_operatorMgr.castOperator(&resultValue, TypeKind_Variant);

	if (!result)
		return false;

	*resultVariant = *(Variant*)resultValue.getConstData();
	return true;
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_Variant_binaryOperator(
	const jnc_Variant* variant,
	const jnc_Variant* variant2,
	jnc_BinOpKind opKind,
	jnc_Variant* resultVariant
) {
	using namespace jnc;
	ct::Value opValue1;

	if (variant->m_type) {
		opValue1.createConst(variant, variant->m_type);
	} else if (variant2->m_type) {
		opValue1.createConst(NULL, variant2->m_type);
	} else {
		*resultVariant = *variant;
		return true;
	}

	ct::Value opValue2;

	if (variant2->m_type) {
		opValue2.createConst(variant2, variant2->m_type);
	} else {
		ASSERT(variant->m_type);
		opValue2.createConst(NULL, variant->m_type);
	}

	ct::Module* module = opValue1.getType()->getModule();
	ct::Value resultValue;

	bool result = module->m_operatorMgr.binaryOperator(
		opKind,
		opValue1,
		opValue2,
		&resultValue
	) &&
		module->m_operatorMgr.castOperator(&resultValue, TypeKind_Variant);

	if (!result)
		return false;

	*resultVariant = *(Variant*)resultValue.getConstData();
	return true;
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_Variant_relationalOperator(
	const jnc_Variant* variant,
	const jnc_Variant* variant2,
	jnc_BinOpKind opKind,
	bool_t* resultBool
) {
	using namespace jnc;
	ASSERT(opKind >= BinOpKind_Eq && opKind <= BinOpKind_Ge);

	Type* opType1;
	Type* opType2;
	ct::Value opValue1;
	ct::Value opValue2;

	if (variant->m_type) {
		opType1 = variant->m_type;
		opValue1.createConst(variant, opType1);
	} else if (variant2->m_type) {
		opType1 = variant2->m_type;
		opValue1.createConst(NULL, opType1);
	} else {
		*resultBool = opKind == jnc_BinOpKind_Eq;
		return true;
	}

	if (variant2->m_type) {
		opType2 = variant2->m_type;
		opValue2.createConst(variant2, opType2);
	} else {
		ASSERT(variant->m_type);
		opType2 = variant->m_type;
		opValue2.createConst(NULL, opType2);
	}

	ct::Module* module = opValue1.getType()->getModule();
	ct::Value resultValue;

	bool result = module->m_operatorMgr.binaryOperator(
		opKind,
		opValue1,
		opValue2,
		&resultValue
	) &&
		module->m_operatorMgr.castOperator(&resultValue, TypeKind_Bool1);

	if (result) {
		*resultBool = *(bool*)resultValue.getConstData();
		return true;
	}

	// try memcmp fallback for equality and inequality

	if ((opKind != jnc_BinOpKind_Eq && opKind != jnc_BinOpKind_Ne) || !opType1->isEqual(opType2))
		return false;

	const void* p1;
	const void* p2;
	size_t size;

	if (opType1->getTypeKind() == TypeKind_DataRef) {
		p1 = variant->m_p;
		p2 = variant2->m_p;
		size = ((ct::DataPtrType*)opType1)->getTargetType()->getSize();
	} else {
		p1 = variant;
		p2 = variant2;
		size = opType1->getSize();
	}

	bool isEqual = memcmp(p1, p2, size) == 0;
	*resultBool = isEqual == (opKind == jnc_BinOpKind_Eq);
	return true;
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_Variant_getMember(
	const jnc_Variant* variant,
	const char* name,
	jnc_Variant* resultVariant
) {
	using namespace jnc;

	if (!variant->m_type)
		return err::fail("cannot apply member operator to 'null'");

	ct::Module* module = variant->m_type->getModule();
	ct::Value opValue(variant, variant->m_type);
	ct::Value memberValue;

	bool result =
		module->m_operatorMgr.memberOperator(opValue, name, &memberValue) &&
		module->m_operatorMgr.castOperator(&memberValue, TypeKind_Variant);

	if (!result)
		return false;

	*resultVariant = *(Variant*)memberValue.getConstData();
	return true;
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_Variant_setMember(
	jnc_Variant* variant,
	const char* name,
	jnc_Variant valueVariant
) {
	using namespace jnc;

	if (!variant->m_type)
		return err::fail("cannot apply member operator to 'null'");

	ct::Value opValue;
	if (variant->m_type->getTypeKindFlags() & TypeKindFlag_Ptr) {
		opValue.createConst(variant, variant->m_type);
	} else {
		ASSERT(variant->m_type->getSize() <= Variant::DataSize);
		opValue.createConst(&variant, variant->m_type->getDataPtrType(TypeKind_DataRef, DataPtrKind_Thin));
	}

	ct::Module* module = variant->m_type->getModule();
	ct::Value opValue2(&valueVariant, module->m_typeMgr.getPrimitiveType(TypeKind_Variant));
	ct::Value memberValue;

	return
		module->m_operatorMgr.memberOperator(opValue, name, &memberValue) &&
		module->m_operatorMgr.binaryOperator(BinOpKind_Assign, memberValue, opValue2);
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_Variant_getElement(
	const jnc_Variant* variant,
	size_t index,
	jnc_Variant* resultVariant
) {
	using namespace jnc;

	if (!variant->m_type)
		return err::fail("cannot apply index operator to 'null'");

	// turning it into ref is only necessary because of current implementation of OperatorMgr::memberOperator (size_t)

	ct::Value opValue;
	if (variant->m_type->getTypeKindFlags() & TypeKindFlag_Ptr) {
		opValue.createConst(variant, variant->m_type);
	} else {
		ASSERT(variant->m_type->getSize() <= Variant::DataSize);
		opValue.createConst(&variant, variant->m_type->getDataPtrType(TypeKind_DataRef, DataPtrKind_Thin));
	}

	ct::Module* module = variant->m_type->getModule();
	ct::Value memberValue;

	bool result =
		module->m_operatorMgr.memberOperator(opValue, index, &memberValue) &&
		module->m_operatorMgr.castOperator(&memberValue, TypeKind_Variant);

	if (!result)
		return false;

	*resultVariant = *(Variant*)memberValue.getConstData();
	return true;
}

JNC_EXTERN_C
JNC_EXPORT_O
bool_t
jnc_Variant_setElement(
	jnc_Variant* variant,
	size_t index,
	jnc_Variant valueVariant
) {
	using namespace jnc;

	if (!variant->m_type)
		return err::fail("cannot apply index operator to 'null'");

	ct::Value opValue;
	if (variant->m_type->getTypeKindFlags() & TypeKindFlag_Ptr) {
		opValue.createConst(variant, variant->m_type);
	} else {
		ASSERT(variant->m_type->getSize() <= Variant::DataSize);
		opValue.createConst(&variant, variant->m_type->getDataPtrType(TypeKind_DataRef, DataPtrKind_Thin));
	}

	ct::Module* module = variant->m_type->getModule();
	ct::Value opValue2(&valueVariant, module->m_typeMgr.getPrimitiveType(TypeKind_Variant));
	ct::Value memberValue;

	return
		module->m_operatorMgr.memberOperator(opValue, index, &memberValue) &&
		module->m_operatorMgr.binaryOperator(BinOpKind_Assign, memberValue, opValue2);
}

JNC_EXTERN_C
JNC_EXPORT_O
size_t
jnc_Variant_hash(const jnc_Variant* variant) {
	using namespace jnc;
	if (!variant->m_type)
		return 0;

	size_t size = variant->m_type->getSize();
	if (size <= sizeof(uintptr_t) || variant->m_type->getTypeKind() == TypeKind_DataPtr)
		return variant->m_uintptr;

	const void* p;

	jnc::TypeKind typeKind = variant->m_type->getTypeKind();
	switch (typeKind) {
	case TypeKind_String:
		p = variant->m_string.m_ptr.m_p;
		size = variant->m_string.m_length;
		break;

	case TypeKind_DataRef:
		p = variant->m_p;
		size = ((ct::DataPtrType*)variant->m_type)->getTargetType()->getSize();
		break;

	default:
		p = variant;
	}

	return sl::djb2(p, size);
}

// part of RTL-core (appendFmtLiteral_xxx)

namespace jnc {
namespace rtl {

void
prepareFormatString(
	sl::String* formatString,
	const char* fmtSpecifier,
	const char* defaultType
);

} // namespace rtl
} // namespace jnc

inline
size_t
formatImpl(
	sl::String* string,
	const char* fmtSpecifier,
	const char* defaultType,
	...
) {
	AXL_VA_DECL(va, defaultType);

	sl::SmallString formatString;
	jnc::rtl::prepareFormatString(&formatString, fmtSpecifier, defaultType);

	return string->format_va(formatString, va);
}

static
size_t
formatStringImpl(
	sl::String* string,
	const char* fmtSpecifier,
	const char* p,
	size_t length
) {
	if (!fmtSpecifier)
		return string->copy(p, length);

	if (!p[length]) // already zero-terminated
		return formatImpl(string, fmtSpecifier, "s", p);

	// make a zero-terminated copy

	sl::SmallString string2;
	string2.copy(p, length);
	return formatImpl(string, fmtSpecifier, "s", string2.sz());
}

static
size_t
formatCharPtr(
	sl::String* string,
	const char* fmtSpecifier,
	const jnc::DataPtr& ptr
) {
	if (!ptr.m_p) // shortcut
		return string->getLength();

	size_t length = jnc::strLen(ptr);
	return formatStringImpl(string, fmtSpecifier, (const char*)ptr.m_p, length);
}

typedef
size_t
FormatFunc(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
);

static
size_t
format_default(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
) {
	return string->format("(variant:%s)", type->getTypeString().sz());
}

static
size_t
format_string(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
) {
	ASSERT(type->getTypeKind() == jnc_TypeKind_String);
	return string->copy((char*)((jnc::String*)p)->m_ptr.m_p, ((jnc::String*)p)->m_length);
}

template <
	typename T,
	typename DefaultType
>
size_t
format_type(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
) {
	return formatImpl(string, fmtSpecifier, DefaultType()(), *(const T*)p);
}

static
size_t
format_array(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
) {
	ASSERT(type->getTypeKind() == jnc::TypeKind_Array);
	jnc::ArrayType* arrayType = (jnc::ArrayType*)type;
	if (arrayType->getElementType()->getTypeKind() != jnc::TypeKind_Char)
		return format_default(string, fmtSpecifier, p, type);

	size_t count = arrayType->getElementCount();
	const char* c = (char*)p;

	// trim zero-termination

	while (count && c[count - 1] == 0)
		count--;

	return string->copy(c, count);
}

static
size_t
format_ptr(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
) {
	return formatImpl(string, fmtSpecifier, "p", *(void**)p);
}

static
size_t
format_dataPtr(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
) {
	ASSERT(type->getTypeKindFlags() & jnc::TypeKindFlag_DataPtr);
	jnc::DataPtrType* ptrType = (jnc::DataPtrType*)type;
	if (ptrType->getTargetType()->getTypeKind() != jnc::TypeKind_Char)
		return format_ptr(string, fmtSpecifier, p, type);

	jnc::DataPtrKind ptrKind = ptrType->getPtrKind();
	if (ptrKind == jnc::DataPtrKind_Normal)
		return formatCharPtr(string, fmtSpecifier, *(const jnc::DataPtr*)p);

	const char* c = *(char**)p;
	size_t length = strlen_s(c);
	return formatStringImpl(string, fmtSpecifier, c, length);
}

static
size_t
format_dataRef(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
);

static
size_t
format_autoConst(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
);

struct FmtType_d {
	const char* operator () () const {
		return "d";
	}
};

struct FmtType_u {
	const char* operator () () const {
		return "u";
	}
};

struct FmtType_lld {
	const char* operator () () const {
		return "lld";
	}
};

struct FmtType_llu {
	const char* operator () () const {
		return "llu";
	}
};

struct FmtType_f {
	const char* operator () () const {
		return "f";
	}
};

static
FormatFunc*
g_formatFuncTable[jnc_TypeKind__Count] = {
	format_default,                     // TypeKind_Void
	format_default,                     // TypeKind_Variant
	format_string,                      // TypeKind_String
	format_type<bool,     FmtType_d>,   // TypeKind_Bool1
	format_type<bool,     FmtType_d>,   // TypeKind_Bool8
	format_type<int8_t,   FmtType_d>,   // TypeKind_Int8
	format_type<uint8_t,  FmtType_u>,   // TypeKind_Int8_u
	format_type<int16_t,  FmtType_d>,   // TypeKind_Int16
	format_type<uint16_t, FmtType_u>,   // TypeKind_Int16_u
	format_type<int32_t,  FmtType_d>,   // TypeKind_Int32
	format_type<uint32_t, FmtType_u>,   // TypeKind_Int32_u
	format_type<int64_t,  FmtType_lld>, // TypeKind_Int64
	format_type<uint64_t, FmtType_llu>, // TypeKind_Int64_u
	format_type<float,    FmtType_f>,   // TypeKind_Float
	format_type<double,   FmtType_f>,   // TypeKind_Double
	format_array,                       // TypeKind_Array
	format_default,                     // TypeKind_Enum
	format_default,                     // TypeKind_Struct
	format_default,                     // TypeKind_Union
	format_default,                     // TypeKind_Class
	format_default,                     // TypeKind_Function
	format_default,                     // TypeKind_Property
	format_dataPtr,                     // TypeKind_DataPtr
	format_dataRef,                     // TypeKind_DataRef
	format_ptr,                         // TypeKind_ClassPtr
	format_ptr,                         // TypeKind_ClassRef
	format_ptr,                         // TypeKind_FunctionPtr
	format_ptr,                         // TypeKind_FunctionRef
	format_ptr,                         // TypeKind_PropertyPtr
	format_ptr,                         // TypeKind_PropertyRef
	format_default,                     // TypeKind_ImportTypeName
	format_default,                     // TypeKind_ImportPtr
	format_default,                     // TypeKind_ImportIntMod
	format_default,                     // TypeKind_TemplateArg
	format_default,                     // TypeKind_TemplateTypeName
	format_default,                     // TypeKind_TemplatePtr
	format_default,                     // TypeKind_TemplateIntMod
	format_default,                     // TypeKind_TemplateDecl
	format_default,                     // TypeKind_TypedefShadow
};

static
size_t
format_dataRef(
	sl::String* string,
	const char* fmtSpecifier,
	const void* p,
	jnc::Type* type
) {
	ASSERT(type->getTypeKind() == jnc::TypeKind_DataRef);
	type = ((jnc::DataPtrType*)type)->getTargetType();
	p = *(void**)p;

	jnc::TypeKind typeKind = type->getTypeKind();
	ASSERT((size_t)typeKind < jnc::TypeKind__Count);
	return g_formatFuncTable[typeKind](string, fmtSpecifier, p, type);
}

JNC_EXTERN_C
size_t
jnc_Variant_format(
	const jnc_Variant* variant,
	sl::String* string,
	const char* fmtSpecifier
) {
	string->clear();

	if (!variant->m_type)
		return 0;

	jnc::TypeKind typeKind = variant->m_type->getTypeKind();
	ASSERT((size_t)typeKind < jnc::TypeKind__Count);
	return g_formatFuncTable[typeKind](string, fmtSpecifier, variant, variant->m_type);
}

JNC_EXTERN_C
JNC_EXPORT_O
const char*
jnc_Variant_format_v(
	const jnc_Variant* variant,
	const char* fmtSpecifier
) {
	sl::String* string = jnc::getTlsStringBuffer();
	jnc_Variant_format(variant, string, fmtSpecifier);
	return *string;
}

#endif // _JNC_DYNAMIC_EXTENSION_LIB

//..............................................................................

bool
jnc::Variant::relationalOperator(
	const jnc_Variant* variant2,
	jnc_BinOpKind opKind,
	bool* result
) const {
	bool_t intResult;
	if (!jnc_Variant_relationalOperator(this, variant2, opKind, &intResult))
		return false;

	*result = intResult != 0;
	return true;
}

//..............................................................................
