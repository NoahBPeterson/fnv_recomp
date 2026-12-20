#pragma once

#include "NiFixedString.h"
#include "NiLayoutCheck.h"

struct NiStream;

// The key array is allocated with ordinary game new[] (including its count
// cookie), not the NiMemObject object allocator.
class TimedTextEntry
{
public:
    TimedTextEntry();
    void LoadBinary(NiStream&);
    void SaveBinary(NiStream&);

    float m_fTime;
    NiFixedString m_kText;
};

FNV_NI_LAYOUT_CHECK(TextKeySize, sizeof(TimedTextEntry), 8, 16);
FNV_NI_LAYOUT_CHECK(TextKeyHandle, offsetof(TimedTextEntry, m_kText), 4, 8);
