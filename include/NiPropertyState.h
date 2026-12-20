#pragma once
#include <stddef.h>
#include "NiLayoutCheck.h"

class NiProperty;
class NiAVObject;
class RecursiveSpinLock;

// pdb: class NiPropertyState, size 0x1c, 1 members
class NiPropertyState
{
public:
    NiProperty* m_aspProps[7];
    static RecursiveSpinLock ms_kPropertyLock;

    NiPropertyState() throw();
    NiPropertyState(const NiPropertyState& other);
    ~NiPropertyState();
    NiPropertyState& operator=(const NiPropertyState& other);
    void Reset();
    static void* operator new(size_t amount);
    void SetSlot(NiProperty* property);
    void ApplyLocalProperties(const NiAVObject& object);
};

FNV_NI_LAYOUT_CHECK(NiPropertyState_size_check, sizeof(NiPropertyState), 0x1c, 0x38);
