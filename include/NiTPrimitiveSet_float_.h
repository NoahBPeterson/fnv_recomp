#pragma once

#include "NiTSet_float_NiTMallocInterface_float___.h"

class NiTPrimitiveSet_float_ : public NiTSet_float_NiTMallocInterface_float___
{
public:
    void Reallocate(unsigned int capacity);
    void PushBack(const float& value);
};
