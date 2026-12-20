// bsshader/imagespaceeffectblur_decls.h: local image-space effect declarations
#ifndef IMAGESPACEEFFECTBLUR_DECLS_H
#define IMAGESPACEEFFECTBLUR_DECLS_H

#include "imagespaceeffect_setup.h"
#include "../../include/ImageSpaceBlurTable.h"
extern float DAT_011ae6c8, DAT_011ae6cc;
// SetAt changes array storage without retaining the argument reference.
template <>
__declspec(noalias) void NiTArray<ImageSpaceEffectParam*, NiTMallocInterface<ImageSpaceEffectParam*> >::SetAt(unsigned int, ImageSpaceEffectParam* const&);

class ImageSpaceEffectFourTexturePass : public ImageSpaceEffect
{
  public:
    void Setup(ImageSpaceManager*, ImageSpaceEffectParam*) override;
};

class ImageSpaceEffectBlur : public ImageSpaceEffect
{
  public:
    int radius;
    bool brightPass;
    void Setup(ImageSpaceManager*, ImageSpaceEffectParam*) override;
    bool UpdateParams(ImageSpaceEffectParam*) override;
};
#ifndef _WIN64
static_assert(offsetof(ImageSpaceEffectBlur, radius) == 0x58, "PC blur radius");
static_assert(offsetof(ImageSpaceEffectBlur, brightPass) == 0x5C, "PC bright pass selection");
#endif
#endif
