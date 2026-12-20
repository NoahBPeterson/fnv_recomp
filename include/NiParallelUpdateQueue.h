#pragma once

class NiTask;

// Only the PC adapter at 00A3A730 and its caller need to know about the
// priority queue. The manager is shared with the existing scene scheduler.
unsigned char* __cdecl NiParallelUpdateTaskManager_Get();
bool __cdecl NiParallelUpdateTaskManager_IsActive();
bool __fastcall NiParallelUpdateTaskManager_AddTask(unsigned char* manager, void*, NiTask* task, int priority);
