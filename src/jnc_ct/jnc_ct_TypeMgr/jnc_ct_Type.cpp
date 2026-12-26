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
#include "jnc_ct_Type.h"
#include "jnc_ct_Decl.h"
#include "jnc_ct_Module.h"
#include "jnc_Variant.h"
#include "jnc_String.h"
#include "jnc_rt_GcHeap.h"

namespace jnc {
namespace ct {

//..............................................................................

TypeKind
getInt32TypeKind(int32_t integer) {
	return
		integer >= INT8_MIN && integer <= INT8_MAX ? TypeKind_Int8 :
		(uint32_t)integer <= UINT8_MAX ? TypeKind_Int8_u :
		integer >= INT16_MIN && integer <= INT16_MAX ? TypeKind_Int16 :
		(uint32_t)integer <= UINT16_MAX ? TypeKind_Int16_u : TypeKind_Int32;
}

TypeKind
getInt32TypeKind_u(uint32_t integer) {
	return
		integer <= INT8_MAX ? TypeKind_Int8 :
		integer <= UINT8_MAX ? TypeKind_Int8_u :
		integer <= INT16_MAX ? TypeKind_Int16 :
		integer <= UINT16_MAX ? TypeKind_Int16_u :
		integer <= INT32_MAX ? TypeKind_Int32 : TypeKind_Int32_u;
}

TypeKind
getInt64TypeKind(int64_t integer) {
	return
		integer >= INT8_MIN && integer <= INT8_MAX ? TypeKind_Int8 :
		(uint64_t)integer <= UINT8_MAX ? TypeKind_Int8_u :
		integer >= INT16_MIN && integer <= INT16_MAX ? TypeKind_Int16 :
		(uint64_t)integer <= UINT16_MAX ? TypeKind_Int16_u :
		integer >= INT32_MIN && integer <= INT32_MAX ? TypeKind_Int32 :
		(uint64_t)integer <= UINT32_MAX ? TypeKind_Int32_u : TypeKind_Int64;
}

TypeKind
getInt64TypeKind_u(uint64_t integer) {
	return
		integer <= INT8_MAX ? TypeKind_Int8 :
		integer <= UINT8_MAX ? TypeKind_Int8_u :
		integer <= INT16_MAX ? TypeKind_Int16 :
		integer <= UINT16_MAX ? TypeKind_Int16_u :
		integer <= INT32_MAX ? TypeKind_Int32 :
		integer <= UINT32_MAX ? TypeKind_Int32_u :
		integer <= INT64_MAX ? TypeKind_Int64 : TypeKind_Int64_u;
}

//..............................................................................

sl::String
getLlvmTypeString(llvm::Type* llvmType) {
	std::string string;
	llvm::raw_string_ostream stream(string);
	llvmType->print(stream);
	stream.flush();
	return sl::String(string.data(), string.length());
}

//..............................................................................

const char*
getPtrTypeFlagString(PtrTypeFlag flag) {
	static const char* stringTable[] = {
		"volatile",   // PtrTypeFlag_Volatile  = 0x00400000
		"safe",       // PtrTypeFlag_Safe      = 0x00800000
		"event",      // PtrTypeFlag_Event     = 0x01000000
		"autoevent",  // PtrTypeFlag_AutoEvent = 0x02000000
		"bindable",   // PtrTypeFlag_Bindable  = 0x04000000
		"autoget",    // PtrTypeFlag_AutoGet   = 0x08000000
		"bigendian",  // PtrTypeFlag_BigEndian = 0x10000000
		"bitfield",   // PtrTypeFlag_BitField  = 0x20000000
		"thin",       // PtrTypeFlag_ThinThis  = 0x40000000
	};

	size_t i = sl::getLoBitIdx16((uint16_t)(flag >> PtrTypeFlag__FlagBit));
	return i < countof(stringTable) ?
		stringTable[i] :
		"undefined-ptr-type-flag";
}

sl::StringRef
getPtrTypeFlagString(uint_t flags) {
	flags &= PtrTypeFlag_All & ~PtrTypeFlag_PtrKindMask;
	if (!flags)
		return sl::StringRef();

	ConstKind constKind = getConstKindFromFlags(flags);
	flags &= ~PtrTypeFlag_ConstKindMask;
	if (!flags)
		return getConstKindString(constKind);

	PtrTypeFlag flag = getFirstFlag<PtrTypeFlag>(flags);
	sl::StringRef string0 = getPtrTypeFlagString(flag);
	flags &= ~flag;
	if (!flags && !constKind)
		return string0;

	sl::String string = string0;
	while (flags) {
		flag = getFirstFlag<PtrTypeFlag>(flags);
		string.appendCu(' ');
		string += getPtrTypeFlagString(flag);
		flags &= ~flag;
	}

	if (constKind) {
		string.appendCu(' ');
		string += getConstKindString(constKind);
	}

	return string;
}

const char*
getPtrTypeFlagSignature(PtrTypeFlag flag) {
	// possible conflicts with primitive type signatures are OK

	static const char* stringTable[] = {
		"v",  // PtrTypeFlag_Volatile  = 0x00400000
		"s",  // PtrTypeFlag_Safe      = 0x00800000
		"e",  // PtrTypeFlag_Event     = 0x01000000
		"d",  // PtrTypeFlag_AutoEvent = 0x02000000
		"b",  // PtrTypeFlag_Bindable  = 0x04000000
		"a",  // PtrTypeFlag_AutoGet   = 0x08000000
		"n",  // PtrTypeFlag_BigEndian = 0x10000000
		"f",  // PtrTypeFlag_BitField  = 0x20000000
		"h",  // PtrTypeFlag_ThinThis  = 0x40000000
	};

	size_t i = sl::getLoBitIdx16((uint16_t)(flag >> PtrTypeFlag__FlagBit));
	ASSERT(i < countof(stringTable));
	return stringTable[i];
}

const char*
getConstKindSignature(ConstKind constKind) {
	static const char* stringTable[] = {
		"w",  // ConstKind_None
		"c",  // ConstKind_Const
		"m",  // ConstKind_MaybeConst
		"x",  // ConstKind_AutoConstX
		"u",  // ConstKind_AutoConst
		"r",  // ConstKind_ReadOnly
	};

	size_t i = constKind >> PtrTypeFlag__ConstKindBit;
	ASSERT(i && i < countof(stringTable));
	return stringTable[i];
}

void
appendPtrTypeFlagSignature(
	sl::String* string,
	uint_t flags
) {
	flags &= PtrTypeFlag_All & ~PtrTypeFlag_PtrKindMask;

	ConstKind constKind = getConstKindFromFlags(flags);
	flags &= ~PtrTypeFlag_ConstKindMask;
	while (flags) {
		PtrTypeFlag flag = getFirstFlag<PtrTypeFlag>(flags);
		string->append(getPtrTypeFlagSignature(flag), 1);
		flags &= ~flag;
	}

	if (constKind)
		string->append(getConstKindSignature(constKind), 1);
}

uint_t
getPtrTypeFlagsFromModifiers(uint_t modifiers) {
	uint_t flags = 0;

	if (modifiers & TypeModifier_Safe)
		flags |= PtrTypeFlag_Safe;

	if (modifiers & TypeModifier_Volatile)
		flags |= PtrTypeFlag_Volatile;

	if (modifiers & TypeModifier_BigEndian)
		flags |= PtrTypeFlag_BigEndian;

	if (modifiers & TypeModifier_ReadOnly)
		flags |= ConstKind_ReadOnly;
	else if (modifiers & TypeModifier_Const)
		flags |= ConstKind_Const;
	else if (modifiers & TypeModifier_MaybeConst)
		flags |= ConstKind_MaybeConst;
	else if (modifiers & TypeModifier_AutoConst)
		flags |= ConstKind_AutoConst;

	if (modifiers & TypeModifier_Event)
		flags |= PtrTypeFlag_Event;

	return flags;
}

//..............................................................................

bool
Type::prepareLayout() {
	LayoutState state = getLayoutState();
	if (state == LayoutState_InCalc)
		return err::fail("can't calculate layout of '%s' due to recursion", getItemName().sz());

	if (state == LayoutState_Error) {
		setRecurrentLayoutError(this);
		return false;
	}

	ASSERT(state == LayoutState_NotReady);

	m_flags |= LayoutState_InCalc;
	bool result = calcLayout();
	m_flags &= ~TypeFlag_LayoutStateMask;
	m_flags |= result ? LayoutState_Ready : LayoutState_Error;
	return result;
}

sl::StringRef
Type::createItemString(size_t index) {
	switch (index) {
	case TypeStringKind_Prefix:
		break;

	case TypeStringKind_TypeName: {
		sl::StringRef prefix = getTypeStringPrefix();
		sl::StringRef suffix = getTypeStringSuffix();
		if (suffix.isEmpty())
			return prefix;

		return prefix + ' ' + suffix;
		}

	case ModuleItemStringKind_Synopsis:
		return getTypeString();

	case TypeStringKind_DoxyLinkedTextPrefix:
		return getTypeStringPrefix();

	case TypeStringKind_DoxyLinkedTextSuffix:
		return getTypeStringSuffix();

	case TypeStringKind_DoxyTypeString: {
		sl::String  string = "<type>";
		string += getDoxyLinkedTextPrefix();
		string += "</type>\n";

		AXL_TODO("add compile-option for whether to use doxy-linked-text instead of plain-text")

		sl::String suffix = getDoxyLinkedTextSuffix();
		if (!suffix.isEmpty()) { // suffix should be ready by now
			string += "<argsstring>";
			string += suffix;
			string += "</argsstring>\n";
		}

		return string;
		}

	default:
		return sl::StringRef();
	}

	static sl::StringRef stringTable[TypeKind__PrimitiveTypeCount] = {
		"void",
		"variant_t",
		"string_t",
		"bool1",
		"bool",
		"char",
		"unsigned char",
		"short",
		"unsigned short",
		"int",
		"unsigned int",
		"long",
		"unsigned long",
		"float",
		"double",
	};

	ASSERT(m_typeKind < TypeKind__PrimitiveTypeCount);
	return stringTable[m_typeKind];
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

llvm::Type*
getLlvmType_void(Module* module) {
	return llvm::Type::getVoidTy(*module->getLlvmContext());
}

llvm::Type*
getLlvmType_variant(Module* module) {
	return module->m_typeMgr.getStdType(StdType_VariantStruct)->getLlvmType();
}

llvm::Type*
getLlvmType_string(Module* module) {
	return module->m_typeMgr.getStdType(StdType_StringStruct)->getLlvmType();
}

llvm::Type*
getLlvmType_int1(Module* module) {
	return llvm::Type::getInt1Ty(*module->getLlvmContext());
}

llvm::Type*
getLlvmType_int8(Module* module) {
	return llvm::Type::getInt8Ty(*module->getLlvmContext());
}

llvm::Type*
getLlvmType_int16(Module* module) {
	return llvm::Type::getInt16Ty(*module->getLlvmContext());
}

llvm::Type*
getLlvmType_int32(Module* module) {
	return llvm::Type::getInt32Ty(*module->getLlvmContext());
}

llvm::Type*
getLlvmType_int64(Module* module) {
	return llvm::Type::getInt64Ty(*module->getLlvmContext());
}

llvm::Type*
getLlvmType_float(Module* module) {
	return llvm::Type::getFloatTy(*module->getLlvmContext());
}

llvm::Type*
getLlvmType_double(Module* module) {
	return llvm::Type::getDoubleTy(*module->getLlvmContext());
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

void
Type::prepareLlvmType() {
	ASSERT(!m_llvmType && (size_t)m_typeKind < TypeKind__PrimitiveTypeCount);

	typedef llvm::Type* GetLlvmTypeFunc(Module* module);

	GetLlvmTypeFunc* getLlvmTypeFuncTable[TypeKind__PrimitiveTypeCount] = {
		getLlvmType_void,    // TypeKind_Void
		getLlvmType_variant, // TypeKind_Variant
		getLlvmType_string,  // TypeKind_String
		getLlvmType_int1,    // TypeKind_Bool1
		getLlvmType_int8,    // TypeKind_Bool8
		getLlvmType_int8,    // TypeKind_Int8
		getLlvmType_int8,    // TypeKind_Int8_u
		getLlvmType_int16,   // TypeKind_Int16
		getLlvmType_int16,   // TypeKind_Int16_u
		getLlvmType_int32,   // TypeKind_Int32
		getLlvmType_int32,   // TypeKind_Int32_u
		getLlvmType_int64,   // TypeKind_Int64
		getLlvmType_int64,   // TypeKind_Int64_u
		getLlvmType_float,   // TypeKind_Float
		getLlvmType_double,  // TypeKind_Double
	};

	m_llvmType = getLlvmTypeFuncTable[(size_t)m_typeKind](m_module);
}

void
Type::prepareLlvmDiType() {
		ASSERT(m_typeKind && m_typeKind < TypeKind__PrimitiveTypeCount);

	struct DiTypeInfo {
		const char* m_name;
		uint_t m_dwarfCode;
		size_t m_size;
	};

	static const DiTypeInfo typeInfoTable[] = {
		{
			"void",                     // TypeKind_Void
			llvm::dwarf::DW_ATE_boolean,
			1,
		},
		{ 0 },                        // TypeKind_Variant
		{ 0 },                        // TypeKind_String
		{                             // TypeKind_Bool1
			"bool",
			llvm::dwarf::DW_ATE_boolean,
			1,
		},
		{                             // TypeKind_Bool8
			"bool",
			llvm::dwarf::DW_ATE_boolean,
			1,
		},
		{
			"char",                     // TypeKind_Int8
			llvm::dwarf::DW_ATE_signed_char,
			1
		},
		{
			"unsigned char",            // TypeKind_Int8_u
			llvm::dwarf::DW_ATE_unsigned_char,
			1
		},
		{
			"short",                    // TypeKind_Int16
			llvm::dwarf::DW_ATE_signed,
			2
		},
		{
			"unsigned short",           // TypeKind_Int16_u
			llvm::dwarf::DW_ATE_unsigned,
			2
		},
		{
			"int",                      // TypeKind_Int32
			llvm::dwarf::DW_ATE_signed,
			4
		},
		{
			"unsigned int",             // TypeKind_Int32_u
			llvm::dwarf::DW_ATE_unsigned,
			4
		},
		{
			"long",                     // TypeKind_Int64
			llvm::dwarf::DW_ATE_signed,
			8
		},
		{
			"unsigned long",            // TypeKind_Int64_u
			llvm::dwarf::DW_ATE_unsigned,
			8
		},
		{
			"float",                    // TypeKind_Float
			llvm::dwarf::DW_ATE_float,
			4
		},
		{
			"double",                   // TypeKind_Double
			llvm::dwarf::DW_ATE_float,
			8
		},
	};

	switch (m_typeKind) {
		case TypeKind_Variant:
			m_llvmDiType = m_module->m_typeMgr.getStdType(StdType_VariantStruct)->getLlvmDiType();
			break;

		case TypeKind_String:
			m_llvmDiType = m_module->m_typeMgr.getStdType(StdType_StringStruct)->getLlvmDiType();
			break;

		default:
			const DiTypeInfo& diTypeInfo = typeInfoTable[m_typeKind];
			m_llvmDiType = m_module->m_llvmDiBuilder.createBasicType(
				diTypeInfo.m_name,
				diTypeInfo.m_size,
				diTypeInfo.m_size,
				diTypeInfo.m_dwarfCode
			);
	};
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

sl::StringRef
getValueString_void(
	const void* p,
	const char* formatSpec
) {
	return "void";
}

sl::StringRef
getValueString_variant(
	const void* p,
	const char* formatSpec
) {
	return ((Variant*)p)->m_type ?
		sl::StringRef(((Variant*)p)->m_type->getValueString(p, formatSpec)) :
		sl::StringRef("null");
}

sl::StringRef
getValueString_string(
	const void* p,
	const char* formatSpec
) {
	const String* string = (String*)p;
	sl::StringRef stringRef((char*)string->m_ptr.m_p, string->m_length);
	if (!formatSpec)
		return stringRef;

	return sl::formatString(formatSpec, stringRef.sz());
}

sl::StringRef
getValueString_bool(
	const void* p,
	const char* formatSpec
) {
	return
		formatSpec ? sl::StringRef(sl::formatString(formatSpec, *(bool*)p)) :
		*(bool*)p ? sl::StringRef("true") : sl::StringRef("false");
}

sl::StringRef
getValueString_int8(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%d", *(int8_t*)p);
}

sl::StringRef
getValueString_int8_u(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%u", *(uint8_t*)p);
}

sl::StringRef
getValueString_int16(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%d", *(int16_t*)p);
}

sl::StringRef
getValueString_int16_u(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%u", *(uint16_t*)p);
}

sl::StringRef
getValueString_int32(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%d", *(int32_t*)p);
}

sl::StringRef
getValueString_int32_u(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%u", *(uint32_t*)p);
}

sl::StringRef
getValueString_int64(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%lld", *(int64_t*)p);
}

sl::StringRef
getValueString_int64_u(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%llu", *(uint64_t*)p);
}

sl::StringRef
getValueString_float(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%f", *(float*)p);
}

sl::StringRef
getValueString_double(
	const void* p,
	const char* formatSpec
) {
	return sl::formatString(formatSpec ? formatSpec : "%f", *(double*)p);
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

sl::StringRef
Type::getValueString(
	const void* p,
	const char* formatSpec
) {
	typedef
	sl::StringRef
	GetValueStringFunc(
		const void* p,
		const char* formatSpec
	);

	GetValueStringFunc* getValueStringFuncTable[TypeKind__PrimitiveTypeCount] = {
		getValueString_void,       // TypeKind_Void
		getValueString_variant,    // TypeKind_Variant
		getValueString_string,     // TypeKind_String
		getValueString_bool,       // TypeKind_Bool1
		getValueString_bool,       // TypeKind_Bool8
		getValueString_int8,       // TypeKind_Int8
		getValueString_int8_u,     // TypeKind_Int8_u
		getValueString_int16,      // TypeKind_Int16
		getValueString_int16_u,    // TypeKind_Int16_u
		getValueString_int32,      // TypeKind_Int32
		getValueString_int32_u,    // TypeKind_Int32_u
		getValueString_int64,      // TypeKind_Int64
		getValueString_int64_u,    // TypeKind_Int64_u
		getValueString_float,      // TypeKind_Float
		getValueString_double,     // TypeKind_Double
	};

	return (size_t)m_typeKind < TypeKind__PrimitiveTypeCount ?
		getValueStringFuncTable[(size_t)m_typeKind](p, formatSpec) :
		"<unsupported-type>";
}

typedef
void
MarkGcRootsFunc(
	const void* p,
	rt::GcHeap* gcHeap
);

void
markGcRoots_variant(
	const void* p,
	rt::GcHeap* gcHeap
) {
	gcHeap->markVariant(*(Variant*)p);
}

void
markGcRoots_string(
	const void* p,
	rt::GcHeap* gcHeap
) {
	gcHeap->markString(*(String*)p);
}

void
Type::markGcRoots(
	const void* p,
	rt::GcHeap* gcHeap
) {
	static MarkGcRootsFunc* funcTable[2] = {
		markGcRoots_variant,
		markGcRoots_string
	};

	size_t i = m_typeKind - TypeKind_Variant;
	ASSERT(i < countof(funcTable));
	funcTable[i](p, gcHeap);
}

Type*
Type::calcDualConstType(
	Type* ctype,
	ConstKind constKind
) {
	setDualConstPairError(this, ctype);
	return NULL;
}

//..............................................................................

bool
NamedType::deduceTemplateArgs(
	sl::Array<Type*>* templateArgTypeArray,
	Type* referenceType
) {
	if (!m_templateInstance)
		return true; // can't deduce from a non-templated class

	if (referenceType->getTypeKind() != m_typeKind) {
		setTemplateArgDeductionError(referenceType);
		return false;
	}

	TemplateInstance* referenceInstance = ((DerivableType*)referenceType)->getTemplateInstance();
	if (!referenceInstance ||
		referenceInstance->m_template != m_templateInstance->m_template
	) {
		setTemplateArgDeductionError(referenceType);
		return false;
	}

	size_t argCount = m_templateInstance->m_argArray.getCount();
	for (size_t i = 0; i < argCount; i++) {
		bool result = m_templateInstance->m_argArray[i]->deduceTemplateArgs(
			templateArgTypeArray,
			referenceInstance->m_argArray[i]
		);

		if (!result)
			return false;
	}

	return true;
}

sl::StringRef
NamedType::createLinkId() {
	if (!m_templateInstance)
		return createLinkIdImpl(m_module);

	sl::String linkId = createLinkIdImpl(m_module);
	m_templateInstance->appendArgLinkId(&linkId);
	return linkId;
}

sl::StringRef
NamedType::createItemString(size_t index) {
	switch (index) {
	case TypeStringKind_Prefix: {
		if (!m_templateInstance)
			return createQualifiedNameImpl();

		sl::String string = createQualifiedNameImpl();
		m_templateInstance->appendArgString(&string);
		return string;
		}

	case ModuleItemStringKind_Synopsis:
		break;

	case TypeStringKind_DoxyLinkedTextPrefix:
		if (m_parentUnit && !m_parentUnit->getLib()) // don't reference imported libraries
			return sl::formatString(
				"<ref refid=\"%s\">%s</ref>",
				m_module->m_doxyHost.getItemBlock(this)->getRefId().sz(),
				getItemName().sz()
			);

		// else fall through

	default:
		return Type::createItemString(index);
	}

	static const sl::StringRef typeKindStringTable[] = {
		"enum",   // TypeKind_Enum,
		"struct", // TypeKind_Struct,
		"union",  // TypeKind_Union,
		"class",  // TypeKind_Class,
	};

	sl::String synopsis;

	switch (m_typeKind) {
	case TypeKind_Enum:
		synopsis = getEnumTypeFlagString(m_flags);
		if (!synopsis.isEmpty())
			synopsis.appendCu(' ');
		break;

	case TypeKind_Class:
		if (m_flags & ClassTypeFlag_Opaque)
			synopsis = "opaque ";
		break;
	}

	size_t i = m_typeKind - TypeKind_Enum;
	ASSERT(i < countof(typeKindStringTable));

	synopsis += typeKindStringTable[i];
	synopsis.appendCu(' ');
	synopsis += getItemName();
	return synopsis;
}


void
NamedType::prepareSignature() {
	static const char prefixTable[] = {
		'E', // TypeKind_Enum
		'S', // TypeKind_Struct
		'U', // TypeKind_Union
		'C', // TypeKind_Class
	};

	size_t i = m_typeKind - TypeKind_Enum;
	ASSERT(i < countof(prefixTable));

	const sl::StringRef& linkId = getLinkId();
	sl::String signature;
	signature.reserve(linkId.getLength() + 2);
	signature.copyCu(prefixTable[i]);
	signature += linkId;
	signature.appendCu('$');
	m_signature = std::move(signature);
	m_flags |= TypeFlag_SignatureFinal;
}

//..............................................................................

Type*
getDirectRefType(
	Type* type,
	uint_t ptrTypeFlags
) {
	return type->getTypeKind() == TypeKind_Class ?
		(Type*)((ClassType*)type)->getClassPtrType(TypeKind_ClassRef, ptrTypeFlags) :
		(Type*)type->getDataPtrType(TypeKind_DataRef, ptrTypeFlags | DataPtrKind_Lean);
}

//..............................................................................

bool
isDisposableType(Type* type) {
	if (type->getTypeKindFlags() & TypeKindFlag_ClassPtr)
		return isDisposableType((DerivableType*)((ClassPtrType*)type)->getTargetType());

	if (type->getTypeKindFlags() & TypeKindFlag_DataPtr)
		type = ((DataPtrType*)type)->getTargetType();

	return
		(type->getTypeKindFlags() & TypeKindFlag_Derivable) &&
		isDisposableType((DerivableType*)type);
}

bool
isDisposableType(DerivableType* type) {
	if (!type->ensureLayout())
		return false;

	FindModuleItemResult findResult = type->findDirectChildItemTraverse("dispose");
	if (!findResult.m_item || findResult.m_item->getItemKind() != ModuleItemKind_Function)
		return false;

	FunctionType* functionType = ((Function*)findResult.m_item)->getType();
	return
		functionType->ensureLayout() &&
		functionType->getArgArray().getCount() == 1 &&
		functionType->isMemberMethodType();
}

bool
isStringableType(Type* type) {
	if (type->getTypeKindFlags() & TypeKindFlag_ClassPtr)
		return isStringableType((DerivableType*)((ClassPtrType*)type)->getTargetType());

	if (type->getTypeKindFlags() & TypeKindFlag_DataPtr)
		type = ((DataPtrType*)type)->getTargetType();

	return
		(type->getTypeKindFlags() & TypeKindFlag_Derivable) &&
		isStringableType((DerivableType*)type);
}

bool
isStringableType(DerivableType* type) {
	if (!type->ensureLayout())
		return false;

	FindModuleItemResult findResult = type->findDirectChildItemTraverse("toString");
	if (!findResult.m_item || findResult.m_item->getItemKind() != ModuleItemKind_Function)
		return false;

	FunctionType* functionType = ((Function*)findResult.m_item)->getType();
	return
		functionType->ensureLayout() &&
		functionType->getReturnType()->getTypeKind() == TypeKind_String &&
		functionType->getArgArray().getCount() == 1 &&
		functionType->isMemberMethodType();
}

Type*
getWeakPtrType(Type* type) {
	TypeKind typeKind = type->getTypeKind();
	switch (typeKind) {
	case TypeKind_ClassPtr:
		return ((ClassPtrType*)type)->getWeakPtrType();

	case TypeKind_FunctionPtr:
		return ((FunctionPtrType*)type)->getWeakPtrType();

	case TypeKind_PropertyPtr:
		return ((PropertyPtrType*)type)->getWeakPtrType();

	default:
		return type;
	}
}

Type*
decayPtrType(Type* type) {
	TypeKind typeKind = type->getTypeKind();
	switch (typeKind) {
	case TypeKind_ClassRef:
	case TypeKind_ClassPtr:
		return ((ClassPtrType*)type)->getUnsafePtrType();

	case TypeKind_DataPtr:
	case TypeKind_DataRef: {
		DataPtrType* ptrType = (DataPtrType*)type;
		return ptrType->getPtrKind() == DataPtrKind_Lean ?
			ptrType->getTargetType()->getDataPtrType(
				type->getTypeKind(),
				type->getFlags() & PtrTypeFlag_All & ~PtrTypeFlag_PtrKindMask & ~PtrTypeFlag_Safe
			) :
			ptrType->getUnsafePtrType();
		}

	default:
		return type;
	}
}

Type*
getConstKindPtrType(
	Type* type,
	ConstKind constKind
) {
	uint_t typeKindFlags = type->getTypeKindFlags();
	return
		(typeKindFlags & TypeKindFlag_DataPtr) ? ((DataPtrType*)type)->getConstKindPtrType(constKind) :
		(typeKindFlags & TypeKindFlag_ClassPtr) ? ((ClassPtrType*)type)->getConstKindPtrType(constKind) :
		type;
}

Type*
getInnerArgType(Type* argType) {
	return
		(argType->getTypeKindFlags() & (TypeKindFlag_DataPtr | TypeKindFlag_ClassPtr)) &&
		getConstKindFromFlags(argType->getFlags()) == ConstKind_MaybeConst ?
			getConstKindPtrType(argType, ConstKind_AutoConstX) :
			argType;
}

uint_t
calcDualConstPtrTypeFlags(
	uint_t originalFlags,
	uint_t constFlags,
	ConstKind constKind
) {
	ASSERT(constKind == ConstKind_AutoConst || constKind == ConstKind_ReadOnly);

	originalFlags &= PtrTypeFlag_All;
	constFlags &= PtrTypeFlag_All;

	if (originalFlags == constFlags)
		return originalFlags;
	else if ((originalFlags & ~PtrTypeFlag_ConstKindMask) != (constFlags & ~PtrTypeFlag_ConstKindMask))
		return -1;

	ConstKind originalConstKind = getConstKindFromFlags(originalFlags);
	ConstKind constConstKind = getConstKindFromFlags(constFlags);

	return
		originalConstKind == constConstKind ? originalFlags :
		originalConstKind == ConstKind_None && constConstKind == ConstKind_Const ?
			originalFlags & ~PtrTypeFlag_ConstKindMask | constKind :
			-1;
}

bool
isDualConstCompatible(
	Type* mtype,
	Type* ctype
) {
	if (mtype->isEqual(ctype))
		return true;

	TypeKind typeKind = mtype->getTypeKind();
	if (typeKind != ctype->getTypeKind()  ||
		!mtype->ensureLayout() ||
		!ctype->ensureLayout()
	)
		return false;

	switch (typeKind) {
	case TypeKind_DataPtr:
		return
			((DataPtrType*)mtype)->getPtrKind() == ((DataPtrType*)ctype)->getPtrKind() &&
			calcDualConstPtrTypeFlags(mtype->getFlags(), ctype->getFlags(), ConstKind_AutoConst) != -1 &&
			isDualConstCompatible(((DataPtrType*)mtype)->getTargetType(), ((DataPtrType*)ctype)->getTargetType());

	case TypeKind_ClassPtr:
		return
			((ClassPtrType*)mtype)->getPtrKind() == ((ClassPtrType*)ctype)->getPtrKind() &&
			((ClassPtrType*)mtype)->getTargetType()->isEqual(((ClassPtrType*)ctype)->getTargetType()) &&
			calcDualConstPtrTypeFlags(mtype->getFlags(), ctype->getFlags(), ConstKind_AutoConst) != -1;

	case TypeKind_Array:
		return
			((ArrayType*)mtype)->getElementCount() == ((ArrayType*)ctype)->getElementCount() &&
			isDualConstCompatible(((ArrayType*)mtype)->getElementType(), ((ArrayType*)ctype)->getElementType());

	case TypeKind_Struct:
	case TypeKind_Union:
		return ((DerivableType*)mtype)->isDualConstCompatible((DerivableType*)ctype);

	default:
		return false;
	}
}

//..............................................................................

} // namespace ct
} // namespace jnc
