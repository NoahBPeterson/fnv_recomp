
// src/bsshader/lighting30shader_od_variant_o2_nood_variant.cpp - flag-variant unit created 2026-10-27 by flag_proofs.py: contributor code for these functions matched byte for
// byte only under /MT /O2 /GS /EHsc /Gy (unit src/bsshader/lighting30shader_od_variant.cpp lists /MT /Od /Oy- /GS /EHsc /Gy). Declarations copied from that unit's skeleton; move the functions
// to their real unit once identified.

// src/bsshader/lighting30shader_od_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/bsshader/lighting30shader.cpp functions whose prologue its flags cannot
// produce (ebp frame in an /O2 unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.
#include "lighting30shader_lighting30_factory_types.h"
#include "lighting30shader_packet.h"
#include <string.h>

struct S00bbe6b0_Mat
{
    float _11, _12, _13, _14;
    float _21, _22, _23, _24;
    float _31, _32, _33, _34;
    float _41, _42, _43, _44;
};

struct __declspec(align(16)) S00bbe6b0_MatA16 : S00bbe6b0_Mat
{
};

__forceinline S00bbe6b0_Mat* S00bbe6b0_Identity(S00bbe6b0_Mat* m)
{
    m->_12 = m->_13 = m->_14 = m->_21 = m->_23 = m->_24 = m->_31 = m->_32 = m->_34 = m->_41 = m->_42 = m->_43 = 0.0f;
    m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
    return m;
}

static_assert(sizeof(S00bbe6b0_Mat) == 4 * sizeof(Lighting30Packet4), "Matrix occupies four registers");

struct S00bbe6b0_Node
{
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    S00bbe6b0_Mat world;
};

struct S00bbe6b0_NodeRef
{
    char* base;
};

struct S00bbe6b0_Pair
{
    S00bbe6b0_Node* first;
    S00bbe6b0_Node* second;
};

struct S00bbe6b0_Src
{
    int unk00;
    int unk04;
    unsigned char unk08;
    unsigned char count;
    unsigned char unk0a;
    unsigned char unk0b;
    S00bbe6b0_Pair* pair;
};

struct S00bbe6b0_Cam
{
    int unk00;
};

extern float DAT_011f474c;
extern float DAT_011f4750;
extern float DAT_011f4754;

void NiD3DUtility_GetD3DFromNi_(S00bbe6b0_Mat* m, void* out);
S00bbe6b0_Mat* __stdcall D3DXMatrixMultiply_00ee6de0(S00bbe6b0_Mat* out, const S00bbe6b0_Mat* a, const S00bbe6b0_Mat* b);
S00bbe6b0_Mat* __stdcall D3DXMatrixTranspose_00ee6dd4(S00bbe6b0_Mat* out, const S00bbe6b0_Mat* in);

struct S00bbe6b0_Renderer
{
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    char* m_18;
    void Lighting30Shader_SetupGeometryConstants_ObjToCubemap(S00bbe6b0_Src* apRenderPass, unsigned int auiCurrentPass, int apSkin, void* aWorldTransform);
};

// @fnv 0x00bbe6b0
// src: COMMUNITY 0x00bbe6b0
// pdb: Lighting30Shader::SetupGeometryConstants_ObjToCubemap | Lighting30Shader.obj | retail, upstream name already matches, high
// pdb params: apRenderPass, auiCurrentPass, apSkin, aWorldTransform
// pdb locals: kD3DMat, kobjtoworld, rposAdj, psslight, kobjtoshadow
void S00bbe6b0_Renderer::Lighting30Shader_SetupGeometryConstants_ObjToCubemap(S00bbe6b0_Src* apRenderPass, unsigned int auiCurrentPass, int apSkin, void* aWorldTransform)
{
    __declspec(align(16)) S00bbe6b0_Mat mat;
    __declspec(align(16)) S00bbe6b0_Mat world;
    __declspec(align(16)) S00bbe6b0_Mat res;

    if (Lighting30::Enabled(Lighting30::vertexEntries[6].m_pObject))
    {
        S00bbe6b0_Pair* pair = apRenderPass->pair;
        if (!pair || (apRenderPass->count > 0 && *((unsigned char*)pair->first + 0xed)) || (auiCurrentPass >= 0x1bd && auiCurrentPass <= 0x1c3) ||
            (auiCurrentPass >= 0x2d8 && auiCurrentPass <= 0x2ef))
        {
            mat = *(S00bbe6b0_Mat*)(m_18 + 0x940);
            D3DXMatrixTranspose_00ee6dd4(&mat, &mat);
            memcpy(&Lighting30::vertexData[8], &mat, sizeof(mat));
        }
        else
        {
            if (apRenderPass->count > 0)
            {
                S00bbe6b0_Identity(&world);
                S00bbe6b0_Identity(&mat);
                if (!apSkin)
                    NiD3DUtility_GetD3DFromNi_(&world, aWorldTransform);
                world._41 += DAT_011f474c;
                world._42 += DAT_011f4750;
                world._43 += DAT_011f4754;
                D3DXMatrixMultiply_00ee6de0(&res, &world, &(auiCurrentPass - 0x1c4 <= 3 ? pair->first : pair->second)->world);
                mat = res;
                D3DXMatrixTranspose_00ee6dd4(&mat, &mat);
                memcpy(&Lighting30::vertexData[8], &mat, sizeof(mat));
            }
        }
    }
    if (Lighting30::Enabled(Lighting30::vertexEntries[14].m_pObject) && apSkin)
    {
        S00bbe6b0_Identity(&mat);
        memcpy(&Lighting30::vertexData[28], &mat, sizeof(mat));
    }
}
