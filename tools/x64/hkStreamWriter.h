#pragma once

#include "hkReferencedObject.h"
#ifndef FNV_HAVOK_HKBASE_H
#include "hkBool.h"
#endif
#include "hkResult.h"

// Native vtable for the PC hkStreamWriter (hkStdioStreamWriter 0x010CE6F4).
class hkStreamWriter : public hkReferencedObject {
public:
    enum SeekWhence { STREAM_SET = 0, STREAM_CUR = 1, STREAM_END = 2 };
    virtual hkBool isOk() const;
    virtual int write(const void* buf, int len) = 0;
    virtual void flush();
    virtual hkBool seekTellSupported() const;
    virtual hkResult seek(int offset, SeekWhence whence);
    virtual int tell() const;

    // These are misattributed statistics collector calls in matching units.
    // Leave them unresolved until the callers have the actual receiver type.
    void WriteField(const void* field, const void* data, int flags);
    void WriteArray(int kind, const void* field, const void* data, int bytes, void* allocation);
    void hkStatisticsCollector_addNormalChunk(const void* name, const void* p, int size, int allocated);
};
