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

#define _JNC_DYNAMICLAYOUT_H

#include "jnc_RuntimeStructs.h"
#include "jnc_ModuleItem.h"

typedef struct jnc_DynamicLayout     jnc_DynamicLayout;
typedef struct jnc_DynamicLayoutSink jnc_DynamicLayoutSink;

//..............................................................................

#ifdef __cplusplus
struct jnc_DynamicLayoutSink: jnc_IfaceHdr {
};
#endif

//..............................................................................

enum jnc_DynamicLayoutMode {
	jnc_DynamicLayoutMode_Block = 0,
	jnc_DynamicLayoutMode_Stream,
};

typedef enum jnc_DynamicLayoutMode jnc_DynamicLayoutMode;

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// the mode is set from outside (create, reset); the state is internal

enum jnc_DynamicLayoutState {
	jnc_DynamicLayoutState_Normal = 0,
	jnc_DynamicLayoutState_AwaitSize, // awaiting (size - bufferSize) more bytes (stream mode)
	jnc_DynamicLayoutState_AwaitChar, // awaiting awaitChar, scanning since size (stream mode)
	jnc_DynamicLayoutState_Stopped,   // a sink returned Stop (sticky until reset)
};

typedef enum jnc_DynamicLayoutState jnc_DynamicLayoutState;

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// returned by sink notification callbacks

enum jnc_DynamicLayoutSinkResult {
	jnc_DynamicLayoutSinkResult_Error = -1, // the layout fails (the sink has set the error)
	jnc_DynamicLayoutSinkResult_Stop,       // the layout escapes to the end of dylayout (no error)
	jnc_DynamicLayoutSinkResult_Continue,
};

typedef enum jnc_DynamicLayoutSinkResult jnc_DynamicLayoutSinkResult;

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

JNC_EXTERN_C
jnc_DynamicLayout*
jnc_createDynamicLayout(
	jnc_Runtime* runtime,
	uint_t mode,
	jnc_DynamicLayoutSink* sink,
	jnc_DataPtr ptr,
	size_t size
);

JNC_EXTERN_C
size_t
jnc_DynamicLayout_getSize(jnc_DynamicLayout* layout);

JNC_EXTERN_C
size_t
jnc_DynamicLayout_getBufferSize(jnc_DynamicLayout* layout);

JNC_EXTERN_C
size_t
jnc_DynamicLayout_getSizeLimit(jnc_DynamicLayout* layout);

JNC_EXTERN_C
void
jnc_DynamicLayout_setSizeLimit(
	jnc_DynamicLayout* layout,
	size_t size
);

JNC_EXTERN_C
uint_t
jnc_DynamicLayout_getMode(jnc_DynamicLayout* layout);

JNC_EXTERN_C
jnc_DynamicLayoutSink*
jnc_DynamicLayout_getSink(jnc_DynamicLayout* layout);

JNC_EXTERN_C
jnc_DynamicLayoutState
jnc_DynamicLayout_getState(jnc_DynamicLayout* layout);

JNC_EXTERN_C
char
jnc_DynamicLayout_getAwaitChar(jnc_DynamicLayout* layout);

JNC_EXTERN_C
void
jnc_DynamicLayout_reset(
	jnc_DynamicLayout* layout,
	uint_t mode,
	jnc_DynamicLayoutSink* sink,
	jnc_DataPtr ptr,
	size_t size
);

JNC_INLINE
void
jnc_DynamicLayout_clear(jnc_DynamicLayout* layout) {
	jnc_DynamicLayout_reset(layout, jnc_DynamicLayoutMode_Block, NULL, jnc_g_nullDataPtr, 0);
}

JNC_EXTERN_C
jnc_DynamicLayoutSinkResult
jnc_DynamicLayout_closeAllGroups(jnc_DynamicLayout* layout);

JNC_EXTERN_C
size_t
jnc_DynamicLayout_resume(
	jnc_DynamicLayout* layout,
	jnc_DataPtr ptr,
	size_t size
);

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

#ifdef __cplusplus
struct jnc_DynamicLayout: jnc_IfaceHdr {
	size_t
	getSize() {
		return jnc_DynamicLayout_getSize(this);
	}

	size_t
	getBufferSize() {
		return jnc_DynamicLayout_getBufferSize(this);
	}

	size_t
	getSizeLimit() {
		return jnc_DynamicLayout_getSizeLimit(this);
	}

	void
	setSizeLimit(size_t limit) {
		return jnc_DynamicLayout_setSizeLimit(this, limit);
	}

	uint_t
	getMode() {
		return jnc_DynamicLayout_getMode(this);
	}

	jnc_DynamicLayoutSink*
	getSink() {
		return jnc_DynamicLayout_getSink(this);
	}

	jnc_DynamicLayoutState
	getState() {
		return jnc_DynamicLayout_getState(this);
	}

	char
	getAwaitChar() {
		return jnc_DynamicLayout_getAwaitChar(this);
	}

	void
	clear() {
		jnc_DynamicLayout_clear(this);
	}

	void
	reset(
		uint_t mode,
		jnc_DynamicLayoutSink* sink,
		jnc_DataPtr ptr,
		size_t size
	) {
		jnc_DynamicLayout_reset(this, mode, sink, ptr, size);
	}

	jnc_DynamicLayoutSinkResult
	closeAllGroups() {
		return jnc_DynamicLayout_closeAllGroups(this);
	}

	size_t
	resume(
		jnc_DataPtr ptr,
		size_t size
	) {
		return jnc_DynamicLayout_resume(this, ptr, size);
	}
};
#endif

//::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

#ifdef __cplusplus

namespace jnc {

typedef jnc_DynamicLayout     DynamicLayout;
typedef jnc_DynamicLayoutSink DynamicLayoutSink;
typedef jnc_DynamicLayoutMode DynamicLayoutMode;
typedef jnc_DynamicLayoutState DynamicLayoutState;
typedef jnc_DynamicLayoutSinkResult DynamicLayoutSinkResult;

const DynamicLayoutMode
	DynamicLayoutMode_Block  = jnc_DynamicLayoutMode_Block,
	DynamicLayoutMode_Stream = jnc_DynamicLayoutMode_Stream;

const DynamicLayoutState
	DynamicLayoutState_Normal    = jnc_DynamicLayoutState_Normal,
	DynamicLayoutState_AwaitSize = jnc_DynamicLayoutState_AwaitSize,
	DynamicLayoutState_AwaitChar = jnc_DynamicLayoutState_AwaitChar,
	DynamicLayoutState_Stopped   = jnc_DynamicLayoutState_Stopped;

const DynamicLayoutSinkResult
	DynamicLayoutSinkResult_Error    = jnc_DynamicLayoutSinkResult_Error,
	DynamicLayoutSinkResult_Stop     = jnc_DynamicLayoutSinkResult_Stop,
	DynamicLayoutSinkResult_Continue = jnc_DynamicLayoutSinkResult_Continue;

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
DynamicLayout*
createDynamicLayout(Runtime* runtime) {
	return jnc_createDynamicLayout(runtime, DynamicLayoutMode_Block, NULL, g_nullDataPtr, 0);
}

inline
DynamicLayout*
createDynamicLayout(
	Runtime* runtime,
	DynamicLayoutSink* sink,
	DataPtr ptr,
	size_t size
) {
	return jnc_createDynamicLayout(runtime, DynamicLayoutMode_Block, sink, ptr, size);
}

inline
DynamicLayout*
createDynamicLayout(
	Runtime* runtime,
	uint_t mode,
	DynamicLayoutSink* sink,
	DataPtr ptr,
	size_t size
) {
	return jnc_createDynamicLayout(runtime, mode, sink, ptr, size);
}

//..............................................................................

} // namespace jnc

#endif // __cplusplus
