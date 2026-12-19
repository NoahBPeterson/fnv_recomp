#pragma once

// PC 0x004dc1f0 and 0x004dc200. Use the renderer's signatures everywhere,
// including menu code reconstructed in translation-unit-local namespaces.
unsigned Renderer_GetScreenWidth();
int Renderer_GetScreenHeight();
