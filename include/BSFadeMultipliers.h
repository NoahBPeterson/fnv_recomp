#pragma once

struct _LODMultType
{
    enum Type
    {
        NONE = 0,
        OBJECTS = 1,
        ITEMS = 2,
        ACTORS = 3,
        TREES = 4,
        LANDSCAPE = 5,
        DISTANT_LOD = 6,
        ACTOR_BODY_PART = 7,
        RENDERED_MENU = 8,
        INVISIBLE = 9,
        IMPOSTER = 10,
        COUNT = 11
    };
};
typedef _LODMultType::Type LOD_MULT_TYPE;

// The menu edits the same renderer settings that TES reads on world setup.
class Setting;
extern Setting g_011c3d0c; // fLODFadeOutMultItems:LOD
extern Setting g_011c3d78; // fLODFadeOutMultObjects:LOD
extern Setting g_011c3ec0; // fLODFadeOutMultActors:LOD

// Shared by the TES startup setters, the main loop and the renderer.
extern unsigned char DAT_011ad7b4; // fade enabled
// PC 0x011ad7b8 is inline storage. The next setting starts at 0x011ad7e4.
extern float DAT_011ad7b8[_LODMultType::COUNT];
extern float DAT_011ad7e4, DAT_011ad7e8; // fade in/out times
extern float DAT_011ad7ec, DAT_011ad7f0; // fade in/out thresholds
extern float DAT_011ad7f4, DAT_011ad7f8; // distance multiplier, maximum step
extern float DAT_011ad7fc, DAT_011ad800, DAT_011ad804; // actor, item, object LOD

void SetFloatAt(int index, float value);             // 0x004504f0
float BSFadeNode_GetFadeOutMultiplier(int index);   // 0x007d1d00
unsigned char BSFadeNode_GetFadeEnabled();
void BSFadeNode_SetFadeEnabled(unsigned char);
void BSFadeNode_SetFadeInTime(float);
void BSFadeNode_SetFadeOutTime(float);
void BSFadeNode_SetFadeInThreshold(float);
void BSFadeNode_SetFadeOutThreshold(float);
void BSFadeNode_SetDistanceMultiplier(float);
void BSFadeNode_SetLODFadeOutObjectMult(float);
void BSFadeNode_SetLODFadeOutItemMult(float);
void BSFadeNode_SetLODFadeOutActorMult(float);
