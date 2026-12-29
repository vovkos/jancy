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
#include "jnc_rt_Runtime.h"

#include "jnc_DynamicExtensionLibHost.h"
#include "jnc_Error.h"
#include "jnc_Capability.h"
#include "jnc_AttributeBlock.h"
#include "jnc_Type.h"
#include "jnc_ArrayType.h"
#include "jnc_EnumType.h"
#include "jnc_DerivableType.h"
#include "jnc_Function.h"
#include "jnc_Property.h"
#include "jnc_Namespace.h"
#include "jnc_Variant.h"
#include "jnc_Variable.h"
#include "jnc_Module.h"
#include "jnc_Unit.h"
#include "jnc_Runtime.h"
#include "jnc_GcHeap.h"

//..............................................................................

static jnc_ErrorFuncTable g_errorFuncTable = {
	sizeof(jnc_ErrorFuncTable),
	jnc_getLastError,
	jnc_setError,
	jnc_setErrno,
	jnc_setStringError,
	jnc_getErrorDescription_v,
};

static jnc_CapabilityFuncTable g_capabilityFuncTable = {
	sizeof(jnc_CapabilityFuncTable ),
	jnc_isEveryCapabilityEnabled,
	jnc_isCapabilityEnabled,
	jnc_readCapabilityParam,
};


static jnc_ModuleItemDeclFuncTable g_moduleItemDeclFuncTable = {
	sizeof(jnc_ModuleItemDeclFuncTable),
	jnc_ModuleItemDecl_getName,
	jnc_ModuleItemDecl_getStorageKind,
	jnc_ModuleItemDecl_getAccessKind,
	jnc_ModuleItemDecl_getAttributeBlock,
	jnc_ModuleItemDecl_findAttribute,
	jnc_ModuleItemDecl_getAttributeValue,
	jnc_ModuleItemDecl_findAttributeValue,
	jnc_ModuleItemDecl_getParentUnit,
	jnc_ModuleItemDecl_getParentNamespace,
	jnc_ModuleItemDecl_getDeclItem,
	jnc_ModuleItemDecl_getLine,
	jnc_ModuleItemDecl_getCol,
};

static jnc_ModuleItemFuncTable g_moduleItemFuncTable = {
	sizeof(jnc_ModuleItemFuncTable),
	jnc_ModuleItem_getModule,
	jnc_ModuleItem_getItemKind,
	jnc_ModuleItem_getFlags,
	jnc_ModuleItem_getDecl,
	jnc_ModuleItem_getNamespace,
	jnc_ModuleItem_getType,
	jnc_ModuleItem_getItemString,
};

static jnc_AttributeFuncTable g_attributeFuncTable = {
	sizeof(jnc_AttributeFuncTable),
};

static jnc_AttributeBlockFuncTable g_attributeBlockFuncTable = {
	sizeof(jnc_AttributeBlockFuncTable),
	jnc_AttributeBlock_getAttributeCount,
	jnc_AttributeBlock_getAttribute,
	jnc_AttributeBlock_findAttribute,
	jnc_AttributeBlock_getAttributeValue,
	jnc_AttributeBlock_findAttributeValue,
};

static jnc_NamespaceFuncTable g_namespaceFuncTable = {
	sizeof(jnc_NamespaceFuncTable),
	jnc_Namespace_isReady,
	jnc_Namespace_getNamespaceKind,
	jnc_Namespace_getItemCount,
	jnc_Namespace_getItem,
	jnc_Namespace_findDirectChildItem,
	jnc_Namespace_findItem,
	jnc_Namespace_findItemNoParse,
};

static jnc_GlobalNamespaceFuncTable g_globalNamespaceFuncTable = {
	sizeof(jnc_GlobalNamespaceFuncTable),
};

static jnc_VariableFuncTable g_variableFuncTable = {
	sizeof(jnc_VariableFuncTable),
	jnc_Variable_getPtrTypeFlags,
	jnc_Variable_hasInitializer,
	jnc_Variable_getInitializerString_v,
};

static jnc_FunctionFuncTable g_functionFuncTable = {
	sizeof(jnc_FunctionFuncTable),
	jnc_Function_getFunctionKind,
	jnc_Function_isMember,
	jnc_Function_isUnusedExternal,
	jnc_Function_getMachineCode,
};

static jnc_FunctionOverloadFuncTable g_functionOverloadFuncTable = {
	sizeof(jnc_FunctionFuncTable),
	jnc_FunctionOverload_getFunctionKind,
	jnc_FunctionOverload_getOverloadCount,
	jnc_FunctionOverload_getOverload,
};

static jnc_PropertyFuncTable g_propertyFuncTable = {
	sizeof(jnc_PropertyFuncTable),
	jnc_Property_getGetter,
	jnc_Property_getSetter,
};

static jnc_TypedefFuncTable g_typedefFuncTable = {
	sizeof(jnc_TypedefFuncTable),
};

static jnc_TypeFuncTable g_typeFuncTable = {
	sizeof(jnc_TypeFuncTable),
	jnc_Type_getTypeKind,
	jnc_Type_getSize,
	jnc_Type_getSignature,
	jnc_Type_getTypeString,
	jnc_Type_isEqual,
	jnc_Type_getArrayType,
	jnc_Type_getBitFieldDataPtrType,
	jnc_Type_getDataPtrType,
	jnc_Type_ensureLayout,
	jnc_Type_ensureNoImports,
	jnc_Type_markGcRoots,
};

static jnc_NamedTypeFuncTable g_namedTypeFuncTable = {
	sizeof(jnc_NamedTypeFuncTable),
};

static jnc_BaseTypeSlotFuncTable g_baseTypeSlotFuncTable = {
	sizeof(jnc_BaseTypeSlotFuncTable),
	jnc_BaseTypeSlot_getOffset,
	jnc_BaseTypeSlot_getVtableIndex,
};

static jnc_FieldFuncTable g_fieldFuncTable = {
	sizeof(jnc_FieldFuncTable),
	jnc_Field_getType,
	jnc_Field_getBitOffset,
	jnc_Field_getBitCount,
	jnc_Field_getPtrTypeFlags,
	jnc_Field_getOffset,
	jnc_Field_getBitArrayElementCount,
};

static jnc_DerivableTypeFuncTable g_derivableTypeFuncTable = {
	sizeof(jnc_DerivableTypeFuncTable),
	jnc_DerivableType_getStaticConstructor,
	jnc_DerivableType_getConstructor,
	jnc_DerivableType_getDestructor,
	jnc_DerivableType_getUnaryOperator,
	jnc_DerivableType_getBinaryOperator,
	jnc_DerivableType_getCallOperator,
	jnc_DerivableType_findCastOperator,
};

static jnc_ArrayTypeFuncTable g_arrayTypeFuncTable = {
	sizeof(jnc_ArrayTypeFuncTable),
	jnc_ArrayType_getElementType,
	jnc_ArrayType_getElementCount,
};

static jnc_FunctionArgFuncTable g_functionArgFuncTable = {
	sizeof(jnc_FunctionArgFuncTable),
};

static jnc_FunctionTypeFuncTable g_functionTypeFuncTable = {
	sizeof(jnc_FunctionTypeFuncTable),
	jnc_FunctionType_getReturnType,
	jnc_FunctionType_getArgCount,
	jnc_FunctionType_getArg,
	jnc_FunctionType_getFunctionPtrType,
	jnc_FunctionType_getShortType,
};

static jnc_PropertyTypeFuncTable g_propertyTypeFuncTable = {
	sizeof(jnc_PropertyTypeFuncTable),
};

static jnc_EnumConstFuncTable g_enumConstFuncTable = {
	sizeof(jnc_EnumConstFuncTable),
	jnc_EnumConst_getValue,
};

static jnc_EnumTypeFuncTable g_enumTypeFuncTable = {
	sizeof(jnc_EnumTypeFuncTable),
	jnc_EnumType_getBaseType,
	jnc_EnumType_getRootType,
	jnc_EnumType_getConstCount,
	jnc_EnumType_getConst,
};

static jnc_StructTypeFuncTable g_structTypeFuncTable = {
	sizeof(jnc_StructTypeFuncTable),
};

static jnc_UnionTypeFuncTable g_unionTypeFuncTable = {
	sizeof(jnc_UnionTypeFuncTable),
};

static jnc_ClassTypeFuncTable g_classTypeFuncTable = {
	sizeof(jnc_ClassTypeFuncTable),
	jnc_ClassType_getClassTypeKind,
	jnc_ClassType_getIfaceStructType,
	jnc_ClassType_getClassPtrType,
};

static jnc_MulticastClassTypeFuncTable g_multicastClassTypeFuncTable = {
	sizeof(jnc_MulticastClassTypeFuncTable),
	jnc_MulticastClassType_getTargetType,
	jnc_MulticastClassType_getMethod,
};

static jnc_McSnapshotClassTypeFuncTable g_mcSnapshotClassTypeFuncTable = {
	sizeof(jnc_McSnapshotClassTypeFuncTable),
	jnc_McSnapshotClassType_getTargetType,
	jnc_McSnapshotClassType_getMethod,
};

static jnc_DataPtrTypeFuncTable g_dataPtrTypeFuncTable = {
	sizeof(jnc_DataPtrTypeFuncTable),
	jnc_DataPtrType_getPtrKind,
	jnc_DataPtrType_getTargetType,
	jnc_DataPtrType_getBitOffset,
	jnc_DataPtrType_getBitCount,
};

static jnc_ClassPtrTypeFuncTable g_classPtrTypeFuncTable = {
	sizeof(jnc_ClassPtrTypeFuncTable),
	jnc_ClassPtrType_getPtrKind,
	jnc_ClassPtrType_getTargetType,
};

static jnc_FunctionPtrTypeFuncTable g_functionPtrTypeFuncTable = {
	sizeof(jnc_FunctionPtrTypeFuncTable),
	jnc_FunctionPtrType_getPtrKind,
	jnc_FunctionPtrType_getTargetType,
};

static jnc_PropertyPtrTypeFuncTable g_propertyPtrTypeFuncTable = {
	sizeof(jnc_PropertyPtrTypeFuncTable),
};

static jnc_VariantFuncTable g_variantFuncTable = {
	sizeof(jnc_VariantFuncTable),
	jnc_Variant_create,
	jnc_Variant_cast,
	jnc_Variant_unaryOperator,
	jnc_Variant_binaryOperator,
	jnc_Variant_relationalOperator,
	jnc_Variant_getMember,
	jnc_Variant_setMember,
	jnc_Variant_getElement,
	jnc_Variant_setElement,
	jnc_Variant_hash,
	jnc_Variant_format_v,
};

static jnc_StringFuncTable g_stringFuncTable = {
	sizeof(jnc_StringFuncTable),
	jnc_String_sz,
	jnc_String_setPtr,
};

static jnc_PromiseFuncTable g_promiseFuncTable = {
	sizeof(jnc_PromiseFuncTable),
	jnc_createPromise,
	jnc_Promise_complete,
};

static jnc_UnitFuncTable g_unitFuncTable = {
	sizeof(jnc_UnitFuncTable),
	jnc_Unit_getLib,
	jnc_Unit_getFilePath,
	jnc_Unit_getFileName,
	jnc_Unit_getDir,
};

static jnc_ModuleFuncTable g_moduleFuncTable = {
	sizeof(jnc_ModuleFuncTable),
	jnc_Module_getName,
	jnc_Module_getGlobalNamespace,
	jnc_Module_getStdNamespace,
	jnc_Module_getPrimitiveType,
	jnc_Module_getStdType,
	jnc_Module_getExtensionSourceFileIterator,
	jnc_Module_getNextExtensionSourceFile,
	jnc_Module_findExtensionLibItem,
	jnc_Module_getExtensionLibFilePath,
	jnc_Module_mapVariable,
	jnc_Module_mapFunction,
	jnc_Module_addSource,
	jnc_Module_getImportDirIterator,
	jnc_Module_getNextImportDir,
	jnc_Module_addImportDir,
	jnc_Module_addImport,
	jnc_Module_addSourceImport,
	jnc_Module_addOpaqueClassTypeInfo,
	jnc_Module_addStaticLib,
	jnc_Module_require,
	jnc_Module_requireType,
	jnc_Module_parse,
	jnc_Module_parseFile,
	jnc_Module_parseImports,
	jnc_Module_compile,
	jnc_Module_jit,
	jnc_Module_getLlvmIrString_v,
};

static jnc_RuntimeFuncTable g_runtimeFuncTable = {
	sizeof(jnc_RuntimeFuncTable),
	jnc_Runtime_create,
	jnc_Runtime_destroy,
	jnc_Runtime_getModule,
	jnc_Runtime_getGcHeap,
	jnc_Runtime_isAborted,
	jnc_Runtime_startup,
	jnc_Runtime_shutdown,
	jnc_Runtime_abort,
	jnc_Runtime_initializeCallSite,
	jnc_Runtime_uninitializeCallSite,
	jnc_Runtime_setSjljFrame,
	jnc_Runtime_getUserData,
	jnc_Runtime_setUserData,
	jnc_getCurrentThreadRuntime,
	jnc_getCurrentThreadTls,
	jnc_dynamicThrow,
	jnc_saveSignalInfo,
	jnc_primeClass,
};

static jnc_GcHeapFuncTable g_gcHeapFuncTable = {
	sizeof(jnc_GcHeapFuncTable),
	jnc_GcHeap_getRuntime,
	jnc_GcHeap_getStats,
	jnc_GcHeap_getSizeTriggers,
	jnc_GcHeap_setSizeTriggers,
	jnc_GcHeap_collect,
	jnc_GcHeap_enterNoCollectRegion,
	jnc_GcHeap_leaveNoCollectRegion,
	jnc_GcHeap_enterWaitRegion,
	jnc_GcHeap_leaveWaitRegion,
	jnc_GcHeap_allocateClass,
	jnc_GcHeap_tryAllocateClass,
	jnc_GcHeap_allocateData,
	jnc_GcHeap_tryAllocateData,
	jnc_GcHeap_allocateArray,
	jnc_GcHeap_tryAllocateArray,
	jnc_GcHeap_allocateBuffer,
	jnc_GcHeap_tryAllocateBuffer,
	jnc_GcHeap_createDataPtrValidator,
	jnc_GcHeap_createForeignDataBox,
	jnc_GcHeap_createForeignBufferPtr,
	jnc_GcHeap_invalidateDataPtrValidator,
	jnc_GcHeap_weakMark,
	jnc_GcHeap_markData,
	jnc_GcHeap_markClass,
	jnc_GcHeap_markVariant,
	jnc_GcHeap_addBoxToCallSite,
};

static jnc_StdHashTableFuncTable g_stdHashTableFuncTable = {
	sizeof(jnc_StdHashTableFuncTable),
	jnc_createStdHashTable,
	jnc_StdHashTable_clear,
	jnc_StdHashTable_find,
	jnc_StdHashTable_add,
	jnc_StdHashTable_remove,
	jnc_StdHashTable_removeKey,
};

static jnc_StdRbTreeFuncTable g_stdRbTreeFuncTable = {
	sizeof(jnc_StdRbTreeFuncTable),
	jnc_createStdRbTree,
	jnc_StdRbTree_clear,
	jnc_StdRbTree_find,
	jnc_StdRbTree_add,
	jnc_StdRbTree_remove,
	jnc_StdRbTree_removeKey,
};

static jnc_StdBufferFuncTable g_stdBufferFuncTable = {
	sizeof(jnc_StdBufferFuncTable),
	jnc_createStdBuffer,
	jnc_StdBuffer_reserve,
	jnc_StdBuffer_copy,
	jnc_StdBuffer_insert,
	jnc_StdBuffer_remove,
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

jnc_DynamicExtensionLibHost jnc_g_dynamicExtensionLibHostImpl = {
	sizeof(jnc_DynamicExtensionLibHost),
	err::getErrorMgr(),
	&g_errorFuncTable,
	&g_capabilityFuncTable,
	&g_moduleItemDeclFuncTable,
	&g_moduleItemFuncTable,
	&g_attributeFuncTable,
	&g_attributeBlockFuncTable,
	&g_namespaceFuncTable,
	&g_globalNamespaceFuncTable,
	&g_variableFuncTable,
	&g_functionFuncTable,
	&g_functionOverloadFuncTable,
	&g_propertyFuncTable,
	&g_typedefFuncTable,
	&g_typeFuncTable,
	&g_namedTypeFuncTable,
	&g_baseTypeSlotFuncTable,
	&g_fieldFuncTable,
	&g_derivableTypeFuncTable,
	&g_arrayTypeFuncTable,
	&g_functionArgFuncTable,
	&g_functionTypeFuncTable,
	&g_propertyTypeFuncTable,
	&g_enumConstFuncTable,
	&g_enumTypeFuncTable,
	&g_structTypeFuncTable,
	&g_unionTypeFuncTable,
	&g_classTypeFuncTable,
	&g_multicastClassTypeFuncTable,
	&g_mcSnapshotClassTypeFuncTable,
	&g_dataPtrTypeFuncTable,
	&g_classPtrTypeFuncTable,
	&g_functionPtrTypeFuncTable,
	&g_propertyPtrTypeFuncTable,
	&g_variantFuncTable,
	&g_stringFuncTable,
	&g_promiseFuncTable,
	&g_unitFuncTable,
	&g_moduleFuncTable,
	&g_runtimeFuncTable,
	&g_gcHeapFuncTable,
	&g_stdHashTableFuncTable,
	&g_stdRbTreeFuncTable,
	&g_stdBufferFuncTable,
};

//..............................................................................
