#pragma once

class NiCamera;

namespace BSShaderCamera
{
    // PC 011F917C. Borrowed for the active pass; neither the renderer's
    // owning camera nor the previous frame's saved transform.
    extern const NiCamera* current;
}
