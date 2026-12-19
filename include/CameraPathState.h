#pragma once

class BGSCameraPath;

// VATS playback shares these non-owning paths with the script and reset code.
extern BGSCameraPath* g_forcedCameraPath;  // 0x011f21c0
extern BGSCameraPath* g_queuedCameraPath;  // 0x011f21c4
extern BGSCameraPath* g_currentCameraPath; // 0x011f21dc
