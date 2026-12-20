#pragma once

struct NiStream;
class NiObject;

namespace FnvGeometry
{
    void ReadGeometryPayload(NiStream& stream);
    void WriteGeometryPayload(NiStream& stream, const NiObject* model, const NiObject* skin);
}
