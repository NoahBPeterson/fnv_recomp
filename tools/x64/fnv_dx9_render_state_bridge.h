#pragma once

// Kept free of SDK headers for the matching units that declare local D3D types.
namespace FnvStartup {
class DX9RenderState;
void SetRenderState(DX9RenderState*, unsigned id, unsigned value, bool save = false, bool lock = false) noexcept;
void SetBlend(DX9RenderState*, unsigned source, unsigned destination) noexcept;
void RestoreRenderState(DX9RenderState*, unsigned id) noexcept;
void SetCullMode(DX9RenderState*, unsigned mode) noexcept;
void SetNonUnitScale(DX9RenderState*, bool scaled) noexcept;
}
