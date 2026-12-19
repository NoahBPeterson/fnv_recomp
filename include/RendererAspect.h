#pragma once

// PC 011c70eb: set on device creation and reset. This flag means
// "not exactly 4:3", including narrower modes.
extern bool DAT_011c70eb;
bool __cdecl Renderer_GetWidescreen();

// PC 004de080 checks both display flags. 004de0e0 reads the active
// per-display width, not a hard-coded 1280 when Eyefinity is in use.
extern bool DAT_011c70ed;
extern bool DAT_011c70ee;
extern "C" float DAT_01189494;
bool __cdecl IsEyefinity();
float __cdecl Get_1280_();

// Set by renderer initialization at 004da670; consumers check the byte
// before using the alternate dimensions instead of the device size.
extern unsigned char DAT_011f9426;
extern int DAT_011f9430;
extern int DAT_011f9434;
