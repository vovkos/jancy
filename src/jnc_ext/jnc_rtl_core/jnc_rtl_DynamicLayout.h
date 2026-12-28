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

#include "jnc_ExtensionLib.h"
#include "jnc_DynamicLayoutSection.h"
#include "jnc_StdBuffer.h"
#include "jnc_rtl_Promise.h"

namespace jnc {
namespace rtl {

class ModuleItemDecl;
class Type;
class DynamicLayoutSink;

JNC_DECLARE_CLASS_TYPE(DynamicLayoutSink)
JNC_DECLARE_OPAQUE_CLASS_TYPE(DynamicLayout)

//..............................................................................

typedef
DynamicLayoutSinkResult
DynamicLayoutSink_OnStructFunc(
	DynamicLayoutSink* sink,
	Type* type,
	size_t offset,
	DataPtr ptr
);

typedef
DynamicLayoutSinkResult
DynamicLayoutSink_OnArrayFunc(
	DynamicLayoutSink* sink,
	ModuleItemDecl* decl,
	Type* type,
	size_t elementCount,
	uint_t ptrTypeFlags,
	size_t offset,
	DataPtr ptr
);

typedef
DynamicLayoutSinkResult
DynamicLayoutSink_OnFieldFunc(
	DynamicLayoutSink* sink,
	ModuleItemDecl* decl,
	Type* type,
	uint_t ptrTypeFlags,
	size_t offset,
	DataPtr ptr
);

typedef
DynamicLayoutSinkResult
DynamicLayoutSink_OnBitFieldFunc(
	DynamicLayoutSink* sink,
	ModuleItemDecl* decl,
	Type* type,
	uint_t bitOffset,
	uint_t bitCount,
	uint_t ptrTypeFlags,
	size_t offset,
	DataPtr ptr
);

typedef
DynamicLayoutSinkResult
DynamicLayoutSink_OnBitArrayFunc(
	DynamicLayoutSink* sink,
	ModuleItemDecl* decl,
	Type* type,
	uint_t bitOffset,
	uint_t bitCount,
	size_t elementCount,
	uint_t ptrTypeFlags,
	size_t offset,
	DataPtr ptr
);

typedef
DynamicLayoutSinkResult
DynamicLayoutSink_OnGroupOpenedFunc(
	DynamicLayoutSink* sink,
	ModuleItemDecl* decl,
	size_t offset
);

typedef
DynamicLayoutSinkResult
DynamicLayoutSink_OnGroupClosedFunc(
	DynamicLayoutSink* sink,
	ModuleItemDecl* decl,
	size_t offset,
	DataPtr ptr,
	size_t size
);

// mirrors the vtable of jnc.DynamicLayoutSink

struct DynamicLayoutSinkVtable {
	DynamicLayoutSink_OnStructFunc* m_onStructFunc;
	DynamicLayoutSink_OnArrayFunc* m_onArrayFunc;
	DynamicLayoutSink_OnFieldFunc* m_onFieldFunc;
	DynamicLayoutSink_OnBitFieldFunc* m_onBitFieldFunc;
	DynamicLayoutSink_OnBitArrayFunc* m_onBitArrayFunc;
	DynamicLayoutSink_OnGroupOpenedFunc* m_onGroupOpenedFunc;
	DynamicLayoutSink_OnGroupClosedFunc* m_onGroupClosedFunc;
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class DynamicLayoutSink: public IfaceHdr {
public:
	JNC_DECLARE_CLASS_TYPE_STATIC_METHODS(DynamicLayoutSink)

public:
	uint64_t m_detailLevel;

public:
	DynamicLayoutSink() {
		m_detailLevel = -1;
	}

	DynamicLayoutSinkResult
	onStruct(
		Type* type,
		size_t offset,
		DataPtr ptr
	) {
		return ((DynamicLayoutSinkVtable*)m_vtable)->m_onStructFunc(this, type, offset, ptr);
	}

	DynamicLayoutSinkResult
	onArray(
		ModuleItemDecl* decl,
		Type* type,
		size_t elementCount,
		uint_t ptrTypeFlags,
		size_t offset,
		DataPtr ptr
	) {
		return ((DynamicLayoutSinkVtable*)m_vtable)->m_onArrayFunc(this, decl, type, elementCount, ptrTypeFlags, offset, ptr);
	}

	DynamicLayoutSinkResult
	onField(
		ModuleItemDecl* decl,
		Type* type,
		uint_t ptrTypeFlags,
		size_t offset,
		DataPtr ptr
	) {
		return ((DynamicLayoutSinkVtable*)m_vtable)->m_onFieldFunc(this, decl, type, ptrTypeFlags, offset, ptr);
	}

	DynamicLayoutSinkResult
	onBitField(
		ModuleItemDecl* decl,
		Type* type,
		uint_t bitOffset,
		uint_t bitCount,
		uint_t ptrTypeFlags,
		size_t offset,
		DataPtr ptr
	) {
		return ((DynamicLayoutSinkVtable*)m_vtable)->m_onBitFieldFunc(this, decl, type, bitOffset, bitCount, ptrTypeFlags, offset, ptr);
	}

	DynamicLayoutSinkResult
	onBitArray(
		ModuleItemDecl* decl,
		Type* type,
		uint_t bitOffset,
		uint_t bitCount,
		size_t elementCount,
		uint_t ptrTypeFlags,
		size_t offset,
		DataPtr ptr
	) {
		return ((DynamicLayoutSinkVtable*)m_vtable)->m_onBitArrayFunc(this, decl, type, bitOffset, bitCount, elementCount, ptrTypeFlags, offset, ptr);
	}

	DynamicLayoutSinkResult
	onGroupOpened(
		ModuleItemDecl* decl,
		size_t offset
	) {
		return ((DynamicLayoutSinkVtable*)m_vtable)->m_onGroupOpenedFunc(this, decl, offset);
	}

	DynamicLayoutSinkResult
	onGroupClosed(
		ModuleItemDecl* decl,
		size_t offset,
		DataPtr ptr,
		size_t size
	) {
		return ((DynamicLayoutSinkVtable*)m_vtable)->m_onGroupClosedFunc(this, decl, offset, ptr, size);
	}
};

//..............................................................................

enum DynamicLayoutMode {
	DynamicLayoutMode_Block,
	DynamicLayoutMode_Stream,
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

class DynamicLayout: public IfaceHdr {
public:
	JNC_DECLARE_CLASS_TYPE_STATIC_METHODS(DynamicLayout)

protected:
	enum SizeStatus {
		SizeStatus_Error = -1,
		SizeStatus_Complete,
		SizeStatus_Incomplete,
	};

	struct NotificationParams { // a pending data section notification (stream mode)
		DynamicLayoutSectionKind m_sectionKind;
		size_t m_offset;
		size_t m_elementCount; // arrays
		uint_t m_bitOffset;    // bitfields & bitfield arrays
		uint_t m_bitCount;
		uint_t m_ptrTypeFlags;

		NotificationParams() {
			reset();
		}

		operator bool() const {
			return m_sectionKind != DynamicLayoutSectionKind_Undefined;
		}

		void
		reset() {
			memset(this, 0, sizeof(NotificationParams));
		}

		void
		setupStruct(size_t offset) {
			setup(DynamicLayoutSectionKind_Struct, 0, offset);
		}

		void
		setupArray(
			size_t elementCount,
			uint_t ptrTypeFlags,
			size_t offset
		) {
			setup(DynamicLayoutSectionKind_Array, ptrTypeFlags, offset);
			m_elementCount = elementCount;
		}

		void
		setupField(
			uint_t ptrTypeFlags,
			size_t offset
		) {
			setup(DynamicLayoutSectionKind_Field, ptrTypeFlags, offset);
		}

		void
		setupBitField(
			uint_t bitOffset,
			uint_t bitCount,
			uint_t ptrTypeFlags,
			size_t offset
		) {
			setup(DynamicLayoutSectionKind_Field, ptrTypeFlags, offset);
			m_bitOffset = bitOffset;
			m_bitCount = bitCount;
		}

		void
		setupBitArray(
			uint_t bitOffset,
			uint_t bitCount,
			size_t elementCount,
			uint_t ptrTypeFlags,
			size_t offset
		) {
			setupArray(elementCount, ptrTypeFlags, offset);
			m_bitOffset = bitOffset;
			m_bitCount = bitCount;
		}

	protected:
		void
		setup(
			DynamicLayoutSectionKind sectionKind,
			uint_t ptrTypeFlags,
			size_t offset
		);
	};

	struct Group {
		ModuleItemDecl* m_decl;
		size_t m_offset;
	};

public:
	ClassBox<StdBuffer> m_buffer;
	PromiseImpl* m_promise;
	PromiseImpl* m_auxPromise;
	DynamicLayoutSink* m_sink;
	DataPtr m_ptr;
	size_t m_size;
	size_t m_bufferSize;
	size_t m_sizeLimit;
	uint_t m_mode;
	DynamicLayoutState m_state;
	char m_awaitChar;
	size_t m_groupDepth; // the number of open groups

protected:
	ModuleItemDecl* m_currentDecl;
	Type* m_currentType;
	NotificationParams m_pendingNotification;
	sl::Array<Group> m_groupStack;
	ct::Type* m_lastBitFieldType;
	size_t m_lastBitOffset;
	size_t m_lastBitCount;

public:
	DynamicLayout() {
		m_sizeLimit = -1; // the rest is zero-initialized
	}

	void
	JNC_CDECL
	markOpaqueGcRoots(GcHeap* gcHeap);

	bool
	isAwaiting() {
		return m_state == DynamicLayoutState_AwaitSize || m_state == DynamicLayoutState_AwaitChar;
	}

	void
	JNC_CDECL
	clear() {
		reset_0(DynamicLayoutMode_Block, NULL, g_nullDataPtr, 0);
	}

	void
	JNC_CDECL
	reset_0(
		uint_t mode,
		DynamicLayoutSink* sink,
		DataPtr ptr,
		size_t size
	);

	void
	JNC_CDECL
	reset_1(
		DataPtr ptr,
		size_t size
	);

	DynamicLayoutSinkResult
	JNC_CDECL
	closeAllGroups() {
		return closeGroupsTo(0);
	}

	size_t
	JNC_CDECL
	resume(
		DataPtr ptr,
		size_t size
	);

	Promise*
	JNC_CDECL
	asyncScanTo(char c);

	size_t
	JNC_CDECL
	addStruct(
		ct::StructType* type,
		bool isAsync
	);

	size_t
	JNC_CDECL
	addArray(
		ct::ModuleItemDecl* decl,
		const Variant* dynamicAttrArray,
		size_t dynamicAttrCount,
		ct::Type* type,
		size_t elementCount,
		uint_t ptrTypeFlags,
		bool isAsync
	);

	size_t
	JNC_CDECL
	addField(
		ct::ModuleItemDecl* decl,
		const Variant* dynamicAttrArray,
		size_t dynamicAttrCount,
		ct::Type* type,
		uint_t ptrTypeFlags,
		bool isAsync
	);

	uint64_t
	JNC_CDECL
	addBitField(
		ct::ModuleItemDecl* decl,
		const Variant* dynamicAttrArray,
		size_t dynamicAttrCount,
		ct::Type* type,
		uint_t bitCount,
		uint_t ptrTypeFlags,
		bool isAsync
	);

	uint64_t
	JNC_CDECL
	addBitArray(
		ct::ModuleItemDecl* decl,
		const Variant* dynamicAttrArray,
		size_t dynamicAttrCount,
		ct::Type* type,
		uint_t bitCount,
		size_t elementCount,
		uint_t ptrTypeFlags,
		bool isAsync
	);

	size_t
	JNC_CDECL
	openGroup(
		ct::ModuleItemDecl* decl,
		const Variant* dynamicAttrArray,
		size_t dynamicAttrCount
	);

	DynamicLayoutSinkResult
	JNC_CDECL
	closeGroupsTo(size_t depth);

protected:
	SizeStatus
	addSize(
		size_t size,
		bool isAsync
	);

	SizeStatus
	addBits( // continues the last bit field, if possible
		ct::Type* type,
		uint_t bitCount,
		size_t elementCount,
		uint_t ptrTypeFlags,
		bool isAsync,
		size_t* offset,
		uint_t* bitOffset
	);

	void
	prepareForAwait();

	void
	preparePromise();

	DynamicLayoutSinkResult
	sendPendingNotification();

	bool
	processSinkResult(DynamicLayoutSinkResult result);

	DynamicLayoutSinkResult
	notifyGroupClosed(
		const Group& group,
		size_t end
	);
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
void
DynamicLayout::NotificationParams::setup(
	DynamicLayoutSectionKind sectionKind,
	uint_t ptrTypeFlags,
	size_t offset
) {
	m_sectionKind = sectionKind;
	m_offset = offset;
	m_elementCount = 0;
	m_bitOffset = 0;
	m_bitCount = 0;
	m_ptrTypeFlags = ptrTypeFlags;
}

//..............................................................................

} // namespace rtl
} // namespace jnc
