#pragma once

#include "NiPointer.h"

class NiCamera;
class NiNode;
class NiTexture;

// 011c7804 is a three-element NiPointer array (F416C0), followed by the
// root at 011c7810 and a separate camera at 011c781c.
class ScreenCustomSplatter
{
public:
    static void Init();
    static void Clear();
    static void Shutdown();
    static void Update();
    static bool SetFade(float start, bool byTime);
    static bool SetCustomSplatterTexture(const char* name, unsigned char slot);
    static NiCamera* GetCamera();
    static NiNode* GetCurrentRoot();
    static bool IsActiveSplatter();
    static NiNode* CreateDebrisNode(unsigned int count, float widthScale, float heightScale);

    static NiPointer<NiTexture> textures[3];
    static NiPointer<NiNode> root;
    static NiPointer<NiCamera> camera;
    static unsigned char enabled;
    static unsigned char useFadeTime;
    static float fadeStart;
    static unsigned int pieceCount;
};
