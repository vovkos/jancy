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
#include "jnc_std_Buffer.h"
#include "jnc_std_StdLib.h"
#include "jnc_CallSite.h"

namespace jnc {
namespace std {

//..............................................................................

JNC_DEFINE_CLASS_TYPE(
	Buffer,
	"std.Buffer",
	g_stdLibGuid,
	StdLibCacheSlot_Buffer
)

JNC_BEGIN_TYPE_FUNCTION_MAP(Buffer)
	JNC_MAP_FUNCTION("reserve", &Buffer::reserve)
	JNC_MAP_FUNCTION("copy", &Buffer::copy)
	JNC_MAP_FUNCTION("insert", &Buffer::insert)
	JNC_MAP_FUNCTION("remove", &Buffer::remove)
JNC_END_TYPE_FUNCTION_MAP()

//..............................................................................

bool
JNC_CDECL
Buffer::reserve(size_t size) {
	if (size <= m_maxSize)
		return true;

	size_t maxSize = m_size ? sl::getPowerOf2Ge(size) : sl::align<16>(size);

	GcHeap* gcHeap = getCurrentThreadGcHeap();
	DataPtr ptr = gcHeap->tryAllocateBuffer(maxSize);
	if (!ptr.m_p)
		return false;

	memcpy(ptr.m_p, m_ptr.m_p, m_size);
	m_ptr = ptr;
	m_maxSize = maxSize;
	return true;
}

size_t
Buffer::copy_u(
	const void* src,
	size_t size
) {
	bool result = reserve(size);
	if (!result)
		return -1;

	if (src)
		memcpy(m_ptr.m_p, src, size);
	else
		memset(m_ptr.m_p, 0, size);

	m_size = size;
	return size;
}

size_t
Buffer::insert_u(
	size_t offset,
	const void* src,
	size_t size
) {
	size_t newSize = m_size + size;
	bool result = reserve(newSize);
	if (!result)
		return -1;

	if (offset > m_size)
		offset = m_size;

	char* p = (char*)m_ptr.m_p;

	if (offset < m_size)
		memmove(p + offset + size, p + offset, m_size - offset);

	if (src)
		memcpy(p + offset, src, size);
	else
		memset(p + offset, 0, size);

	m_size = newSize;
	return newSize;
}

size_t
JNC_CDECL
Buffer::remove(
	size_t offset,
	size_t size
) {
	if (offset > m_size)
		offset = m_size;

	size_t maxRemoveSize = m_size - offset;
	if (size > maxRemoveSize)
		size = maxRemoveSize;

	if (!size)
		return m_size;

	size_t newSize = m_size - size;
	size_t tailIdx = offset + size;
	char* p = (char*)m_ptr.m_p;
	memmove(p + offset, p + tailIdx, m_size - tailIdx);
	m_size = newSize;
	return newSize;
}

//..............................................................................

} // namespace std
} // namespace jnc
