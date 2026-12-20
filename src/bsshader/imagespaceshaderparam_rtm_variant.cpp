// src/bsshader/imagespaceshaderparam_rtm_variant.cpp - RTM variant unit created 2026-11-01 by rtm_route.py: community reworks of src/bsshader/imagespaceshaderparam.cpp that match byte for byte only
// with VC9 RTM (cl 15.00.21022.08, the compiler the game was built with). Declarations copied from that unit's skeleton.


// The legacy unit headers must use the shared NiRefObject base.
#define FNV_NIREFOBJECT_H
#include "../../include/NiFixedString.h"
#include "../../include/ImageSpaceBlur.h"
#include "../../include/NiObject.h"
#include "../../include/NiObjectNET.h"
#include "../../include/NiTexture.h"
#include "imagespaceshaderparam_decls.h"
#include "imagespaceshaderparam_types_NiD3DShaderConstantMap.h"
#include "imagespaceshaderparam_types_ImageSpaceShaderParam.h"
#include "../../include/ImageSpaceTexture.h"

#include "imagespaceeffectblur_decls.h"

extern float g_fBlurBase;
extern float g_afBlurWeights[8][15][4];

// @fnv 0x00ba4270
// src: COMMUNITY 0x00ba4270
// pdb: ImageSpaceEffectBlur::UpdateParams | ImageSpaceEffectBlur.obj | retail, upstream name already matches, high
// pdb params: pParam
// pdb locals: ioffset, pparam, iindex, interp, fwidth, iindex2, fheight, i
bool ImageSpaceEffectBlur::UpdateParams(ImageSpaceEffectParam*)
{
    float width = (float)static_cast<const ImageSpaceTexture*>(pTextures.m_pBase[2])->GetTexture()->GetWidth();
    float height = (float)static_cast<const ImageSpaceTexture*>(pTextures.m_pBase[1])->GetTexture()->GetHeight();
    int iLevel = radius;
    int iLo = iLevel - 1;
    int iHi = iLo + 1;
    if (iHi > 7)
        iHi = 7;
    if (iLo < 1)
        iLo = 1;
    const int iStart = 7 - iHi;
    float fT = 1.0f - ((float)iLevel - g_fBlurBase);
    if (fT == 0.0f)
        fT = 1.0f;
    for (int i = 0; i < 15; i++)
        g_imageSpaceBlurTable.kernel[i][2] =
            (g_afBlurWeights[iHi - 1][i][2] - g_afBlurWeights[iLo - 1][i][2]) * fT + g_afBlurWeights[iLo - 1][i][2];
    ImageSpaceShaderParam* pParam = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[0]);
    height = 1.0f / height;
    pParam->SetShaderConstantVector4(0, 0.0f, height, 0.0f, 0.0f);
    if (brightPass)
        pParam->SetShaderConstantVector4(17, ImageSpaceBlur::hdrScale, g_imageSpaceBlurTable.brightPassScale, 0.0f, 0.0f);
    pParam->CopyParamData(1, g_imageSpaceBlurTable.kernel[iStart], (iHi * 2 + 1) * 16);
    pParam = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[1]);
    width = 1.0f / width;
    pParam->SetShaderConstantVector4(0, width, 0.0f, 0.0f, 0.0f);
    pParam->CopyParamData(1, g_imageSpaceBlurTable.kernel[iStart], (iHi * 2 + 1) * 16);
    return false;
}
