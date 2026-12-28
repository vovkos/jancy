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
#include "jnc_ct_FunctionType.h"
#include "jnc_ct_ClosureClassType.h"
#include "jnc_ct_Module.h"

namespace jnc {
namespace ct {

//..............................................................................

sl::StringRef
getFunctionTypeFlagString(uint_t flags) {
	flags &= (FunctionTypeFlag_User);
	if (!flags)
		return sl::StringRef();

	FunctionTypeFlag flag = getFirstFlag<FunctionTypeFlag>(flags);
	sl::StringRef string0 = jnc::getFunctionTypeFlagString(flag);
	flags &= ~flag;
	if (!flags)
		return string0;

	sl::String string = string0;
	while (flags) {
		flag = getFirstFlag<FunctionTypeFlag>(flags);
		string.appendCu(' ');
		string += jnc::getFunctionTypeFlagString(flag);
		flags &= ~flag;
	}

	return string;
}

//..............................................................................

DerivableType*
FunctionType::getThisTargetType() const {
	Type* thisArgType = getThisArgType();
	if (!thisArgType)
		return NULL;

	TypeKind thisArgTypeKind = thisArgType->getTypeKind();
	switch (thisArgTypeKind) {
	case TypeKind_ClassPtr:
		return ((ClassPtrType*)thisArgType)->getTargetType();

	case TypeKind_DataPtr:
		return (DerivableType*)((DataPtrType*)thisArgType)->getTargetType();

	default:
		ASSERT(false);
		return NULL;
	}
}

void
FunctionType::appendFlagSignature(
	sl::String* string,
	uint_t flags
) {
	if (flags & FunctionTypeFlag_Unsafe)
		string->appendCu('u');

	if (flags & FunctionTypeFlag_Async)
		string->appendCu('a');

	if (flags & (FunctionTypeFlag_ErrorCode | FunctionTypeFlag_AsyncErrorCode))
		string->appendCu('e');
}

sl::StringRef
FunctionType::getTypeModifierString() const {
	sl::String string;

	if (m_flags & (FunctionTypeFlag_ErrorCode | FunctionTypeFlag_AsyncErrorCode))
		string += "errorcode ";

	if (m_flags & FunctionTypeFlag_Async)
		string += "async ";

	if (m_flags & FunctionTypeFlag_Unsafe)
		string += "unsafe ";

	if (!m_callConv->isDefault()) {
		string = m_callConv->getCallConvDisplayString();
		string.appendCu(' ');
	}

	if (!string.isEmpty())
		string.chop(1);

	return string;
}

bool
FunctionType::resolveImports() {
	bool result = m_returnType->ensureNoImports();
	if (!result)
		return false;

	size_t count = m_argArray.getCount();
	for (size_t i = 0; i < count; i++) {
		result = m_argArray[i]->getType()->ensureNoImports();
		if (!result)
			return false;
	}

	updateDualFlags();
	return true;
}

void
FunctionType::updateDualFlags() {
	uint_t flags = m_returnType->getFlags();
	size_t count = m_argArray.getCount();
	for (size_t i = 0; i < count; i++)
		flags |= m_argArray[i]->getType()->getFlags();

	m_flags |= flags & TypeFlag_Dual;
}

FunctionType*
FunctionType::getDualType(
	Type* returnType,
	sl::Array<FunctionArg*>&& argArray
) {
	return (m_flags & ModuleItemFlag_User) ?
		m_module->m_typeMgr.createUserFunctionType(
			m_callConv,
			returnType,
			sl::moveToRcArray(std::move(argArray)),
			m_flags & FunctionTypeFlag_All
		) :
		m_module->m_typeMgr.getFunctionType(
			m_callConv,
			returnType,
			argArray,
			m_flags & FunctionTypeFlag_All
		);
}


Type*
FunctionType::calcFoldedDualType(
	AccessKind accessKind,
	ConstKind constKind
) {
	ASSERT(m_flags & TypeFlag_Dual);

	Type* returnType = m_module->m_typeMgr.getFoldedTypeIfDual(m_returnType, accessKind, constKind);
	size_t count = m_argArray.getCount();
	sl::Array<FunctionArg*> argArray;
	argArray.setCount(count);

	for (size_t i = 0; i < count; i++) {
		FunctionArg* arg = m_argArray[i];
		Type* argType = arg->getType();
		argArray[i] = (argType->getFlags() & TypeFlag_Dual) ?
			m_module->m_typeMgr.cloneFunctionArgOverrideType(arg, m_module->m_typeMgr.foldDualType(argType, accessKind, constKind)) :
			arg;
	}

	return getDualType(returnType, std::move(argArray));
}

bool
FunctionType::calcLayout() {
	bool result = ensureNoImports() && m_returnType->ensureLayout();
	if (!result)
		return false;

	if (m_flags & FunctionTypeFlag_Async) {
		result = m_asyncReturnType->ensureLayout();
		if (!result)
			return false;
	}

	if ((m_flags & FunctionTypeFlag_ErrorCode) && !isErrorCodeType(m_returnType))
		return err::fail("'%s' cannot be used as error code", m_returnType->getTypeString().sz());

	size_t count = m_argArray.getCount();
	for (size_t i = 0; i < count; i++) {
		FunctionArg* arg = m_argArray[i];
		result = arg->getType()->ensureLayout();
		if (!result)
			return false;

		if (arg->getType()->getFlags() & TypeFlag_DualByAccess) // callers & the body would disagree on what may be passed in
			return err::fail("'readonly' is not applicable to argument type '%s'", arg->getType()->getTypeString().sz());
	}

	return m_shortType == this || m_shortType->ensureLayout();
}

void
FunctionType::prepareSignature() {
	sl::String signature;
	uint_t flags = createSignature(
		&signature,
		&m_argSignature,
		m_callConv->getCallConvKind(),
		m_returnType,
		m_argArray,
		m_flags
	);

	m_signature = signature;
	m_flags |= flags & TypeFlag_SignatureMask;
}

sl::StringRef
FunctionType::createItemString(size_t index) {
	switch (index) {
	case TypeStringKind_Prefix:
	case TypeStringKind_DoxyLinkedTextPrefix: {
		Type* returnType = (m_flags & FunctionTypeFlag_Async) ? m_asyncReturnType : m_returnType;
		sl::StringRef modifierString = getTypeModifierString();
		return modifierString.isEmpty() ?
			returnType->getItemString(index) :
			returnType->getItemString(index) + ' ' + modifierString;
		}

	case TypeStringKind_Suffix:
		return createArgString<false>();

	case TypeStringKind_DoxyLinkedTextSuffix:
		return createArgString<true>();

	case TypeStringKind_DoxyTypeString: {
		sl::String string = Type::createItemString(index);
		appendDoxyArgString(&string);
		return string;
		}

	default:
		return Type::createItemString(index);
	}
}

template <bool IsDoxyLinkedText>
sl::String
FunctionType::createArgString() {
	sl::String string;

	if (m_argArray.isEmpty())
		string = (m_flags & FunctionTypeFlag_VarArg) ? "(...)" : "()";
	else {
		string.copyCu('(');
		m_argArray[0]->appendArgString<IsDoxyLinkedText>(&string);

		size_t count = m_argArray.getCount();
		for (size_t i = 1; i < count; i++) {
			string += ", ";
			m_argArray[i]->appendArgString<IsDoxyLinkedText>(&string);
		}

		if (m_flags & FunctionTypeFlag_VarArg)
			string += ", ...)";
		else
			string.appendCu(')');
	}

	Type* returnType = (m_flags & FunctionTypeFlag_Async) ? m_asyncReturnType : m_returnType;
	string += returnType->getTypeStringSuffix();
	return string;
}

void
FunctionType::prepareLlvmType() {
	m_callConv->prepareFunctionType(this);
	ASSERT(m_llvmType);
}

void
FunctionType::prepareLlvmDiType() {
	m_llvmDiType = m_module->m_llvmDiBuilder.createSubroutineType(this);
}

void
FunctionType::appendDoxyArgString(sl::String* string) const {
	size_t count = m_argArray.getCount();
	for (size_t i = 0; i < count; i++) {
		FunctionArg* arg = m_argArray[i];
		if (arg->getStorageKind() == StorageKind_This)
			continue;

		Type* type = arg->getType();
		string->appendFormat(
			"<param>\n"
			"<declname>%s</declname>\n"
			"<type>%s</type>\n"
			"<array>%s</array>\n",
			arg->getName().sz(),
			type->getDoxyLinkedTextPrefix().sz(),
			type->getTypeStringSuffix().sz()
		);

		if (arg->hasInitializer())
			string->appendFormat(
				"<defval>%s</defval>\n",
				arg->getInitializerString_xml().sz()
			);

		string->append("</param>\n");
	}

	if (m_flags & FunctionTypeFlag_VarArg)
		string->append(
			"<param>\n"
			"<type>...</type>\n"
			"</param>\n"
		);
}

bool
FunctionType::deduceTemplateArgs(
	sl::Array<Type*>* templateArgTypeArray,
	Type* referenceType
) {
	if (referenceType->getTypeKind() != TypeKind_Function) {
		setTemplateArgDeductionError(referenceType);
		return false;
	}

	FunctionType* type = (FunctionType*)referenceType;

	size_t argCount = m_argArray.getCount();
	if (type->m_argArray.getCount() != argCount) {
		setTemplateArgDeductionError(referenceType);
		return false;
	}

	bool result = m_returnType->deduceTemplateArgs(templateArgTypeArray, type->m_returnType);
	if (!result)
		return false;

	for (size_t i = 0; i < argCount; i++) {
		result = m_argArray[i]->getType()->deduceTemplateArgs(
			templateArgTypeArray,
			type->m_argArray[i]->getType()
		);

		if (!result)
			return false;
	}

	return true;
}

bool
FunctionType::createThin2FatClosureType() {
	FunctionClosureClassType* closureType = m_module->m_typeMgr.getFunctionClosureClassType(this, this, NULL, NULL, 0, -1);

	bool result =
		closureType->ensureLayout() &&
		closureType->require() &&
		closureType->getThunkFunction()->require();

	if (!result)
		return false;

	m_thin2FatClosureType = closureType;
	return true;
}

//..............................................................................

} // namespace ct
} // namespace jnc
