#pragma once

class RecursiveSpinLock;
// PC 011f9ea0 and 011f9ec0 are independent, recursive queue locks.
extern RecursiveSpinLock g_shadowLightQueueLock;
extern RecursiveSpinLock g_shadowObjectQueueLock;

class ShadowSceneNode;

// PC 011f91c8: four scene slots set by BSShaderManager. Light tests use
// the lighting offset of slot zero, not the active accumulator's camera.
extern ShadowSceneNode* DAT_011f91c8[4];
