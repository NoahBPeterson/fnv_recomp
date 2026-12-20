#pragma once

class NiControllerManager;

// The tree inspector borrows the two most recently visited managers.
// Closing the tree clears both; the tree does not own either reference.
namespace NiBlendViewer
{
extern NiControllerManager* current;  // PC 0x011F36F4
extern NiControllerManager* previous; // PC 0x011F36F8

inline void Push(NiControllerManager* manager)
{
    previous = current;
    current = manager;
}

inline void Clear()
{
    previous = nullptr;
    current = nullptr;
}
}
