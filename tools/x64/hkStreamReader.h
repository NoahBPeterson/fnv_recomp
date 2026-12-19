#pragma once

#include "hkBool.h"
#include "hkReferencedObject.h"
#include "hkResult.h"

// PC hkStdioStreamReader vtable, 0x010CE6C0. All offsets are byte counts.
class hkStreamReader : public hkReferencedObject {
public:
    virtual hkBool isOk() const = 0;
    virtual int read(void*, int) = 0;
    virtual int skip(int);
    virtual hkBool markSupported() const = 0;
    virtual hkResult setMark(int) = 0;
    virtual hkResult rewindToMark() = 0;
    virtual hkBool seekTellSupported() const = 0;
    virtual hkResult seek(int offset, int whence) = 0;
    virtual int tell() const = 0;
};
