#pragma once

// The engine alternates slots, each with a single pending command.
extern int DAT_011dd36c;
namespace FnvMedia {
int NextTrack();
void Signal(int track, int channel);
}
void __cdecl FalloutAudioMedia_Startup();
void __cdecl FalloutAudioMedia_Shutdown();
int __cdecl FalloutAudioMedia_ThreadProc(int* command);
