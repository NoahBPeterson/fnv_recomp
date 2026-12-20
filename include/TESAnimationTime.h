#pragma once

// 0x011C3C08 is the accumulated scene time shared by TES, controllers and
// save/load. It is not the current frame delta or the per-frame animation step.
extern float g_cellAnimationTime;
