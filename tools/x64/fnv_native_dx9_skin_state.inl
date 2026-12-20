#include "NiDX9Renderer.h"
#include "fnv_dx9_render_state.h"
#include <fnv_dx9_render_state_bridge.h>

NiDX9VertexBufferManager* NiDX9Renderer::GetVertexBufferManager() const { return m_vertexBuffers; }

namespace FnvStartup {
void SetNonUnitScale(DX9RenderState* state, bool scaled) noexcept
{
    if (state)
        state->SetNonUnitScale(scaled);
}
}
