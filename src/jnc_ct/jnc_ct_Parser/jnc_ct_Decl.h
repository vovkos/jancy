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

#include "jnc_ct_FunctionName.h"
#include "jnc_ct_QualifiedName.h"
#include "jnc_ct_Value.h"

namespace jnc {
namespace ct {

class Declarator;
class TemplateArgType;

//..............................................................................

enum TypeModifier {
	TypeModifier_Unsigned   = 0x00000001,
	TypeModifier_BigEndian  = 0x00000002,
	TypeModifier_Const      = 0x00000004,
	TypeModifier_MaybeConst = 0x00000008,
	TypeModifier_AutoConst  = 0x00000010,
	TypeModifier_ReadOnly   = 0x00000020,
	TypeModifier_Volatile   = 0x00000040,
	TypeModifier_Weak       = 0x00000080,
	TypeModifier_Thin       = 0x00000100,
	TypeModifier_Safe       = 0x00000200,
	TypeModifier_Cdecl      = 0x00000400,
	TypeModifier_Stdcall    = 0x00000800,
	TypeModifier_Array      = 0x00001000,
	TypeModifier_Function   = 0x00002000,
	TypeModifier_Property   = 0x00004000,
	TypeModifier_Bindable   = 0x00008000,
	TypeModifier_AutoGet    = 0x00010000,
	TypeModifier_Indexed    = 0x00020000,
	TypeModifier_Multicast  = 0x00040000,
	TypeModifier_Event      = 0x00080000,
	TypeModifier_AutoEvent  = 0x00100000,
	TypeModifier_Reactor    = 0x00200000,
	TypeModifier_Thiscall   = 0x00400000,
	TypeModifier_Jnccall    = 0x00800000,
	TypeModifier_Unsafe     = 0x01000000,
	TypeModifier_ErrorCode  = 0x02000000,
	TypeModifier_Async      = 0x04000000,
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

enum TypeModifierMaskKind {
	TypeModifierMaskKind_Integer =
		TypeModifier_Unsigned,

	TypeModifierMaskKind_CallConv =
		TypeModifier_Cdecl |
		TypeModifier_Stdcall |
		TypeModifier_Thiscall |
		TypeModifier_Jnccall,

	TypeModifierMaskKind_Function =
		TypeModifier_Function |
		TypeModifier_ErrorCode |
		TypeModifier_Unsafe |
		TypeModifier_Async |
		TypeModifierMaskKind_CallConv,

	TypeModifierMaskKind_Property =
		TypeModifier_Property |
		TypeModifier_ErrorCode |
		TypeModifier_Const |
		TypeModifier_ReadOnly |
		TypeModifier_AutoGet |
		TypeModifier_Bindable |
		TypeModifier_Indexed |
		TypeModifier_BigEndian |
		TypeModifier_Volatile |
		TypeModifierMaskKind_CallConv,

	// const? is only applicable to arguments ('this' only for now) -- never consumed by pointer prefixes

	TypeModifierMaskKind_DataPtr =
		TypeModifier_BigEndian |
		TypeModifier_Safe |
		TypeModifier_Const |
		TypeModifier_AutoConst |
		TypeModifier_ReadOnly |
		TypeModifier_Volatile |
		TypeModifier_Thin,

	TypeModifierMaskKind_ClassPtr =
		TypeModifier_Safe |
		TypeModifier_Const |
		TypeModifier_AutoConst |
		TypeModifier_ReadOnly |
		TypeModifier_Volatile |
		TypeModifier_Event |
		TypeModifier_AutoEvent |
		TypeModifier_Weak,

	TypeModifierMaskKind_FunctionPtr =
		TypeModifier_Safe |
		TypeModifier_Weak |
		TypeModifier_Thin,

	TypeModifierMaskKind_PropertyPtr =
		TypeModifier_Safe |
		TypeModifier_Weak |
		TypeModifier_Thin,

	TypeModifierMaskKind_ImportPtr =
		TypeModifierMaskKind_DataPtr |
		TypeModifierMaskKind_ClassPtr |
		TypeModifierMaskKind_FunctionPtr |
		TypeModifierMaskKind_PropertyPtr,

	TypeModifierMaskKind_TemplatePtr = TypeModifierMaskKind_ImportPtr,

	TypeModifierMaskKind_PtrKind =
		TypeModifier_Weak |
		TypeModifier_Thin,

	TypeModifierMaskKind_TypeKind =
		TypeModifier_Function |
		TypeModifier_Property |
		TypeModifier_Multicast |
		TypeModifier_Reactor,

	TypeModifierMaskKind_Const =
		TypeModifier_Const |
		TypeModifier_MaybeConst |
		TypeModifier_AutoConst |
		TypeModifier_ReadOnly |
		TypeModifier_Event |
		TypeModifier_AutoEvent,

	TypeModifierMaskKind_Event =
		TypeModifierMaskKind_Const |
		TypeModifierMaskKind_TypeKind
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

const char*
getTypeModifierString(TypeModifier modifier);

sl::StringRef
getTypeModifierString(uint_t modifiers);

//..............................................................................

class TypeModifiers {
protected:
	uint_t m_typeModifiers;

public:
	TypeModifiers() {
		m_typeModifiers = 0;
	}

	int
	getTypeModifiers() const {
		return m_typeModifiers;
	}

	bool
	addTypeModifier(TypeModifier modifier);

	void
	clearTypeModifiers() {
		m_typeModifiers = 0;
	}

	int
	clearTypeModifiers(int modifierMask);

protected:
	bool
	checkAntiTypeModifiers(int modifierMask);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
int
TypeModifiers::clearTypeModifiers(int modifierMask) {
	uint_t typeModifiers = m_typeModifiers & modifierMask;
	m_typeModifiers &= ~modifierMask;
	return typeModifiers;
}

//..............................................................................

class TypeSpecifier: public TypeModifiers {
protected:
	Type* m_type;

public:
	TypeSpecifier() {
		m_type = NULL;
	}

	Type*
	getType() {
		return m_type;
	}

	bool
	setType(Type* type);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
bool
TypeSpecifier::setType(Type* type) {
	if (m_type)
		return err::fail(
			"more than one type specifiers ('%s' and '%s')",
			m_type->getTypeString().sz(),
			type->getTypeString().sz()
		);

	m_type = type;
	return true;
}

//..............................................................................

class DeclPointerPrefix:
	public TypeModifiers,
	public sl::ListLink {
	friend class Declarator;
};

//..............................................................................

enum DeclSuffixKind {
	DeclSuffixKind_Undefined = 0,
	DeclSuffixKind_Array,
	DeclSuffixKind_Function,
	DeclSuffixKind_Getter,
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class DeclSuffix: public sl::ListLink {
	friend class Declarator;
	friend class DeclTypeCalc;

protected:
	DeclSuffixKind m_suffixKind;
	Declarator* m_declarator;

public:
	DeclSuffix() {
		m_suffixKind = DeclSuffixKind_Undefined;
		m_declarator = NULL;
	}

	virtual
	~DeclSuffix() {}

	DeclSuffixKind
	getSuffixKind() const {
		return m_suffixKind;
	}

	Declarator*
	getDeclarator() const {
		return m_declarator;
	}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class DeclArraySuffix: public DeclSuffix {
	friend class Declarator;

protected:
	size_t m_elementCount;
	sl::List<Token> m_elementCountInitializer;

public:
	DeclArraySuffix() {
		m_suffixKind = DeclSuffixKind_Array;
		m_elementCount = 0;
	}

	size_t
	getElementCount() const {
		return m_elementCount;
	}

	sl::List<Token>*
	getElementCountInitializer() {
		return &m_elementCountInitializer;
	}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class DeclFunctionSuffix: public DeclSuffix {
	friend class Declarator;
	friend class DeclTypeCalc;
	friend class Parser;

protected:
	sl::Array<FunctionArg*> m_argArray;
	sl::RcArray<FunctionArg*> m_finalArgArray;
	uint_t m_functionTypeFlags;

public:
	DeclFunctionSuffix() {
		m_suffixKind = DeclSuffixKind_Function;
		m_functionTypeFlags = 0;
	}

	const sl::RcArray<FunctionArg*>&
	getArgArray();

	int
	getFunctionTypeFlags() {
		return m_functionTypeFlags;
	}

	bool
	addFunctionTypeFlag(FunctionTypeFlag flag);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
const sl::RcArray<FunctionArg*>&
DeclFunctionSuffix::getArgArray() {
	if (m_finalArgArray.getCount() < m_argArray.getCount())
		m_finalArgArray.move(std::move(m_argArray));

	return m_finalArgArray;
}

inline
bool
DeclFunctionSuffix::addFunctionTypeFlag(FunctionTypeFlag flag) {
	if (m_functionTypeFlags & flag)
		return err::fail("function modifier '%s' used more than once", getFunctionTypeFlagString(flag));

	m_functionTypeFlags |= flag;
	return true;
}

//..............................................................................

enum DeclaratorKind {
	DeclaratorKind_Undefined = 0,
	DeclaratorKind_Name,
	DeclaratorKind_UnnamedMethod,
	DeclaratorKind_UnaryBinaryOperator,
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class Declarator: public TypeModifiers {
	friend class DeclTypeCalc;
	friend class Parser;
	friend class NamespaceMgr;
	friend class TypeMgr;

protected:
	DeclaratorKind m_declaratorKind;
	FunctionKind m_functionKind;
	UnOpKind m_unOpKind;
	BinOpKind m_binOpKind;
	QualifiedName m_name;
	lex::LineCol m_pos;
	size_t m_bitCount;
	sl::List<Token> m_bitArrayElementCountInitializer;
	Type* m_baseType;
	AttributeBlock* m_attributeBlock;
	dox::Block* m_doxyBlock;
	sl::List<DeclPointerPrefix> m_pointerPrefixList;
	sl::List<DeclSuffix> m_suffixList;
	sl::List<Token> m_constructor;
	sl::List<Token> m_initializer;

public:
	Declarator();

	bool
	isSimple() const	{
		return m_declaratorKind == DeclaratorKind_Name && m_name.isSimple();
	}

	bool
	isQualified() const {
		return m_declaratorKind == DeclaratorKind_Name ? m_name.isQualified() : !m_name.isEmpty();
	}

	DeclaratorKind
	getDeclaratorKind() const {
		return m_declaratorKind;
	}

	FunctionKind
	getFunctionKind() const {
		return m_functionKind;
	}

	UnOpKind
	getUnOpKind() const {
		return m_unOpKind;
	}

	BinOpKind
	getBinOpKind() const {
		return m_binOpKind;
	}

	void
	setTypeSpecifier(
		TypeSpecifier* typeSpecifier,
		Module* module
	);

	const QualifiedName&
	getName() const {
		return m_name;
	}

	const sl::StringRef&
	getSimpleName() const {
		ASSERT(isSimple());
		return m_name.getFirstAtom().m_name;
	}

	const lex::LineCol&
	getPos() const {
		return m_pos;
	}

	size_t
	getBitCount() const {
		return m_bitCount;
	}

	Type*
	getBaseType() const {
		return m_baseType;
	}

	AttributeBlock*
	getAttributeBlock() const {
		return m_attributeBlock;
	}

	dox::Block*
	getDoxyBlock() const {
		return m_doxyBlock;
	}

	const sl::RcArray<TemplateArgType*>&
	getTemplateArgArray() const {
		ASSERT(m_name.getLastAtom()->m_atomKind == QualifiedNameAtomKind_TemplateDeclSuffix);
		return m_name.getLastAtom()->m_templateDeclArgArray;
	}

	const sl::List<DeclPointerPrefix>&
	getPointerPrefixList() const {
		return m_pointerPrefixList;
	}

	const sl::List<DeclSuffix>&
	getSuffixList() const {
		return m_suffixList;
	}

	bool
	isVoid() const { // for properties, means the full syntax: 'property foo { ... }'
		return m_baseType->getTypeKind() == TypeKind_Void && m_pointerPrefixList.isEmpty();
	}

	DeclFunctionSuffix*
	getFunctionSuffix() {
		sl::Iterator<DeclSuffix> suffix = m_suffixList.getHead();
		return suffix && suffix->getSuffixKind() == DeclSuffixKind_Function ? (DeclFunctionSuffix*)*suffix : NULL;
	}

	Type*
	calcType() const {
		return calcTypeImpl(NULL, NULL);
	}

	Type*
	calcType(Value* elementCountValue) const {
		return calcTypeImpl(elementCountValue, NULL);
	}

	Type*
	calcType(uint_t* flags) const {
		return calcTypeImpl(NULL, flags);
	}

	bool
	addName(sl::String name);

	bool
	addUnnamedMethod(FunctionKind functionKind);

	bool
	addCastOperator(Type* type);

	bool
	addUnaryBinaryOperator(
		UnOpKind unOpKind,
		BinOpKind binOpKind
	);

	void
	addPointerPrefix(uint_t modifiers = 0);

	bool
	addArraySuffix(sl::List<Token>* elementCountInitializer);

	bool
	addAutoSizeArraySuffix();

	DeclFunctionSuffix*
	addFunctionSuffix();

	DeclFunctionSuffix*
	addGetterSuffix();

	bool
	addBitFieldSuffix(size_t bitCount);

	void
	deleteSuffix(DeclSuffix* suffix) {
		m_suffixList.erase(suffix);
	}

protected:
	bool
	preQualify();

	Type*
	calcTypeImpl(
		Value* elementCountValue,
		uint_t* flags
	) const;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
Declarator::Declarator() {
	m_declaratorKind = DeclaratorKind_Undefined;
	m_functionKind = FunctionKind_Undefined;
	m_unOpKind = UnOpKind_Undefined;
	m_binOpKind = BinOpKind_Undefined;
	m_bitCount = 0;
	m_baseType = NULL;
	m_attributeBlock = NULL;
	m_doxyBlock = NULL;
}

inline
void
Declarator::addPointerPrefix(uint_t modifiers) {
	DeclPointerPrefix* prefix = new DeclPointerPrefix;
	prefix->m_typeModifiers = m_typeModifiers | modifiers;
	m_typeModifiers = 0;
	m_pointerPrefixList.insertTail(prefix);
}

inline
bool
Declarator::addArraySuffix(sl::List<Token>* elementCountInitializer) {
	if (m_bitCount) {
		if (!m_bitArrayElementCountInitializer.isEmpty())
			return err::fail("bit field arrays cannot be multi-dimensional");

		sl::takeOver(&m_bitArrayElementCountInitializer, elementCountInitializer);
		return true;
	}

	DeclArraySuffix* suffix = new DeclArraySuffix;
	suffix->m_declarator = this;
	sl::takeOver(&suffix->m_elementCountInitializer, elementCountInitializer);
	m_suffixList.insertTail(suffix);
	return true;
}

inline
bool
Declarator::addAutoSizeArraySuffix() {
	if (m_bitCount)
		return err::fail("bit field arrays cannot be auto-size");

	DeclArraySuffix* suffix = new DeclArraySuffix;
	suffix->m_declarator = this;
	suffix->m_elementCount = -1;
	m_suffixList.insertTail(suffix);
	return true;
}

inline
DeclFunctionSuffix*
Declarator::addFunctionSuffix() {
	DeclFunctionSuffix* suffix = new DeclFunctionSuffix;
	suffix->m_declarator = this;
	m_suffixList.insertTail(suffix);
	return suffix;
}

inline
DeclFunctionSuffix*
Declarator::addGetterSuffix() {
	DeclFunctionSuffix* suffix = new DeclFunctionSuffix;
	suffix->m_suffixKind = DeclSuffixKind_Getter;
	suffix->m_declarator = this;
	m_suffixList.insertHead(suffix);
	return suffix;
}

inline
bool
Declarator::addBitFieldSuffix(size_t bitCount) {
	if (m_bitCount || !m_suffixList.isEmpty() || !m_pointerPrefixList.isEmpty())
		return err::fail("bit field can only be applied to integer type");

	m_bitCount = bitCount;
	return true;
}

inline
bool
Declarator::preQualify() {
	if (m_functionKind && m_functionKind != FunctionKind_Normal)
		return err::fail("cannot further qualify '%s'", getFunctionKindString(m_functionKind));

	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
