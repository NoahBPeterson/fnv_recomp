#pragma once

#include "NiObjectNET.h"

class NiUpdateData;
class NiTexture;
class NiColor;

// pdb: class NiProperty, size 0x18, bases: NiObjectNET, 0 members
class NiProperty : public NiObjectNET
{
  public:
    enum Type
    {
        ALPHA,
        CULLING,
        MATERIAL,
        SHADE,
        STENCIL,
        TEXTURING,
        WIREFRAME,
        COUNT, // Number of searchable slots, not the highest PC type code.
        DITHER = 8,
        SPECULAR = 9,
        VERTEX_COLOR = 10,
        ZBUFFER = 11,
        FOG = 13
    };

    NiProperty();
    virtual ~NiProperty();
    static const NiRTTI ms_RTTI;

    virtual const NiRTTI* GetRTTI() const;
    virtual void LoadBinary(NiStream& kStream);
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    // PC vtable 0x01016374, slot 35: pure virtual. The property list
    // checks COUNT independently of the IDs returned by concrete types.
    virtual Type GetType() const = 0;
    virtual void Update(NiUpdateData& data);

    int Type();
    void BSShaderNoLightingProperty_SetBaseMap(NiTexture* pTexture);
    void NiMaterialProperty_SetEmittance(const NiColor* color);
    void NiMaterialProperty_SetAlpha(float c);
    int FUN_00441110();
    void* DestroyAndFree(unsigned int flags);
};
