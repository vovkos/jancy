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
#include "jnc_ct_OperatorMgr.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_ReactorClassType.h"

namespace jnc {
namespace ct {

//..............................................................................

bool
OperatorMgr::getPropertyThinPtr(
	Property* prop,
	Closure* closure,
	PropertyPtrType* ptrType,
	Value* resultValue
) {
	bool result = getPropertyVtable(prop, ptrType->getTargetType(), closure, resultValue);
	if (!result)
		return false;

	resultValue->overrideType(ptrType);
	return true;
}

bool
OperatorMgr::getPropertyVtable(
	Property* prop,
	PropertyType* type,
	Closure* closure,
	Value* resultValue
) {
	if (prop->isVirtual())
		return getVirtualProperty(prop, type, closure, resultValue);

	*resultValue = prop->getVtableVariable();
	if ((prop->getType()->getFlags() & TypeFlag_Dual) && m_module->hasCodeGen()) // the folded vtable has the same layout, but a different llvm type
		m_module->m_llvmIrBuilder.createBitCast(*resultValue, type->getVtableStructType()->getDataPtrType(DataPtrKind_Thin), resultValue);

	return true;
}

bool
OperatorMgr::getPropertyVtable(
	const Value& opValue,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKindFlags() & TypeKindFlag_PropertyPtr);

	PropertyPtrType* ptrType = (PropertyPtrType*)opValue.getType();
	PropertyPtrKind ptrKind = ptrType->getPtrKind();
	switch (ptrKind) {
	case PropertyPtrKind_Normal:
		break;

	case PropertyPtrKind_Weak:
		return err::fail("cannot invoke weak '%s'", ptrType->getTypeString().sz());

	case PropertyPtrKind_Thin:
		if (opValue.getValueKind() == ValueKind_Property)
			return getPropertyVtable(opValue.getProperty(), ptrType->getTargetType(), opValue.getClosure(), resultValue);

		*resultValue = opValue;
		return true;

	default:
		ASSERT(false);
	}

	PropertyType* propertyType = ptrType->getTargetType();
	PropertyType* stdObjectMemberPropertyType = propertyType->getStdObjectMemberPropertyType();
	Type* vtableType = stdObjectMemberPropertyType->getVtableStructType()->getDataPtrType(DataPtrKind_Thin);
	Type* resultType = propertyType->getVtableStructType()->getDataPtrType(DataPtrKind_Thin);
	Type* closureType = m_module->m_typeMgr.getStdType(StdType_AbstractClassPtr);

	Value closureValue;

	if (!m_module->hasCodeGen()) {
		resultValue->setType(resultType);
		closureValue.setType(closureType);
	} else {
		Value vtableValue;
		m_module->m_llvmIrBuilder.createExtractValue(opValue, 0, NULL, &vtableValue);
		m_module->m_llvmIrBuilder.createExtractValue(opValue, 1, closureType, &closureValue);
		m_module->m_llvmIrBuilder.createBitCast(vtableValue, vtableType, resultValue);
		resultValue->overrideType(resultType);
	}

	Closure* closure = opValue.getClosure();
	if (closure)
		resultValue->setClosure(closure);
	else
		closure = resultValue->createClosure();

	closure->insertThisArgValue(closureValue);
	return true;
}

bool
OperatorMgr::prepareProperty(
	const Value& opValue,
	Value* resultValue
) {
	bool result = prepareOperand(opValue, resultValue, OpFlag_KeepPropertyRef);
	if (!result)
		return false;

	if (!(resultValue->getType()->getTypeKindFlags() & TypeKindFlag_PropertyPtr))
		return err::fail("'%s' is not a property", resultValue->getType()->getTypeString().sz());

	return true;
}

bool
OperatorMgr::getPropertyGetter(
	const Value& rawOpValue,
	Value* resultValue
) {
	bool result;

	Value opValue;
	result = prepareProperty(rawOpValue, &opValue);
	if (!result)
		return false;

	PropertyPtrType* ptrType = (PropertyPtrType*)opValue.getType();
	PropertyType* propertyType = ptrType->hasClosure() ?
		ptrType->getTargetType()->getStdObjectMemberPropertyType() :
		ptrType->getTargetType();

	if (opValue.getValueKind() == ValueKind_Property) {
		resultValue->setFunction(opValue.getProperty()->getGetter(), propertyType->getGetterType());
		resultValue->setClosure(opValue.getClosure());
		return true;
	}

	Value vtableValue;
	result = getPropertyVtable(opValue, &vtableValue);
	if (!result)
		return false;

	size_t index = (propertyType->getFlags() & PropertyTypeFlag_Bindable) ? 1 : 0;
	FunctionPtrType* getterPtrType = propertyType->getGetterType()->getFunctionPtrType(FunctionPtrKind_Thin | PtrTypeFlag_Safe);

	if (!m_module->hasCodeGen())
		resultValue->setType(getterPtrType);
	else {
		Value pfnValue;
		m_module->m_llvmIrBuilder.createGep2(vtableValue, propertyType->getVtableStructType(), index, NULL, &pfnValue);
		m_module->m_llvmIrBuilder.createLoad(pfnValue, getterPtrType, resultValue);
	}

	resultValue->setClosure(vtableValue.getClosure());
	return true;
}

bool
OperatorMgr::getPropertySetter(
	const Value& rawOpValue,
	const Value& argValue,
	Value* resultValue
) {
	bool result;

	Value opValue;
	result = prepareProperty(rawOpValue, &opValue);
	if (!result)
		return false;

	PropertyPtrType* ptrType = (PropertyPtrType*)opValue.getType();
	PropertyType* propertyType = ptrType->hasClosure() ?
		ptrType->getTargetType()->getStdObjectMemberPropertyType() :
		ptrType->getTargetType();

	if (propertyType->isConst()) {
		return err::fail("const '%s' has no setter", propertyType->getTypeString().sz());
	} else {
		ConstKind constKind = getConstKindFromFlags(ptrType->getFlags());
		if (calcCastKindFromConstCast(constKind, ConstKind_None) == CastKind_None)
			return err::fail("'set' is inaccessible via '%s' property pointer", getConstKindString(constKind));
	}

	if (opValue.getValueKind() == ValueKind_Property) {
		resultValue->setOverloadableFunction(
			opValue.getProperty()->getSetter(),
			*propertyType->getSetterType()
		);

		resultValue->setClosure(opValue.getClosure());
		return true;
	}

	FunctionTypeOverload* setterTypeOverload = propertyType->getSetterType();
	size_t i = 0;

	if (setterTypeOverload->isOverloaded()) {
		if (!argValue)
			return err::fail("no argument value to help choose one of '%d' setter overloads", setterTypeOverload->getOverloadCount());

		i = setterTypeOverload->chooseSetterOverload(argValue);
		if (i == -1)
			return err::fail("cannot choose one of '%d' setter overloads", setterTypeOverload->getOverloadCount ());
	}

	FunctionType* setterType = setterTypeOverload->getOverload(i);
	FunctionPtrType* setterPtrType = setterType->getFunctionPtrType(FunctionPtrKind_Thin | PtrTypeFlag_Safe);

	Value vtableValue;
	result = getPropertyVtable(opValue, &vtableValue);
	if (!result)
		return false;

	if (!m_module->hasCodeGen())
		resultValue->setType(setterPtrType);
	else {
		size_t index = (propertyType->getFlags() & PropertyTypeFlag_Bindable) ? 2 : 1;
		index += i;

		Value pfnValue;
		m_module->m_llvmIrBuilder.createGep2(vtableValue, propertyType->getVtableStructType(), index, NULL, &pfnValue);
		m_module->m_llvmIrBuilder.createLoad(pfnValue, setterPtrType, resultValue);
	}

	resultValue->setClosure(vtableValue.getClosure());
	return true;
}

bool
OperatorMgr::getPropertyBinder(
	const Value& rawOpValue,
	Value* resultValue
) {
	bool result;

	Value opValue;
	result = prepareProperty(rawOpValue, &opValue);
	if (!result)
		return false;

	PropertyPtrType* ptrType = (PropertyPtrType*)opValue.getType();
	PropertyType* propertyType = ptrType->hasClosure() ?
		ptrType->getTargetType()->getStdObjectMemberPropertyType() :
		ptrType->getTargetType();

	if (!(propertyType->getFlags() & PropertyTypeFlag_Bindable))
		return err::fail("'%s' has no 'onchanged' binder", propertyType->getTypeString().sz());

	if (opValue.getValueKind() == ValueKind_Property) {
		*resultValue = opValue.getProperty()->getBinder();
		resultValue->setClosure(opValue.getClosure());
		return true;
	}

	Value vtableValue;
	result = getPropertyVtable(opValue, &vtableValue);
	if (!result)
		return false;

	FunctionPtrType* binderPtrType = propertyType->getBinderType()->getFunctionPtrType(FunctionPtrKind_Thin | PtrTypeFlag_Safe);

	if (!m_module->hasCodeGen()) {
		resultValue->setType(binderPtrType);
	} else {
		Value pfnValue;
		m_module->m_llvmIrBuilder.createGep2(vtableValue, propertyType->getVtableStructType(), 0, NULL, &pfnValue);
		m_module->m_llvmIrBuilder.createLoad(pfnValue, binderPtrType, resultValue);
	}

	resultValue->setClosure(vtableValue.getClosure());
	return true;
}

bool
OperatorMgr::getProperty(
	const Value& opValue,
	Value* resultValue
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_PropertyRef);

	if (opValue.getValueKind() == ValueKind_Property) {
		Property* prop = opValue.getProperty();
		if (prop->getFlags() & PropertyFlag_AutoGet) {
			bool result = getPropertyAutoGetValue(opValue, resultValue);
			if (!result)
				return false;

			resultValue->overrideType(getConstKindPtrType(resultValue->getType(), ConstKind_Const)); // only writable via the setter
			return true;
		}
	}

	Value getterValue;
	return
		getPropertyGetter(opValue, &getterValue) &&
		callOperator(getterValue, NULL, resultValue);
}

bool
OperatorMgr::setProperty(
	const Value& opValue,
	const Value& srcValue
) {
	ASSERT(opValue.getType()->getTypeKind() == TypeKind_PropertyRef);

	Value setterValue;
	return
		getPropertySetter(opValue, srcValue, &setterValue) &&
		callOperator(setterValue, srcValue);
}

Type*
OperatorMgr::getPropertyAutoGetValueType(const Value& opValue) {
	if (opValue.getValueKind() != ValueKind_Property ||
		!(opValue.getProperty()->getFlags() & PropertyFlag_AutoGet)) {
		return err::fail<Type*>(NULL, "'%s' has no autoget field", opValue.getType ()->getTypeString().sz());
	}

	Type* type;

	ModuleItem* autoGetValue = opValue.getProperty()->getAutoGetValue();
	type = autoGetValue->getItemKind() == ModuleItemKind_Field ?
		((Field*)autoGetValue)->getType() :
		((Variable*)autoGetValue)->getType();

	return type->getDataPtrType(TypeKind_DataRef, DataPtrKind_Lean);
}

bool
OperatorMgr::getPropertyAutoGetValueType(
	const Value& opValue,
	Value* resultValue
) {
	Type* type = getPropertyAutoGetValueType(opValue);
	if (!type)
		return false;

	resultValue->setType(type);
	return true;
}

bool
OperatorMgr::getPropertyAutoGetValue(
	const Value& opValue,
	Value* resultValue
) {
	if (opValue.getValueKind() != ValueKind_Property ||
		!(opValue.getProperty()->getFlags() & PropertyFlag_AutoGet)) {
		return err::fail("'%s' has no autoget field", opValue.getType ()->getTypeString().sz());
	}

	return getPropertyField(opValue, opValue.getProperty()->getAutoGetValue(), resultValue);
}

Type*
OperatorMgr::getPropertyOnChangedType(const Value& rawOpValue) {
	Value opValue;
	bool result = prepareOperandType(rawOpValue, &opValue, OpFlag_KeepPropertyRef);
	if (!result)
		return NULL;

	if (!(opValue.getType()->getTypeKindFlags() & TypeKindFlag_PropertyPtr) ||
		!(((PropertyPtrType*)opValue.getType())->getTargetType()->getFlags() & PropertyTypeFlag_Bindable)) {
		return err::fail<Type*>(NULL, "'%s' has no bindable event", opValue.getType ()->getTypeString().sz());
	}

	return m_module->m_typeMgr.getStdType(StdType_SimpleEventPtr);
}

bool
OperatorMgr::getPropertyOnChangedType(
	const Value& opValue,
	Value* resultValue
) {
	Type* type = getPropertyOnChangedType(opValue);
	if (!type)
		return false;

	resultValue->setType(type);
	return true;
}

bool
OperatorMgr::getPropertyOnChanged(
	const Value& rawOpValue,
	Value* resultValue
) {
	Value opValue;
	bool result = prepareOperand(rawOpValue, &opValue, OpFlag_KeepPropertyRef);
	if (!result)
		return false;

	if (!(opValue.getType()->getTypeKindFlags() & TypeKindFlag_PropertyPtr) ||
		!(((PropertyPtrType*)opValue.getType())->getTargetType()->getFlags() & PropertyTypeFlag_Bindable)) {
		return err::fail("'%s' has no bindable event", opValue.getType ()->getTypeString().sz());
	}

	if (opValue.getValueKind() == ValueKind_Property) {
		// binding is observation, not a modification: drop the object's const-ness, then convert
		// the multicast (possibly of another compatible class) to a plain event pointer

		result = getPropertyField(opValue, opValue.getProperty()->getOnChanged(), resultValue);
		if (!result)
			return false;

		resultValue->overrideType(getConstKindPtrType(resultValue->getType(), ConstKind_None));
		return castOperator(resultValue, m_module->m_typeMgr.getStdType(StdType_SimpleEventPtr));
	}

	Value binderValue;
	return
		getPropertyBinder(opValue, &binderValue) &&
		callOperator(binderValue, NULL, resultValue);
}

bool
OperatorMgr::addReactorBinding(const Value& opValue) {
	Function* addBindingFunc = getReactorMethod(m_module, ReactorMethod_AddOnChangedBinding);
	Value onChangedValue;

	ASSERT(m_module->m_controlFlowMgr.m_reactorBody);
	m_module->m_controlFlowMgr.m_reactorBody->m_reactionBindingCount++;

	return
		getPropertyOnChanged(opValue, &onChangedValue) &&
		callOperator(
			addBindingFunc,
			m_module->m_functionMgr.getThisValue(),
			Value(
				m_module->m_controlFlowMgr.getReactionIdx(),
				m_module->m_typeMgr.getPrimitiveType(TypeKind_SizeT)
			),
			onChangedValue
		);
}

//..............................................................................

} // namespace ct
} // namespace jnc
