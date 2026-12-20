#include "NiGeometryStream.h"
#include "NiFixedString.h"
#include "fnv_native_nistream.h"
#include "fnv_native_stream_bytes.h"

// PC 00A80BF0, after the NiAVObject payload. LinkObject consumes these
// IDs later. The obsolete material fields are read but never retained.
void FnvGeometry::ReadGeometryPayload(NiStream& stream)
{
    using FnvStartup::ReadStreamValue;
    stream.ReadLinkID(); // model data
    stream.ReadLinkID(); // skin instance

    const unsigned version = stream.m_uiNifFileVersion;
    if (version >= 0x14020005)
    {
        unsigned count;
        ReadStreamValue(stream, count);
        const unsigned tail = 4 + (version >= 0x14020007 ? 1u : 0u);
        const unsigned available = FnvNif::RemainingBlockBytes(stream);
        if (available < tail || count > (available - tail) / 8)
            throw std::runtime_error("Geometry materials exceed the NIF block");
        for (unsigned i = 0; i < count; ++i)
        {
            NiFixedString name;
            stream.ReadStringTableEntry(name);
            unsigned extra;
            ReadStreamValue(stream, extra);
        }
        unsigned active;
        ReadStreamValue(stream, active);
        if (version >= 0x14020007)
        {
            unsigned char dirty;
            ReadStreamValue(stream, dirty);
        }
    }
    else if (version >= 0x05000015)
    {
        unsigned char hasShader;
        ReadStreamValue(stream, hasShader);
        if (hasShader)
        {
            NiFixedString name;
            if (version < 0x14010001)
                stream.ReadFixedString(name);
            else
                stream.ReadStringTableEntry(name);
            unsigned implementation;
            ReadStreamValue(stream, implementation);
        }
    }
}

// PC 00A80DB0 always emits the current format, even for a legacy input.
void FnvGeometry::WriteGeometryPayload(NiStream& stream, const NiObject* model, const NiObject* skin)
{
    stream.SaveLinkID(model);
    stream.SaveLinkID(skin);
    FnvStartup::WriteStreamValue(stream, 0u); // count
    FnvStartup::WriteStreamValue(stream, 0u); // active
    FnvStartup::WriteStreamValue(stream, static_cast<unsigned char>(0)); // dirty
}
