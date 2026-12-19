#pragma once
#include "NiExtraData.h"

// Shader-constant binding cache (00ee8910). Keys remain 32-bit. The
// vertex and pixel lanes are 0 and 2; the middle lane is unused here.
class NiSCMExtraData : public NiExtraData {
public:
    struct Entry { unsigned key; NiExtraData* data; };
    NiSCMExtraData(unsigned vertices, unsigned pixels);
    ~NiSCMExtraData() override;
    const NiRTTI* GetRTTI() const override;
    bool IsGeometryController() override { return false; }
    void Reset();
    void Add(unsigned reg, unsigned pass, unsigned lane, NiExtraData* value, bool global);
    NiExtraData* Find(unsigned reg, unsigned pass, unsigned lane, bool global);

private:
    unsigned capacity[3]{};
    unsigned cursor[3]{};
    Entry* entries[3]{};
    NiSCMExtraData(const NiSCMExtraData&) = delete;
    NiSCMExtraData& operator=(const NiSCMExtraData&) = delete;
};

namespace FnvShader {
const void* AttributeValue(unsigned flags, NiExtraData* extra);
}
