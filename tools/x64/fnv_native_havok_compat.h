#pragma once

#include "hkReferencedObject.h"
#include "hkResult.h"
#include "hkSingleton.h"
#include "hkStringPtr.h"

class hkClass;
class hkStreamReader;
class hkStreamWriter;

namespace FnvHavok {
// Native layout of the status + hkStringPtr returned by retail old-packfile
// load operations. The string has the same ownership as normal hkStringPtr.
struct PackfileLoadError {
    int status = 0;
    hkStringPtr message;
};
}

class hkSerializeDeprecated : public hkReferencedObject, public hkSingleton<hkSerializeDeprecated> {
public:
    hkSerializeDeprecated();
    virtual hkResult SaveOldPackfile(const void*, const hkClass*, hkStreamWriter*, const void*, void*) const;
    virtual bool IsOldPackfileSupported(const char*) const;
    virtual void* LoadOldPackfile(hkStreamReader*, const void*, FnvHavok::PackfileLoadError*) const;
    virtual void* LoadOldPackfileOnHeap(hkStreamReader*, const void*, FnvHavok::PackfileLoadError*) const;
};

namespace FnvHavok {
hkReferencedObject* CreateSerializeDeprecated();
void PublishSerializeDeprecated(hkReferencedObject*) noexcept;
hkSerializeDeprecated& DeprecatedSerialization();
}
