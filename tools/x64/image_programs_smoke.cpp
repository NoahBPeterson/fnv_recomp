// Isolate the PC descriptor and program lifecycle from the device and disk cache.
// Reload bodies, loader, NiPointer assignment and profile selector come from the port.
#include <intrin.h>
#include "BSShaderLevels.inl"
#include "BSShaderManager.h"
#include "NiD3DGPUProgramCache.h"
#include "NiPointer.h"
#include "BSShaderStage.h"
#include "ImageSpacePassState.h"
#include "WaterPassState.h"
#include "MEM_CONTEXT.h"
#include "AutoMemContext.h"
#include "fnv_native_allocator.h"
#include <initializer_list>
#include <cassert>
#include <cstdio>
#include <cstring>

struct Program
{
    int refs = 0, retains = 0, releases = 0;
    void IncRefCount() { ++retains; ++refs; }
    void DecRefCount() { assert(refs == 1); ++releases; --refs; }
};
static Program vertexProgram[2], pixelProgram[2];
static int active;
static int phase;
static const char* expectedName;
static const char* expectedVertex;
static const char* expectedPixel;
static const char* vertexDefine;
static const char* pixelDefine;
static const char* expectedTarget;
static bool cinematic;
static bool emptyDefinition;
static bool compileFailure;

static bool eq(const char* a, const char* b)
{
    return a == b || (a && b && !std::strcmp(a, b));
}

static void CheckMacros(const _D3DXMACRO* macros, const char* first, bool isPixel)
{
    int i = 0;
    if (cinematic && isPixel)
    {
        for (const char* key : {"TINT", "SATURATION", "BRIGHT", "CONTRAST"})
        {
            assert(eq(macros[i].Name, key) && eq(macros[i].Definition, ""));
            ++i;
        }
    }
    else if (first)
    {
        assert(eq(macros[0].Name, first));
        assert(eq(macros[0].Definition, emptyDefinition ? "" : nullptr));
        ++i;
    }
    for (; i < 9; ++i)
        assert(!macros[i].Name && !macros[i].Definition);
}

// Record only the boundaries to the device and pool. Production SetupPasses,
// the four state hooks and both current-pass selectors are compiled below.
BeamStage::~BeamStage() = default;
StageReturn::StageReturn() : BeamStage{} {}
static StageReturn pool[3];
static unsigned acquired, returned, capacity;
static bool noise, fftAll, fftLast;
void StageReturn::ReturnToPool() { ++returned; }

void AssignStageFromPool(StageReturn*& output)
{
    assert(acquired < capacity);
    if (output)
        output->DecRefCount();
    output = &pool[acquired++];
    assert(!output->m_uiRefCount);
    output->IncRefCount();
}

void ConfigureBeamStage(BeamStage* stage, unsigned index, unsigned address, unsigned mip, bool aniso)
{
    assert(index + 1 == acquired && stage == &pool[index]);
    const bool wrap = noise || fftAll || (fftLast && index + 1 == capacity);
    assert(address == (wrap ? 1u : 3u) && mip == 2 && aniso);
    stage->m_uiStage = index;
}

struct NiD3DPass
{
    int refs = 0, releases = 0;
    unsigned m_uiCurrentStage = 0;
    unsigned keys[8], values[8], count = 0;
    void IncRefCount() { assert(!refs); ++refs; }
    void DecRefCount() { assert(refs == 1); ++releases; --refs; }
    static void CreateD3DPass(NiPointer<NiD3DPass>& pass);
    void NiD3DPass_SetStage(unsigned slot, BeamStage* stage)
    {
        assert(slot == m_uiCurrentStage && slot == stage->m_uiStage);
        assert(stage->m_uiRefCount == 1 && stage == &pool[slot]);
        stage->IncRefCount();
        ++m_uiCurrentStage;
    }
    NiD3DPass* GetRenderStateGroup() { return this; }
    void SetRenderState(unsigned state, unsigned value, bool save)
    {
        assert(m_uiCurrentStage == capacity && phase == 5 && save && count < 8);
        keys[count] = state;
        values[count++] = value;
    }
    void SetVertexShader(Program* shader);
    void SetPixelShader(Program* shader);
};
static NiD3DPass previous, recording;
static NiD3DPass* DAT_0126f74c;
void NiD3DPass::CreateD3DPass(NiPointer<NiD3DPass>& pass)
{
    assert(phase == (expectedTarget ? 4 : 2));
    assert(DAT_0126f74c == &previous);
    phase = 5;
    pass = &recording;
    recording.m_uiCurrentStage = recording.count = 0;
}
void NiD3DPass::SetVertexShader(Program* shader)
{
    assert(phase == 5 && count >= 5 && DAT_0126f74c == &previous);
    assert(shader == (compileFailure ? nullptr : &vertexProgram[active]));
    ++phase;
}
void NiD3DPass::SetPixelShader(Program* shader)
{
    assert(phase == 6 && DAT_0126f74c == &previous);
    assert(shader == (compileFailure || !expectedTarget ? nullptr : &pixelProgram[active]));
    ++phase;
}

// Expected order from the PC program table. The duplicate DEPTH variants
// at pixel indices 14 and 23 are intentional; do not normalize the table.
static void CheckWaterMacros(const _D3DXMACRO* macros, unsigned slot)
{
    const char* keys[8];
    unsigned n = 0;
    if (slot < 3)
    {
        if (slot)
            keys[n++] = slot == 1 ? "VERTEX_COLORS" : "LIGHTING";
    }
    else
    {
        const unsigned ps = slot - 3;
        if (ps == 16)
        {
            keys[n++] = "UNDERWATER";
            keys[n++] = "REFRACTIONS";
            keys[n++] = "FOG";
        }
        else if (ps < 33)
        {
            const unsigned variant = ps >= 17 ? ps - 17 : ps;
            keys[n++] = "WATER";
            if (variant & 8) keys[n++] = "INTERIORWATER";
            if (!(variant & 1)) keys[n++] = "REFLECTIONS";
            if (!(variant & 2)) keys[n++] = "REFRACTIONS";
            if (ps >= 17) keys[n++] = "WADING";
            if (!(variant & 4) || ps == 14 || ps == 23) keys[n++] = "DEPTH";
            keys[n++] = "FOG";
        }
        else if (ps < 35)
        {
            keys[n++] = "WATER";
            if (ps == 33) keys[n++] = "REFLECTIONS";
            keys[n++] = "LOD";
            keys[n++] = "FOG";
        }
        else if (ps == 35)
            keys[n++] = "STENCIL";
        else if (ps == 37)
            keys[n++] = "WADING";
    }
    for (unsigned i = 0; i < n; ++i)
        assert(eq(macros[i].Name, keys[i]) && eq(macros[i].Definition, ""));
    for (unsigned i = n; i < 9; ++i)
        assert(!macros[i].Name && !macros[i].Definition);
}

static Program waterPrograms[41];
static unsigned waterSlot;
static const char* waterTarget;
static bool failWater;
static int outerContext;

struct NiShaderConstantMapEntry : Program
{
    unsigned m_bEnabled = 0xaabbccdd;
};
struct BSShader
{
    bool initResult = false;
    bool Initialize() { return initResult; }
};
struct WaterShader : BSShader
{
    NiPointer<NiD3DPass> spRenderPass[74];
    NiPointer<Program> m_spVertexShader1, m_spVertexShader2, m_spVertexShader3;
    NiPointer<Program> m_aspPixelShaders[38];
    unsigned clears = 0;
    void SetRenderPass(unsigned int);
    void Func_63(unsigned);
    void ClearAllTextureStages();
    void ClearTextureStages(NiD3DPass* pass)
    {
        assert(clears < 74 && pass == spRenderPass[clears].m_pObject);
        ++clears;
    }
    void LoadShaders();
    void Reinitialize();
    static void GetShaderPath(const char* path, char* out)
    {
        assert(waterSlot < 41 && FnvMemory::Context() == 29);
        assert(eq(path, waterSlot < 3 ? "water\\2_ab\\v\\water.v.hlsl" :
                   waterSlot >= 39 ? "water\\2_ab\\p\\waterlighting.p.hlsl" :
                   BSShaderLevels::renderer > 4 ? "water\\2_ab\\p\\water.p.hlsl" : "water\\2_0\\p\\water.p.hlsl"));
        sprintf_s(out, 260, "root\\%s", path);
    }
    Program* Record(const char* path, const _D3DXMACRO* macros, const char* file)
    {
        assert(waterSlot < 41 && FnvMemory::Context() == 29);
        assert(!std::strncmp(path, "root\\water\\", 11));
        char name[32];
        if (waterSlot < 3)
            sprintf_s(name, "WATER%03u.vso", waterSlot);
        else
            sprintf_s(name, "WATER%03u.pso", waterSlot - 3);
        assert(eq(file, name));
        CheckWaterMacros(macros, waterSlot);
        Program* result = &waterPrograms[waterSlot++];
        return failWater ? nullptr : result;
    }
    Program* CompileVertexShader(const char* path, const _D3DXMACRO* macros, const char* target, const char* file)
    {
        assert(waterSlot < 3 && eq(target, "vs_1_1"));
        return Record(path, macros, file);
    }
    Program* CompilePixelShader(const char* path, const _D3DXMACRO* macros, const char* target, const char* file)
    {
        assert(waterSlot >= 3 && eq(target, waterTarget));
        return Record(path, macros, file);
    }
    bool LoadStagesAndPasses()
    {
        assert(waterSlot == 41 && FnvMemory::Context() == outerContext);
        ++waterSlot;
        return true;
    }
    void ReleaseProgramsAndPasses();
    bool Initialize();
    ~WaterShader();
};

struct ImageSpaceShader
{
    using Descriptor = BSShaderManager::BSShaderMacro;
    NiPointer<Program> m_vertex, m_pixel;
    virtual void Reinitialize() = 0;
    virtual void LoadShaders(const Descriptor&, const Descriptor&, const char*, const char*, const char*);
    NiPointer<NiD3DPass> spPass[1];
    struct { unsigned short m_usMaxSize, m_usSize; } pTextures{};
    virtual void SetRenderPass(unsigned);
    virtual bool SetupPasses();
    virtual void SetPassStates();
    enum class AddressMode { Clamp, Wrap, WrapLast };
    bool BuildPass(AddressMode, bool);
    static void GetShaderPath(const char* path, char* out)
    {
        assert(phase == 0 || phase == 2);
        assert(eq(path, phase == 0 ? expectedVertex : expectedPixel));
        strcpy_s(out, 260, path);
        ++phase;
    }
    Program* CompileVertexShader(const char* path, const _D3DXMACRO* macros, const char* target, const char* file)
    {
        assert(phase == 1 && eq(path, expectedVertex) && eq(target, "vs_1_1"));
        char expected[260];
        sprintf_s(expected, "IS%s.vso", expectedName);
        assert(eq(file, expected));
        CheckMacros(macros, vertexDefine, false);
        ++phase;
        return compileFailure ? nullptr : &vertexProgram[active];
    }
    Program* CompilePixelShader(const char* path, const _D3DXMACRO* macros, const char* target, const char* file)
    {
        assert(phase == 3 && eq(path, expectedPixel) && expectedTarget && eq(target, expectedTarget));
        char expected[260];
        sprintf_s(expected, "IS%s.pso", expectedName);
        assert(eq(file, expected));
        CheckMacros(macros, pixelDefine, true);
        ++phase;
        return compileFailure ? nullptr : &pixelProgram[active];
    }
};

#include "image_programs.inl"

static void Run(ImageSpaceShader& effect, unsigned level, const char* target, int which, bool fail = false)
{
    BSShaderLevels::renderer = 1;
    BSShaderLevels::pixel = level;
    expectedTarget = cinematic ? "ps_2_a" : target;
    active = which;
    phase = 0;
    compileFailure = fail;
    // Deliberately disagree with the live size to detect use of the wrong field.
    capacity = fail ? 0u : level == 1 ? 1u : 3u;
    effect.pTextures.m_usMaxSize = static_cast<unsigned short>(capacity);
    effect.pTextures.m_usSize = capacity == 0 ? 1 : 0;
    acquired = returned = 0;
    ImageSpacePassState::useWaterStencil = which;
    ImageSpacePassState::stencilReference = which ? 0x2b : 0x80;
    DAT_0126f74c = &previous;
    effect.Reinitialize();
    assert(phase == 7 && recording.refs == 1 && acquired == capacity);
    assert(DAT_0126f74c == (fftAll || fftLast ? &previous : &recording));
    assert(recording.m_uiCurrentStage == capacity && returned == 0);
    for (unsigned i = 0; i != capacity; ++i)
    {
        assert(pool[i].m_uiRefCount == 1);
        pool[i].DecRefCount();
    }
    assert(returned == capacity);

    unsigned cursor = 0;
    auto expect = [&](unsigned key, unsigned value)
    {
        assert(cursor < recording.count && recording.keys[cursor] == key);
        assert(recording.values[cursor++] == value);
    };
    expect(7, 0);
    expect(14, 0);
    expect(27, 0);
    expect(15, 0);
    expect(168, 15);
    if (eq(expectedName, "STENCILCOPY"))
    {
        expect(52, 1);
        expect(56, 4);
        expect(57, which ? 0x2b : 0x80);
    }
    else if (eq(expectedName, "STENCILCOPYNOTEXNODEPTH"))
    {
        expect(14, 0);
        expect(52, 1);
        expect(56, 3);
    }
    else if (which && (eq(expectedName, "WATERDISPLACEMENTWADINGRIPPLE") ||
                       eq(expectedName, "WATERDISPLACEMENTWADINGHEIGHTMAP")))
    {
        expect(52, 1);
        expect(56, 3);
        expect(57, 1);
    }
    assert(cursor == recording.count);
    DAT_0126f74c = &previous;
    effect.SetRenderPass(0xffffffffu);
    assert(DAT_0126f74c == &recording && recording.refs == 1);
}

template<class Shader>
static void Check(const char* name, const char* vs, const char* ps,
                  const char* v = nullptr, const char* p = nullptr, bool empty = false)
{
    expectedName = name;
    expectedVertex = vs;
    expectedPixel = ps;
    vertexDefine = v;
    pixelDefine = p;
    emptyDefinition = empty;
    cinematic = eq(name, "Cinematic");
    noise = eq(name, "NOISESCROLLANDBLEND") || eq(name, "NOISENORMALMAP");
    fftAll = eq(name, "FFTWATERSPECTRUM") || eq(name, "FFTNORMALS") || eq(name, "FFTFILTER");
    fftLast = eq(name, "FFTHORIZONTALBUTTERFLY") || eq(name, "FFTVERTICALBUTTERFLY") ||
              eq(name, "FFTHORIZONTALSCRAMBLE") || eq(name, "FFTVERTICALSCRAMBLE");
    for (int i = 0; i < 2; ++i)
    {
        assert(!vertexProgram[i].refs && !pixelProgram[i].refs);
        vertexProgram[i] = {};
        pixelProgram[i] = {};
    }
    {
        Shader effect;
        Run(effect, 6, "ps_2_b", 0);
        Run(effect, 6, "ps_2_b", 0);
        assert(vertexProgram[0].retains == 1 && pixelProgram[0].retains == 1);
        Run(effect, 0, nullptr, 0);
        assert(pixelProgram[0].releases == (cinematic ? 0 : 1));
        Run(effect, 7, "ps_3_0", 1);
        assert(vertexProgram[0].releases == 1 && pixelProgram[0].releases == 1);
        Run(effect, 2, "ps_2_0", 1, true);
        assert(vertexProgram[1].releases == 1 && pixelProgram[1].releases == 1);
        Run(effect, 1, "ps_1_3", 0);
    }
    assert(!recording.refs);
    for (int i = 0; i < 2; ++i)
        assert(!vertexProgram[i].refs && !pixelProgram[i].refs);
}

static void CheckWater()
{
    // Inverse table: PC branch destinations by member offset, starting at +6C.
    // Slot 54 has storage but is not selected by any case at 00B81760.
    static constexpr unsigned ids[74] = {
        684, 687, 686, 685, 692, 693, 694, 695, 688, 691,
        690, 689, 696, 699, 698, 697, 701, 650, 653, 652,
        651, 654, 657, 656, 655, 658, 661, 660, 659, 662,
        665, 664, 663, 575, 576, 648, 700, 666, 702, 705,
        704, 703, 710, 711, 712, 713, 706, 709, 708, 707,
        714, 717, 716, 715, 0, 667, 668, 669, 670, 671,
        672, 673, 674, 675, 676, 677, 678, 679, 680, 681,
        682, 649, 718, 683
    };
    using namespace WaterPassState;
    NiShaderConstantMapEntry entries[9];
    Program programs[41];
    for (unsigned i = 0; i < 3; ++i)
        vertexEntries[i] = i == 1 ? nullptr : &entries[i];
    for (unsigned i = 0; i < 6; ++i)
        pixelEntries[i] = i == 4 ? nullptr : &entries[3 + i];
    for (auto& row : vertex)
        assert(!row.x && !row.y && !row.z && !row.w);
    for (auto& row : pixel)
        assert(!row.x && !row.y && !row.z && !row.w);
    auto checkReset = []() {
        for (auto& row : vertex)
            assert(!row.x && !row.y && !row.z && row.w == 1);
        for (auto& row : pixel)
            assert(!row.x && !row.y && !row.z && row.w == 1);
    };
    NiD3DPass passes[74];
    {
        WaterShader water;
        for (unsigned slot = 0; slot < 74; ++slot)
        {
            water.spRenderPass[slot] = &passes[slot];
            vertexMasks[slot] = (slot >> 4) << 1;
            pixelMasks[slot] = slot << 1;
        }
        for (unsigned id = 0; id <= 759; ++id)
        {
            DAT_0126f74c = &previous;
            NiD3DPass* expected = &previous;
            for (unsigned slot = 0; slot < 74; ++slot)
                if (ids[slot] && ids[slot] == id)
                    expected = &passes[slot];
            water.SetRenderPass(id);
            assert(DAT_0126f74c == expected);
            const unsigned slot = expected == &previous ? 0 : unsigned(expected - passes);
            water.Func_63(id);
            assert(DAT_0126f74c == expected);
            for (unsigned i = 0; i < 3; ++i)
            {
                assert(vertexEnabled[i] == ((slot >> (4 + i)) & 1));
                assert(entries[i].m_bEnabled == (i == 1 ? 0xaabbccdd : 0xaabbcc01));
            }
            for (unsigned i = 0; i < 6; ++i)
            {
                const unsigned bit = (slot >> i) & 1;
                assert(pixelEnabled[i] == bit);
                assert(entries[3 + i].m_bEnabled == (i == 4 ? 0xaabbccdd : (0xaabbcc00 | bit)));
            }
        }
        water.spRenderPass[0] = nullptr;
        DAT_0126f74c = &previous;
        water.SetRenderPass(0xffffffffu);
        assert(DAT_0126f74c == &previous);
        water.SetRenderPass(684);
        assert(!DAT_0126f74c);
        water.ClearAllTextureStages();
        assert(water.clears == 74);
        water.m_spVertexShader1 = &programs[0];
        water.m_spVertexShader2 = &programs[1];
        water.m_spVertexShader3 = &programs[2];
        for (unsigned i = 0; i < 38; ++i)
            water.m_aspPixelShaders[i] = &programs[3 + i];
        assert(!water.Initialize());
        for (auto& entry : entries)
            assert(!entry.refs);
        for (auto& program : programs)
            assert(!program.refs && program.releases == 1);
        for (auto& pass : passes)
            assert(!pass.refs && pass.releases == 1);
        checkReset();
        water.initResult = true;
        vertex[10].x = pixel[30].z = 42;
        assert(water.Initialize());
        checkReset();
        vertex[0].y = pixel[0].w = 42;
        water.spRenderPass[0] = &passes[0];
        water.m_spVertexShader1 = &programs[0];
        vertexEntries[0] = &entries[0];
    }
    checkReset();
    assert(entries[0].refs == 1 && !programs[0].refs);
    vertexEntries[0] = nullptr;
    for (auto& pass : passes)
        assert(!pass.refs);
}

static void CheckWaterReload()
{
    const int previousContext = FnvMemory::SetContext(7);
    outerContext = FnvMemory::Context();
    WaterShader water;
    BSShaderLevels::pixel = 7;
    for (int renderer : {-1, 0, 1, 2, 3, 4, 5, 6, 7, 8})
    {
        BSShaderLevels::renderer = renderer;
        waterTarget = renderer < 5 ? "ps_2_0" : renderer == 5 ? "ps_2_a" :
                      renderer == 6 ? "ps_2_b" : "ps_3_0";
        for (bool fail : {false, false, true})
        {
            failWater = fail;
            waterSlot = 0;
            water.Reinitialize();
            assert(waterSlot == 42 && FnvMemory::Context() == outerContext);
            assert(water.m_spVertexShader1.m_pObject == (fail ? nullptr : &waterPrograms[0]));
            assert(water.m_spVertexShader2.m_pObject == (fail ? nullptr : &waterPrograms[1]));
            assert(water.m_spVertexShader3.m_pObject == (fail ? nullptr : &waterPrograms[2]));
            for (unsigned i = 0; i < 38; ++i)
                assert(water.m_aspPixelShaders[i].m_pObject == (fail ? nullptr : &waterPrograms[i + 3]));
            for (auto& program : waterPrograms)
                assert(program.refs == (fail ? 0 : 1));
        }
    }
    FnvMemory::SetContext(previousContext);
}

int main()
{
    assert(ImageSpacePassState::useWaterStencil == 1 && ImageSpacePassState::stencilReference == 0x80);
    CheckWater();
    CheckWaterReload();
    // PC requests at B8F220..B94440 plus B8EE90 (fixed ps_2_a).
    const char* base = "imagespace\\1x\\v\\base.v.hlsl";
    const char* copyV = "imagespace\\1x\\v\\copy.v.hlsl";
    const char* copy = "imagespace\\1x\\p\\copy.p.hlsl";
    const char* noise = "imagespace\\2x\\p\\noise_P20.p.hlsl";
    const char* displaceV = "water\\2_ab\\v\\displace.v.hlsl";
    const char* displaceP = "water\\2_ab\\p\\displace.p.hlsl";
    const char* water = "water\\2_ab\\p\\waterhmap.p.hlsl";
    Check<ImageSpaceShaderStencilCopy>("STENCILCOPY", base, copy);
    Check<ImageSpaceShaderStencilCopyNoTextureNoDepth>("STENCILCOPYNOTEXNODEPTH", base, copy, nullptr, "NOTEX", true);
    Check<ImageSpaceShaderMenuUnpack>("COPYUNPACK", base, copy);
    Check<ImageSpaceShaderNoiseScrollAndBlend>("NOISESCROLLANDBLEND", base, noise, nullptr, "SCROLL_AND_BLEND");
    Check<ImageSpaceShaderNoiseNormalmap>("NOISENORMALMAP", base, noise, nullptr, "NORMALMAP");
    Check<ImageSpaceShaderTextureMask>("TEXMASK", copyV, copy, "MASK", "MASK", true);
    Check<ImageSpaceShaderWaterDisplacementClearSimulation>("WATERDISPLACEMENTCLEARSIMULATION", displaceV, displaceP, nullptr, "CLEAR_SIMULATION");
    Check<ImageSpaceShaderWaterDisplacementTexOffset>("WATERDISPLACEMENTTEXOFFSET", displaceV, displaceP, nullptr, "TEXCOORD_OFFSET");
    Check<ImageSpaceShaderWaterDisplacementWadingRipple>("WATERDISPLACEMENTWADINGRIPPLE", displaceV, displaceP, "RIPPLE_MAKER_WADING", "RIPPLE_MAKER_WADING");
    Check<ImageSpaceShaderWaterDisplacementRainRipple>("WATERDISPLACEMENTRAINRIPPLE", displaceV, displaceP, "RIPPLE_MAKER_RAIN", "RIPPLE_MAKER_RAIN");
    Check<ImageSpaceShaderWaterWadingHeightmap>("WATERDISPLACEMENTWADINGHEIGHTMAP", displaceV, displaceP, "HEIGHTMAP_WADING", "HEIGHTMAP_WADING");
    Check<ImageSpaceShaderWaterRainHeightmap>("WATERDISPLACEMENTRAINHEIGHTMAP", displaceV, displaceP, nullptr, "HEIGHTMAP_RAIN");
    Check<ImageSpaceShaderWaterBlendHeightmaps>("WATERDISPLACEMENTBLENDHEIGHTMAPS", displaceV, displaceP, nullptr, "BLEND_HEIGHTMAPS");
    Check<ImageSpaceShaderWaterSmoothHeightmap>("WATERSMOOTHHEIGHTMAP", displaceV, displaceP, "HEIGHTMAP_SMOOTH", "HEIGHTMAP_SMOOTH");
    Check<ImageSpaceShaderWaterDisplacementNormals>("WATERDISPLACEMENTNORMALS", displaceV, displaceP, nullptr, "NORMALS");
    Check<ImageSpaceShaderWaterFFTWaterSpectrum>("FFTWATERSPECTRUM", base, water, nullptr, "WATER_SPECTRUM");
    Check<ImageSpaceShaderWaterFFTHorizontalButterfly>("FFTHORIZONTALBUTTERFLY", base, water, nullptr, "HORIZONTAL_BUTTERFLY");
    Check<ImageSpaceShaderWaterFFTVerticalButterfly>("FFTVERTICALBUTTERFLY", base, water, nullptr, "VERTICAL_BUTTERFLY");
    Check<ImageSpaceShaderWaterFFTHorizontalScramble>("FFTHORIZONTALSCRAMBLE", base, water, nullptr, "HORIZONTAL_SCRAMBLE");
    Check<ImageSpaceShaderWaterFFTVerticalScramble>("FFTVERTICALSCRAMBLE", base, water, nullptr, "VERTICAL_SCRAMBLE");
    Check<ImageSpaceShaderWaterFFTNormals>("FFTNORMALS", base, water, nullptr, "NORMALS");
    Check<ImageSpaceShaderWaterFFTFilter>("FFTFILTER", base, water, nullptr, "FILTER");
    Check<ImageSpaceShaderWaterFFTDisplayNormals>("FFTDISPLAYNORMALS", base, water, nullptr, "DISPLAY_NORMALS");
    Check<ImageSpaceShaderWaterFFTDisplayAmplitude>("FFTDISPLAYAMPLITUDE", base, water, nullptr, "DISPLAY_AMPLITUDE");
    Check<ImageSpaceShaderWaterFFTDisplayWaterHeight>("FFTDISPLAYWATERHEIGHT", base, water, nullptr, "DISPLAY_WATER_HEIGHT");
    Check<ImageSpaceShaderCopyWithAlpha>("COPY", base, copy);
    Check<ImageSpaceShaderWaterFFTDisplayHighW>("FFTDISPLAYHIGHW", base, water, nullptr, "DISPLAY_HIGHW");
    Check<ImageSpaceShaderCinematic>("Cinematic", base, "imagespace\\2x\\p\\cinematic.p.hlsl");
    puts("Win32 image programs: 28 reloads x 6 cases, macros, cache names, null target, pass setup, states, ownership and water selection, constants, cleanup and 30 x 41 program requests passed.");
}
