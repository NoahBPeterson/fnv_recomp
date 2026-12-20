#pragma once

#include "NiFixedString.h"
#include "NiRefObject.h"

// One ref-counted value in NiShaderFactory::m_kGlobalConstantMap.
class NiGlobalConstantEntry : public NiRefObject
{
public:
    NiGlobalConstantEntry(const char* key, unsigned type, unsigned size, const void* data);
    ~NiGlobalConstantEntry() override;
    void ResizeAndCopy(unsigned size, const void* data);

    NiFixedString m_kKey;
    unsigned m_eType;
    unsigned m_uiDataSize; // allocation capacity, not the most recent write size
    void* m_pvDataSource;
};
