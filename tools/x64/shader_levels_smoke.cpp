// Run the production selector and distant-LOD loader against a recording compiler.
#include "BSShaderLevels.inl"
#include "BSShaderManager.h"
#include "NiD3DGPUProgramCache.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static unsigned char DAT_011f941e, DAT_011f94a4, DAT_011f94a6, DAT_011ad80e;
static unsigned char DAT_011f94d8, DAT_011f94e4, DAT_011f91a4;
static int DAT_011ad870, DAT_011f94b8, DAT_011f91d8;
static float DAT_01200458;

static bool same(const char* a, const char* b)
{
    return a == b || (a && b && !std::strcmp(a, b));
}

struct DistantLODShader
{
    unsigned m_vertex[4] = {}, m_pixel[2] = {};
    unsigned count = 0;
    void LoadShaders();
    static void GetShaderPath(const char* path, char* out) { strcpy_s(out, 260, path); }
    unsigned CompileVertexShader(const char* path, const _D3DXMACRO* m, const char* target, const char* name);
    unsigned CompilePixelShader(const char* path, const _D3DXMACRO* m, const char* target, const char* name);
};

#include "shader_level_bodies.inl"

static const char* const pixelProfiles[] = {
    nullptr, "ps_1_3", "ps_2_0", "ps_2_a", "ps_2_b", "ps_2_a", "ps_2_b", "ps_3_0", nullptr
};

unsigned DistantLODShader::CompileVertexShader(const char* path, const _D3DXMACRO* m,
                                               const char* target, const char* name)
{
    assert(same(path, "tallgrass\\1x\\v\\DistantLOD.v.hlsl"));
    const bool low = BSShaderLevels::renderer == 1;
    assert(count < 2 && same(target, low ? "vs_1_1" : "vs_2_0"));
    const unsigned slot = (low ? 0 : 2) + count++;
    const char* const names[] = {"DISTLOD1000.vso", "DISTLOD1001.vso", "DISTLOD2002.vso", "DISTLOD2003.vso"};
    assert(same(name, names[slot]));
    if (!low) { assert(same(m->Name, "VS_2_0") && !m->Definition); ++m; }
    if (slot & 1) { assert(same(m->Name, "BILLBOARD") && !m->Definition); ++m; }
    assert(!m->Name && !m->Definition);
    return 1 + slot;
}

unsigned DistantLODShader::CompilePixelShader(const char* path, const _D3DXMACRO* m,
                                              const char* target, const char* name)
{
    assert(count == 2);
    ++count;
    assert(same(path, "tallgrass\\1x\\p\\highDetail.p.hlsl"));
    const bool low = BSShaderLevels::renderer == 1;
    assert(same(target, pixelProfiles[BSShaderLevels::pixel]));
    assert(same(name, low ? "DISTLOD1000.pso" : "DISTLOD2001.pso"));
    if (!low) { assert(same(m->Name, "PS_2_0") && !m->Definition); ++m; }
    assert(!m->Name && !m->Definition);
    return low ? 1 : 2;
}

static void Profiles()
{
    const char* const vertex[] = {nullptr, "vs_1_1", "vs_2_0", "vs_2_0", "vs_2_0",
                                  "vs_2_0", "vs_2_0", "vs_3_0", nullptr};
    const char* const labels[] = {"BSSM_SV_NONE", "BSSM_SV_1_X", "BSSM_SV_2_0", "BSSM_SV_2_A96",
                                  "BSSM_SV_2_B96", "BSSM_SV_2_A", "BSSM_SV_2_B", "BSSM_SV_3_0", "???"};
    for (int level = 0; level <= 8; ++level)
    {
        for (unsigned int high = 0; high <= 8; ++high)
        {
            BSShaderLevels::renderer = level;
            BSShaderLevels::pixel = high;
            assert(BSShaderManager::GetSupportedShaderLevel(false) == level);
            assert(BSShaderManager::GetSupportedShaderLevel(true) == high);
            assert(same(BSShaderManager::GetRenderModeName(), labels[level]));
            assert(same(NiD3DGPUProgramCache::GetVertexShaderProfile(), vertex[level]));
            assert(same(NiD3DGPUProgramCache::GetPixelShaderProfile(false), pixelProfiles[level]));
            assert(same(NiD3DGPUProgramCache::GetPixelShaderProfile(true), pixelProfiles[high]));
            DistantLODShader lod;
            lod.LoadShaders();
            assert(lod.count == 3);
            for (unsigned i = 0; i < 4; ++i)
                assert(lod.m_vertex[i] == (((i < 2) == (level == 1)) ? i + 1 : 0));
            assert(lod.m_pixel[0] == (level == 1 ? 1 : 0));
            assert(lod.m_pixel[1] == (level == 1 ? 0 : 2));
        }
    }
}

static void Adapter()
{
    // PC branches at 96/97 and 255/256. The high profile survives Force1X.
    struct Case { const char* driver; int vendor, limited, high; };
    const Case adapters[] = {{"AtiTest", 2, 4, 6}, {"NV.dll", 1, 3, 5}, {"igTest", 3, 3, 5},
                             {"other", 0, 2, 2}};
    const int slots[] = {96, 97, 255, 256};
    for (auto gpu : adapters)
        for (int n : slots)
            for (int force = 0; force <= 1; ++force)
            {
                DAT_011f94a6 = DAT_011f94a4 = 0;
                DAT_011f94b8 = DAT_011ad870 = 0;
                DAT_011ad80e = DAT_011f94d8 = 1;
                DAT_011f94e4 = 7;
                DAT_01200458 = 0;
                DetectGpuVendor(0x0300, 0x0300, force != 0, "display", gpu.driver, n);
                assert(BSShaderLevels::pixel == gpu.high);
                assert(BSShaderLevels::renderer == (force ? 1 : (n <= 96 ? gpu.limited : gpu.high)));
                assert(DAT_011f94b8 == gpu.vendor && DAT_011f91d8 == 0x2f);
                assert(DAT_011ad870 == (gpu.vendor == 2 ? 0x15 : 0));
                assert(DAT_011f94a6 == (gpu.vendor && n > 255));
                assert(DAT_011ad80e == 1 && DAT_011f94a4 == 1 && DAT_011f91a4 == 7);
                assert(DAT_01200458 == -2e-5f);
            }
    BSShaderLevels::pixel = 6;
    DAT_011f94a4 = 0;
    DetectGpuVendor(0x0200, 0x0300, false, nullptr, "nv", 256);
    assert(BSShaderLevels::renderer == 2 && BSShaderLevels::pixel == 6 && !DAT_011ad80e);
    DetectGpuVendor(0x0300, 0x0200, false, "display", nullptr, 256);
    assert(BSShaderLevels::renderer == 2 && BSShaderLevels::pixel == 6);
    DetectGpuVendor(0x0103, 0x0200, false, "display", "nv", 97);
    assert(BSShaderLevels::renderer == 1 && BSShaderLevels::pixel == 6 && DAT_011f91d8 == 15);
    DAT_011f91d8 = 0x3f;
    DetectGpuVendor(0, 0, true, nullptr, nullptr, 0);
    assert(!BSShaderLevels::renderer && BSShaderLevels::pixel == 6 && DAT_011f91d8 == 0x2f);
}

int main()
{
    using namespace BSShaderLevels;
    assert(!renderer && !pixel && !shadowMode && !shadowFilter && useNoiseMap == 1);
    Profiles();
    Adapter();
    shadowMode = 3;
    const unsigned input[] = {0, 1, 2, 3, ~0u};
    for (renderer = 0; renderer < 8; ++renderer)
        for (unsigned value : input)
        {
            BSShaderManager_SetShadowFilter(value);
            assert(shadowFilter == (renderer < 5 ? 0 : value > 2 ? 2 : value));
            assert(shadowMode == 3);
        }
    for (int i = 0; i < 256; ++i)
    {
        BSShaderManager_SetUseNoiseMap(static_cast<unsigned char>(i));
        assert(useNoiseMap == i);
    }
    puts("Win32 shader levels: 81 profile and LOD request pairs, adapter branches, 40 filters and 256 noise bytes passed.");
}
