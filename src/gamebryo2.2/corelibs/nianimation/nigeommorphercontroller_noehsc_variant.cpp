// PC 00A3B150: pre-20.1.0.3 interpolators are resolved in LinkObject.
#include "NiRefObject_inline.h"
#include "nigeommorphercontroller.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiStream.h"

// @fnv 0x00a3b150
void NiGeomMorpherController::LoadBinary(NiStream& stream)
{
    NiInterpController::LoadBinary(stream);
    const unsigned int version = stream.m_uiNifFileVersion;
    if (version < 0x0a000102)
        m_uFlags = (stream.m_usNiTimeControllerFlags >> 5) & 0x3f;
    else
        NiTrackStream::Read(stream, m_uFlags);

    stream.ReadLinkID();
    if (version >= 0x04000002)
    {
        unsigned char value;
        NiTrackStream::Read(stream, value);
        m_bAlwaysUpdate = value != 0;
    }

    if (version < 0x0a010068)
        return;
    if (version < 0x14010003)
    {
        stream.ReadMultipleLinkIDs();
        return;
    }

    unsigned int count;
    NiTrackStream::Read(stream, count);
    m_pkInterpItems = new InterpItem[count];
    for (unsigned short i = 0; i < count; ++i)
    {
        m_pkInterpItems[i].m_spInterpolator = static_cast<NiInterpolator*>(stream.DeserializeObject());
        NiTrackStream::Read(stream, m_pkInterpItems[i].m_fWeight);
    }
}
