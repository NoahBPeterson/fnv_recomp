#include "../../../../include/NiMultiTargetTransformController.h"
#include <cstring>

void* _NiMalloc_00aa1070(unsigned bytes);

// @fnv 0x00a2feb0
void NiMultiTargetTransformController::AllocateStorage(unsigned short usCount)
{
    m_usNumInterps = usCount;
    if (!usCount)
        return;

    m_pkBlendInterpolators = new NiBlendTransformInterpolator[usCount];
    for (unsigned short i = 0; i < usCount; ++i)
        m_pkBlendInterpolators[i].IncRefCount();

    const unsigned bytes = usCount * sizeof(*m_ppTargetObjects);
    m_ppTargetObjects = static_cast<NiAVObject**>(_NiMalloc_00aa1070(bytes));
    std::memset(m_ppTargetObjects, 0, bytes);
}

// @fnv 0x00a30160
void NiMultiTargetTransformController::ClearInterpolators()
{
    if (!m_usNumInterps || !m_pkBlendInterpolators)
        return;

    // The targets are borrowed. Reset their slots without replacing the table.
    delete[] m_pkBlendInterpolators;
    m_pkBlendInterpolators = new NiBlendTransformInterpolator[m_usNumInterps];
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
        m_pkBlendInterpolators[i].IncRefCount();

    std::memset(m_ppTargetObjects, 0, m_usNumInterps * sizeof(*m_ppTargetObjects));
}
