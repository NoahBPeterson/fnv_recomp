#pragma once

#include "hkReferencedObject.h"
#include "hkSingleton.h"

class hkStreamReader;
class hkStreamWriter;

// Native vtable for the retail base-service path at PC 0x010C8EB8.
class hkFileSystem : public hkReferencedObject, public hkSingleton<hkFileSystem> {
public:
    virtual ~hkFileSystem();
    virtual hkStreamReader* OpenReader(const char*) = 0;
    virtual hkStreamWriter* OpenWriter(const char*) throw() = 0;
    virtual int return_1_0(const char*, void*);
};
