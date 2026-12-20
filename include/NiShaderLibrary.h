#pragma once

#include "NiRefObject.h"

class NiRenderer;
class NiShader;
class NiShaderLibraryDesc;

// Verified prefix of the library interface. E92A51 takes a reference,
// D47A30 reads the name at +08. E92142, E923AB, E922E9 and A8FC97
// dispatch through slots 2-5 respectively. Do not construct a library here.
class NiShaderLibrary : public NiRefObject
{
public:
    virtual NiShader* CreateShader(NiRenderer*, const char*, unsigned) = 0;
    virtual bool ReleaseShader(NiShader*) = 0;
    virtual bool ReleaseShaderByName(const char*, unsigned) = 0;
    virtual NiShaderLibraryDesc* GetLibraryDesc() = 0;

    const char* GetName();
    char* m_pcName;
};

class NiDX9Renderer;

// E91E88 dispatches through +1C on libraries registered with the DX9
// factory. Do not infer slot 6's signature from a newer SDK.
class NiD3DShaderLibrary : public NiShaderLibrary
{
    virtual void ReservedSlot6() = 0;
public:
    virtual void SetRenderer(NiDX9Renderer* renderer) = 0;
};
