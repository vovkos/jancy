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
#include "jnc_rtl_DynamicLayout.h"
#include "jnc_rtl_IntrospectionLib.h"
#include "jnc_rtl_Type.h"
#include "jnc_rt_Runtime.h"
#include "jnc_ct_Module.h"
#include "jnc_ct_ClassType.h"
#include "jnc_Runtime.h"
#include "jnc_CallSite.h"
#include "jnc_Construct.h"

namespace jnc {
namespace rtl {

//..............................................................................

JNC_DEFINE_CLASS_TYPE(
	DynamicLayoutSink,
	"jnc.DynamicLayoutSink",
	sl::g_nullGuid,
	-1
)

JNC_BEGIN_TYPE_FUNCTION_MAP(DynamicLayoutSink)
	JNC_MAP_CONSTRUCTOR(&jnc::construct<DynamicLayoutSink>)
JNC_END_TYPE_FUNCTION_MAP()

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

JNC_DEFINE_OPAQUE_CLASS_TYPE(
	DynamicLayout,
	"jnc.DynamicLayout",
	sl::g_nullGuid,
	-1,
	DynamicLayout,
	&DynamicLayout::markOpaqueGcRoots
)

JNC_BEGIN_TYPE_FUNCTION_MAP(DynamicLayout)
	JNC_MAP_FUNCTION("init", &jnc::construct<DynamicLayout>)
	JNC_MAP_DESTRUCTOR(&jnc::destruct<DynamicLayout>)
	JNC_MAP_FUNCTION("reset", &DynamicLayout::reset_0)
	JNC_MAP_OVERLOAD(&DynamicLayout::reset_1)
	JNC_MAP_FUNCTION("closeAllGroups", &DynamicLayout::closeAllGroups)
	JNC_MAP_FUNCTION("resume", &DynamicLayout::resume)
	JNC_MAP_FUNCTION("asyncScanTo", &DynamicLayout::asyncScanTo)
	JNC_MAP_FUNCTION("addStruct", &DynamicLayout::addStruct)
	JNC_MAP_FUNCTION("addArray", &DynamicLayout::addArray)
	JNC_MAP_FUNCTION("addField", &DynamicLayout::addField)
	JNC_MAP_FUNCTION("addBitField", &DynamicLayout::addBitField)
	JNC_MAP_FUNCTION("addBitArray", &DynamicLayout::addBitArray)
	JNC_MAP_FUNCTION("openGroup", &DynamicLayout::openGroup)
	JNC_MAP_FUNCTION("closeGroupsTo", &DynamicLayout::closeGroupsTo)
JNC_END_TYPE_FUNCTION_MAP()

//..............................................................................

static
ModuleItemDecl*
getRtlDecl(
	ct::ModuleItemDecl* decl,
	const Variant* dynamicAttrArray,
	size_t dynamicAttrCount
) {
	if (!decl)
		return NULL;

	if (!dynamicAttrCount)
		return rtl::getModuleItemDecl(decl);

	Runtime* runtime = getCurrentThreadRuntime();
	ct::Module* module = runtime->getModule();
	NoCollectRegion noCollectRegion(runtime);

	ct::AttributeBlock* attributeBlock = module->m_attributeMgr.createDynamicAttributeBlock(decl);
	ct::ModuleItemDecl* dynamicDecl = new ct::ModuleItemDecl;
	dynamicDecl->copyDecl(decl, attributeBlock);

	const sl::Array<ct::Attribute*>& attributeArray = attributeBlock->getAttributeArray();
	size_t totalCount = attributeArray.getCount();
	const Variant* p = dynamicAttrArray;
	const Variant* end = p + dynamicAttrCount;

	for (size_t i = 0; i < totalCount; i++)
		if (attributeArray[i]->getFlags() & ct::AttributeFlag_DynamicValue) {
			ASSERT(p < end);
			attributeBlock->setDynamicAttributeValue(i, *p++);
		}

	ASSERT(p == end);

	// rtl::AttributeBlock & rtl::ModuleItemDecl take ownership

	AttributeBlock* attributeBlock_rtl = (AttributeBlock*)runtime->getGcHeap()->createIntrospectionClass(
		attributeBlock,
		jnc_StdType_AttributeBlock
	);

	ModuleItemDecl* decl_rtl = (ModuleItemDecl*)runtime->getGcHeap()->createIntrospectionClass(
		dynamicDecl,
		jnc_StdType_ModuleItemDecl
	);

	decl_rtl->initializeDynamicDecl(attributeBlock_rtl);
	return decl_rtl;
}

static
DataPtr
createLastErrorPtr() {
	err::ErrorRef error = err::getLastError();

	GcHeap* gcHeap = getCurrentThreadGcHeap();
	ASSERT(gcHeap);

	DataPtr errorPtr = gcHeap->tryAllocateBuffer(error->m_size);
	if (errorPtr.m_p)
		memcpy(errorPtr.m_p, error, error->m_size);

	return errorPtr;
}

//..............................................................................

void
JNC_CDECL
DynamicLayout::markOpaqueGcRoots(GcHeap* gcHeap) {
	gcHeap->markClassPtr(m_currentDecl);
	gcHeap->markClassPtr(m_currentType);

	size_t count = m_groupStack.getCount();
	for (size_t i = 0; i < count; i++)
		gcHeap->markClassPtr(m_groupStack[i].m_decl);
}

void
JNC_CDECL
DynamicLayout::reset_0(
	uint_t mode,
	DynamicLayoutSink* sink,
	DataPtr ptr,
	size_t size
) {
	m_mode = mode;
	m_sink = sink;
	reset_1(ptr, size);
}

void
JNC_CDECL
DynamicLayout::reset_1(
	DataPtr ptr,
	size_t size
) {
	m_buffer->clear();
	m_promise = NULL;
	m_ptr = limitDataPtr(ptr, size); // prevent data access beyond the end-of-buffer
	m_size = 0;
	m_bufferSize = size;
	m_currentDecl = NULL;
	m_currentType = NULL;
	m_pendingNotification.reset();
	m_groupStack.clear();
	m_groupDepth = 0;
	m_lastBitFieldType = NULL;
	m_state = DynamicLayoutState_Normal;
}

size_t
JNC_CDECL
DynamicLayout::resume(
	DataPtr ptr,
	size_t size
) {
	if (!m_promise || !isAwaiting()) {
		err::setError("dynamic layout is not in a resumable state");
		dynamicThrow();
	}

	char* p0 = (char*)ptr.m_p;
	char* p = p0;
	char* end = p + size;

	while (p < end && isAwaiting()) {
		size_t bufferLeftover = end - p;
		size_t packetLeftover = 0;
		Variant awaitResult = g_nullVariant;

		switch (m_state) {
		case DynamicLayoutState_AwaitSize:
			ASSERT(m_size > m_bufferSize);
			packetLeftover = m_size - m_bufferSize;
			if (bufferLeftover < packetLeftover) { // not yet
				m_bufferSize = m_buffer->append(p, bufferLeftover);
				return size;
			}

			break;

		case DynamicLayoutState_AwaitChar: {
			char* p2 = (char*)memchr(p, m_awaitChar, bufferLeftover);
			if (!p2) { // not yet
				m_bufferSize = m_buffer->append(p, bufferLeftover);
				return size;
			}

			packetLeftover = p2 - p; // not including the char!
			size_t distance = m_bufferSize + packetLeftover - m_size;

			ct::Module* module = m_promise->m_ifaceHdr.m_box->m_type->getModule();
			awaitResult.create(&distance, module->m_typeMgr.getPrimitiveType(TypeKind_SizeT));
			break;
			}

		default:
			ASSERT(false);
		}

		m_bufferSize = m_buffer->append(p, packetLeftover);
		m_state = DynamicLayoutState_Normal; // this await is satisified (a pending notification may stop it)
		p += packetLeftover;

		m_ptr = m_buffer->m_ptr;

		// completing the promise resumes the layout coroutine; on a sink error, it throws at its await
		// (on a stop, it escapes after its await)

		if (m_pendingNotification && sendPendingNotification() == DynamicLayoutSinkResult_Error)
			m_promise->complete(g_nullVariant, createLastErrorPtr());
		else
			m_promise->complete(awaitResult, g_nullDataPtr);
	}

	return p - p0;
}

Promise*
JNC_CDECL
DynamicLayout::asyncScanTo(char c) {
	if (isAwaiting()) {
		err::setError("dynamic layout is not in an awaitable state");
		dynamicThrow();
	}

	char* p0 = (char*)m_ptr.m_p;
	char* p = p0 + m_size;
	char* end = p0 + m_bufferSize;
	char* p2 = p < end ? (char*)memchr(p, c, end - p) : NULL;

	if (!p2) {
		if (m_mode == DynamicLayoutMode_Stream && m_state != DynamicLayoutState_Stopped) {
			prepareForAwait();
			m_state = DynamicLayoutState_AwaitChar;
			m_awaitChar = c;
			return m_promise;
		}

		p2 = end; // not in the stream mode (or stopped -- never await) -- report the end of buffer
	}

	preparePromise();
	size_t distance = p2 - p;
	ct::Module* module = m_box->m_type->getModule();
	Variant result;
	result.create(&distance, module->m_typeMgr.getPrimitiveType(TypeKind_SizeT));
	m_promise->complete(result, g_nullDataPtr);
	return m_promise;
}

inline
size_t
getArraySize(
	ct::Type* type,
	size_t elementCount
) {
	if (elementCount && type->getSize() >= (size_t)-1 / elementCount) // -1 is reserved for errors
		return err::fail<size_t>(-1, "dynamic array size overflow");

	return type->getSize() * elementCount;
}

inline
DynamicLayout::SizeStatus
DynamicLayout::addSize(
	size_t size,
	bool isAsync
) {
	if (size > m_sizeLimit || m_size > m_sizeLimit - size)
		return err::fail<SizeStatus>(SizeStatus_Error, "dynamic layout size overflow");

	m_size += size;
	if (m_size <= m_bufferSize)
		return SizeStatus_Complete;
	else if (!isAsync || m_mode != DynamicLayoutMode_Stream)
		return err::fail<SizeStatus>(SizeStatus_Error, "dynamic layout buffer underflow");

	prepareForAwait();
	m_state = DynamicLayoutState_AwaitSize; // the sink will be notified in resume()
	return SizeStatus_Incomplete;
}

DynamicLayout::SizeStatus
DynamicLayout::addBits(
	ct::Type* type,
	uint_t bitCount,
	size_t elementCount,
	uint_t ptrTypeFlags,
	bool isAsync,
	size_t* resultOffset,
	uint_t* resultBitOffset
) {
	ASSERT(ptrTypeFlags & PtrTypeFlag_BitField);

	size_t baseTypeBitCount = type->getSize() * 8;
	if (bitCount > baseTypeBitCount)
		return err::fail<SizeStatus>(SizeStatus_Error, "type of bit field too small for number of bits");

	if (!elementCount) { // the next bit field still continues the last one
		*resultOffset = m_size;
		*resultBitOffset = 0;
		return SizeStatus_Complete;
	}

	bool isMerged = m_lastBitFieldType && m_lastBitFieldType->isEqual(type);

	size_t bitOffset;
	if (ptrTypeFlags & PtrTypeFlag_BigEndian) {
		isMerged = isMerged && m_lastBitOffset >= bitCount;
		bitOffset = (isMerged ? m_lastBitOffset : baseTypeBitCount) - bitCount;
	} else {
		size_t lastBitEnd = m_lastBitOffset + m_lastBitCount;
		isMerged = isMerged && lastBitEnd + bitCount <= baseTypeBitCount;
		bitOffset = isMerged ? lastBitEnd : 0;
	}

	uint_t lastBitOffset;
	size_t lastUnitIdx = getBitArrayElementPos(
		baseTypeBitCount,
		(uint_t)bitOffset,
		bitCount,
		ptrTypeFlags,
		elementCount - 1,
		&lastBitOffset
	);

	SizeStatus status = SizeStatus_Complete;
	size_t offset = m_size;
	size_t newUnitCount = lastUnitIdx + 1;
	if (isMerged) { // shares the unit with the last bit field, which is complete by now
		offset -= type->getSize();
		newUnitCount--;
	}

	if (newUnitCount) {
		size_t size = getArraySize(type, newUnitCount);
		if (size == -1)
			return SizeStatus_Error;

		status = addSize(size, isAsync);
		if (status == SizeStatus_Error)
			return SizeStatus_Error;
	}

	m_lastBitFieldType = type;
	m_lastBitOffset = lastBitOffset;
	m_lastBitCount = bitCount;
	*resultOffset = offset;
	*resultBitOffset = (uint_t)bitOffset;
	return status;
}

size_t
JNC_CDECL
DynamicLayout::addStruct(
	ct::StructType* type,
	bool isAsync
) {
	if (m_state == DynamicLayoutState_Stopped)
		return m_size;

	size_t offset = m_size;
	size_t size = type->getSize();
	SizeStatus status = addSize(size, isAsync);
	if (status == SizeStatus_Error)
		return -1;

	if (m_sink) {
		m_currentType = rtl::getType(type);
		if (status != SizeStatus_Complete)
			m_pendingNotification.setupStruct(offset);
		else {
			DynamicLayoutSinkResult result = m_sink->onStruct(m_currentType, offset, m_ptr.getOffsetPtr(offset));
			m_currentType = NULL;
			if (!processSinkResult(result))
				return -1;
		}
	}

	m_lastBitFieldType = NULL;
	return offset;
}

size_t
JNC_CDECL
DynamicLayout::addArray(
	ct::ModuleItemDecl* decl,
	const Variant* dynamicAttrArray,
	size_t dynamicAttrCount,
	ct::Type* type,
	size_t elementCount,
	uint_t ptrTypeFlags,
	bool isAsync
) {
	if (m_state == DynamicLayoutState_Stopped)
		return m_size;

	size_t offset = m_size;
	size_t size = getArraySize(type, elementCount);
	if (size == -1)
		return -1;

	SizeStatus status = addSize(size, isAsync);
	if (status == SizeStatus_Error)
		return -1;

	if (m_sink) {
		m_currentDecl = getRtlDecl(decl, dynamicAttrArray, dynamicAttrCount);
		m_currentType = rtl::getType(type);

		if (status != SizeStatus_Complete)
			m_pendingNotification.setupArray(elementCount, ptrTypeFlags, offset);
		else {
			DynamicLayoutSinkResult result = m_sink->onArray(
				m_currentDecl,
				m_currentType,
				elementCount,
				ptrTypeFlags,
				offset,
				m_ptr.getOffsetPtr(offset)
			);

			m_currentDecl = NULL;
			m_currentType = NULL;
			if (!processSinkResult(result))
				return -1;
		}
	}

	m_lastBitFieldType = NULL;
	return offset;
}

size_t
JNC_CDECL
DynamicLayout::addField(
	ct::ModuleItemDecl* decl,
	const Variant* dynamicAttrArray,
	size_t dynamicAttrCount,
	ct::Type* type,
	uint_t ptrTypeFlags,
	bool isAsync
) {
	if (m_state == DynamicLayoutState_Stopped)
		return m_size;

	size_t offset = m_size;
	size_t size = type->getSize();
	SizeStatus status = addSize(size, isAsync);
	if (status == SizeStatus_Error)
		return -1;

	if (m_sink) {
		m_currentDecl = getRtlDecl(decl, dynamicAttrArray, dynamicAttrCount);
		m_currentType = rtl::getType(type);

		if (status != SizeStatus_Complete)
			m_pendingNotification.setupField(ptrTypeFlags, offset);
		else {
			DynamicLayoutSinkResult result = m_sink->onField(
				m_currentDecl,
				m_currentType,
				ptrTypeFlags,
				offset,
				m_ptr.getOffsetPtr(offset)
			);

			m_currentDecl = NULL;
			m_currentType = NULL;
			if (!processSinkResult(result))
				return -1;
		}
	}

	m_lastBitFieldType = NULL;
	return offset;
}

uint64_t
JNC_CDECL
DynamicLayout::addBitField(
	ct::ModuleItemDecl* decl,
	const Variant* dynamicAttrArray,
	size_t dynamicAttrCount,
	ct::Type* type,
	uint_t bitCount,
	uint_t ptrTypeFlags,
	bool isAsync
) {
	if (m_state == DynamicLayoutState_Stopped)
		return (uint64_t)m_size << 8;

	size_t offset;
	uint_t bitOffset;
	SizeStatus status = addBits(type, bitCount, 1, ptrTypeFlags, isAsync, &offset, &bitOffset);
	if (status == SizeStatus_Error)
		return -1;

	if (m_sink) {
		m_currentDecl = getRtlDecl(decl, dynamicAttrArray, dynamicAttrCount);
		m_currentType = rtl::getType(type);

		if (status != SizeStatus_Complete)
			m_pendingNotification.setupBitField(
				bitOffset,
				bitCount,
				ptrTypeFlags,
				offset
			);
		else {
			DynamicLayoutSinkResult result = m_sink->onBitField(
				m_currentDecl,
				m_currentType,
				bitOffset,
				bitCount,
				ptrTypeFlags,
				offset,
				m_ptr.getOffsetPtr(offset)
			);

			m_currentDecl = NULL;
			m_currentType = NULL;
			if (!processSinkResult(result))
				return -1;
		}
	}

	return ((uint64_t)offset << 8) | bitOffset;
}

uint64_t
JNC_CDECL
DynamicLayout::addBitArray(
	ct::ModuleItemDecl* decl,
	const Variant* dynamicAttrArray,
	size_t dynamicAttrCount,
	ct::Type* type,
	uint_t bitCount,
	size_t elementCount,
	uint_t ptrTypeFlags,
	bool isAsync
) {
	if (m_state == DynamicLayoutState_Stopped)
		return (uint64_t)m_size << 8;

	size_t offset;
	uint_t bitOffset;
	SizeStatus status = addBits(type, bitCount, elementCount, ptrTypeFlags, isAsync, &offset, &bitOffset);
	if (status == SizeStatus_Error)
		return -1;

	if (m_sink) {
		m_currentDecl = getRtlDecl(decl, dynamicAttrArray, dynamicAttrCount);
		m_currentType = rtl::getType(type);

		if (status != SizeStatus_Complete)
			m_pendingNotification.setupBitArray(
				bitOffset,
				bitCount,
				elementCount,
				ptrTypeFlags,
				offset
			);
		else {
			DynamicLayoutSinkResult result = m_sink->onBitArray(
				m_currentDecl,
				m_currentType,
				bitOffset,
				bitCount,
				elementCount,
				ptrTypeFlags,
				offset,
				m_ptr.getOffsetPtr(offset)
			);

			m_currentDecl = NULL;
			m_currentType = NULL;
			if (!processSinkResult(result))
				return -1;
		}
	}

	return ((uint64_t)offset << 8) | bitOffset;
}

size_t
JNC_CDECL
DynamicLayout::openGroup(
	ct::ModuleItemDecl* decl,
	const Variant* dynamicAttrArray,
	size_t dynamicAttrCount
) {
	if (m_state == DynamicLayoutState_Stopped)
		return m_size;

	Group group;
	group.m_offset = m_size;
	group.m_decl = m_sink ? getRtlDecl(decl, dynamicAttrArray, dynamicAttrCount) : NULL;
	m_groupStack.append(group); // gc-marked from now on
	m_groupDepth++;

	if (m_sink) {
		DynamicLayoutSinkResult result = m_sink->onGroupOpened(group.m_decl, group.m_offset);
		if (!processSinkResult(result)) { // the group is not open -- no close notification
			m_groupStack.pop();
			m_groupDepth--;
			return -1;
		}
	}

	return group.m_offset;
}

DynamicLayoutSinkResult
JNC_CDECL
DynamicLayout::closeGroupsTo(size_t depth) {
	// never throws: each group gets closed even if the sink fails;
	// the first error is NOT preserved -- the last failing sink sets the error

	DynamicLayoutSinkResult result = DynamicLayoutSinkResult_Continue;
	size_t end = m_size < m_bufferSize ? m_size : m_bufferSize; // don't pass bytes beyond the end-of-buffer

	while (m_groupStack.getCount() > depth) {
		if (m_sink) {
			Group group = m_groupStack.getBack(); // keep it on the stack (gc-marked) during the call
			DynamicLayoutSinkResult closeResult = notifyGroupClosed(group, end);
			if (closeResult < 0)
				result = DynamicLayoutSinkResult_Error;
			else if (closeResult == DynamicLayoutSinkResult_Stop) {
				m_state = DynamicLayoutState_Stopped;
				if (result != DynamicLayoutSinkResult_Error)
					result = DynamicLayoutSinkResult_Stop;
			}
		}

		m_groupStack.pop();
	}

	m_groupDepth = m_groupStack.getCount();
	return result;
}

DynamicLayoutSinkResult
DynamicLayout::notifyGroupClosed(
	const Group& group,
	size_t end
) {
	// a protected call site -- a throwing sink can't leave the group open

	size_t offset = group.m_offset < end ? group.m_offset : end;
	DynamicLayoutSinkResult result = DynamicLayoutSinkResult_Error;
	bool isOk;

	JNC_BEGIN_CALL_SITE(getCurrentThreadRuntime())
		result = m_sink->onGroupClosed(group.m_decl, group.m_offset, m_ptr.getOffsetPtr(offset), end - offset);
	JNC_END_CALL_SITE_EX(&isOk)

	return isOk ? result : DynamicLayoutSinkResult_Error;
}

bool
DynamicLayout::processSinkResult(DynamicLayoutSinkResult result) {
	if (result < 0)
		return false;

	if (result == DynamicLayoutSinkResult_Stop)
		m_state = DynamicLayoutState_Stopped;

	return true;
}

void
DynamicLayout::prepareForAwait() {
	ASSERT(m_mode == DynamicLayoutMode_Stream);

	if (m_buffer->m_ptr.m_p != m_ptr.m_p) // initial invokation
		m_buffer->copy(m_ptr.m_p, m_bufferSize);

	preparePromise();
}

void
DynamicLayout::preparePromise() {
	if (!m_auxPromise) {
		m_auxPromise = m_promise;
		m_promise = createClass<PromiseImpl>(getCurrentThreadRuntime());
	} else {
		PromiseImpl* promise = m_auxPromise;
		m_auxPromise = m_promise;
		m_promise = promise;
		promise->reset();
	}
}

DynamicLayoutSinkResult
DynamicLayout::sendPendingNotification() {
	ASSERT(m_pendingNotification.m_sectionKind && m_sink);

	DynamicLayoutSinkResult result;
	DataPtr ptr = m_ptr.getOffsetPtr(m_pendingNotification.m_offset);
	switch (m_pendingNotification.m_sectionKind) {
	case DynamicLayoutSectionKind_Struct:
		result = m_sink->onStruct(m_currentType, m_pendingNotification.m_offset, ptr);
		break;

	case DynamicLayoutSectionKind_Array:
		if (m_pendingNotification.m_ptrTypeFlags & PtrTypeFlag_BitField)
			result = m_sink->onBitArray(
				m_currentDecl,
				m_currentType,
				m_pendingNotification.m_bitOffset,
				m_pendingNotification.m_bitCount,
				m_pendingNotification.m_elementCount,
				m_pendingNotification.m_ptrTypeFlags,
				m_pendingNotification.m_offset,
				ptr
			);
		else
			result = m_sink->onArray(
				m_currentDecl,
				m_currentType,
				m_pendingNotification.m_elementCount,
				m_pendingNotification.m_ptrTypeFlags,
				m_pendingNotification.m_offset,
				ptr
			);

		break;

	case DynamicLayoutSectionKind_Field:
		if (m_pendingNotification.m_ptrTypeFlags & PtrTypeFlag_BitField)
			result = m_sink->onBitField(
				m_currentDecl,
				m_currentType,
				m_pendingNotification.m_bitOffset,
				m_pendingNotification.m_bitCount,
				m_pendingNotification.m_ptrTypeFlags,
				m_pendingNotification.m_offset,
				ptr
			);
		else
			result = m_sink->onField(
				m_currentDecl,
				m_currentType,
				m_pendingNotification.m_ptrTypeFlags,
				m_pendingNotification.m_offset,
				ptr
			);

		break;

	default:
		ASSERT(false);
		result = DynamicLayoutSinkResult_Continue;
	}

	m_pendingNotification.reset();
	m_currentDecl = NULL;
	m_currentType = NULL;
	processSinkResult(result);
	return result;
}

//..............................................................................

} // namespace rtl
} // namespace jnc
