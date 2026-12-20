#pragma once

#include "NiProperty.h"
#include <stddef.h>

template<class T> class NiPointer;

// pdb: class NiAlphaProperty, size 0x1c, bases: NiProperty, 2 members
class NiAlphaProperty : public NiProperty
{
  public:
    enum NiProperty::Type GetType() const override { return ALPHA; }

    enum AlphaFunction  // values: Xbox PDB NiAlphaProperty::AlphaFunction
    {
        ALPHA_ONE = 0,
        ALPHA_ZERO = 1,
        ALPHA_SRCCOLOR = 2,
        ALPHA_INVSRCCOLOR = 3,
        ALPHA_DESTCOLOR = 4,
        ALPHA_INVDESTCOLOR = 5,
        ALPHA_SRCALPHA = 6,
        ALPHA_INVSRCALPHA = 7,
        ALPHA_DESTALPHA = 8,
        ALPHA_INVDESTALPHA = 9,
        ALPHA_SRCALPHASAT = 10,
        ALPHA_MAX_MODES = 11
    };

    NiAlphaProperty();
    ~NiAlphaProperty() override;
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& kStream) override;
    void SaveBinary(NiStream& kStream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    static NiObject* CreateObject();
    static NiPointer<NiAlphaProperty> ms_pDefaultProperty;
    static NiAlphaProperty* GetDefault();
    static unsigned char ms_bForceClone;

    void SetFlag512(bool bAlpha);
    void SetTestMode(unsigned short eTestFunc);

    void NiAlphaProperty_SetAlphaBlending(bool enable);
    void NiAlphaProperty_SetTestRef(unsigned char value);
    void NiAlphaProperty_SetSrcBlendMode(int eSrcBlend);
    void NiAlphaProperty_SetDestBlendMode(int eDestBlend);
    void NiAlphaProperty_SetNoSorter(bool bNoSort);
    void NiAlphaProperty_SetBit(bool enable, unsigned short flags);
    void* FUN_004392f0(unsigned int flags);


    unsigned short m_uFlags; // src: XBOX_RETAIL_PDB +0x18 (old: m_usAlphaArg)
    unsigned char m_ucAlphaTestRef; // src: XBOX_RETAIL_PDB +0x1a (old: m_ucAlphaArg2)
    unsigned char m_ucPad1b;
};

void NiAlphaProperty__SDMInit();
void NiAlphaProperty__SDMShutdown();
