#pragma once

class NiPoint2;
class NiPoint3;

// A non-owning view of one attribute of a locked NiGeometryData. Streams may
// be interleaved; an attribute address need not have float alignment.
struct NiGeometryIterator
{
    const unsigned char* data = nullptr;
    unsigned int stride = 0;
    bool compressed = false;

    void Get(unsigned int index, NiPoint3& value) const;
    void Get(unsigned int index, NiPoint2& value) const;
    void Get(unsigned int index, float (&rgba)[4]) const;
};
