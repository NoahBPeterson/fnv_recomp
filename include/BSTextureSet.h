#pragma once

#include "NiObject.h"
#include "BSShaderProperty.h"

class NiTexture;
template <class T> class NiPointer;

// pdb: class BSTextureSet, size 0x8, bases: NiObject, 0 members
class BSTextureSet : public NiObject
{
  public:
    BSTextureSet();

    // PC slots 19/22 forward to NiObject; only the texture operations are pure.
    virtual void GetTexture(BSShaderProperty::TextureTypeEnum textureType, NiPointer<NiTexture>& texture) = 0;
    virtual const char* GetTexture(BSShaderProperty::TextureTypeEnum textureType) = 0;
    virtual void SetTexture(BSShaderProperty::TextureTypeEnum textureType, const char* textureName) = 0;
};
