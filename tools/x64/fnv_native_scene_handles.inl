// Shared scene handles. The PC name setter (0x00a5b950) retains an
// interned name, not the caller's temporary NiFixedString object.
#include "NiNode.h"

void NiObjectNET::SetName(const NiFixedString& name)
{
    auto incoming = name.m_kHandle;
    if (incoming == m_kName.m_kHandle)
        return;
    NiGlobalStringTable::IncRefCount(incoming);
    NiGlobalStringTable::DecRefCount(m_kName.m_kHandle);
    m_kName.m_kHandle = incoming;
}

void NiNode::SetName(const NiFixedString& name) { NiObjectNET::SetName(name); }
void NiAVObject::SetName(const NiFixedString& name) { NiObjectNET::SetName(name); }

void NiAVObject::IncRefCount() { NiRefObject::IncRefCount(); }
void NiAVObject::DecRefCount() { NiRefObject::DecRefCount(); }
void NiNode::IncRefCount() { NiRefObject::IncRefCount(); }
void NiNode::DecRefCount() { NiRefObject::DecRefCount(); }
void NiObjectNET::IncRefCount() { NiRefObject::IncRefCount(); }
void NiObjectNET::DecRefCount() { NiRefObject::DecRefCount(); }
