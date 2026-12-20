// Real pass graph, slot lifetimes, water pass selection and shader parameters.
// Device resources, FFT upload and child draws are recording fixtures.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#define NOMINMAX
#define FNV64_NIPOINTER_INLINE_BODIES
#include <intrin.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "fnv_native_nirefobject.inl"
#include "imagespaceeffect.cpp"
#include "effect_one_input.inl"
#include "NiRenderedTexture.h"
#include "BSRenderedTexture.h"
#include "imagespaceshaderparam_types_ImageSpaceShaderParam.h"

BSTextureManager* DAT_011f91a8;
NiRenderer* DAT_011f9508;
#include "texture_slots.inl"

#include <cmath>
#include "ImageSpaceEffectWaterFFT.h"
#include "AutoMemContext.h"
#include "fnv_native_allocator.h"
template<class WriteRow>
static void UploadWaterRows(ImageSpaceTexture&, unsigned, unsigned, unsigned, WriteRow);
#include "water_passes.inl"
ImageSpaceEffect::~ImageSpaceEffect() = default;
void ImageSpaceEffect::Setup(ImageSpaceManager*, ImageSpaceEffectParam*) { std::abort(); }
void ImageSpaceEffect::Shutdown() { std::abort(); }
bool ImageSpaceEffect::IsActive() { std::abort(); }
void ImageSpaceEffect::BorrowTextures(ImageSpaceEffectParam*) { std::abort(); }
void ImageSpaceEffect::ReturnTextures() { std::abort(); }
bool ImageSpaceEffect::UpdateParams(ImageSpaceEffectParam*) { std::abort(); }
void ImageSpaceEffect::Render(NiObject*, GraphicsRenderer*, ImageSpaceEffectParam*, bool) { std::abort(); }

// Opaque argument identities passed to the recording callbacks; never dereferenced.
static unsigned ids[6];
static auto* geometry = reinterpret_cast<NiObject*>(&ids[0]);
static auto* renderer = reinterpret_cast<GraphicsRenderer*>(&ids[1]);
static auto* parentParams = reinterpret_cast<ImageSpaceEffectParam*>(&ids[2]);
static ImageSpaceEffectParam* ChildParams(unsigned index)
{
    return reinterpret_cast<ImageSpaceEffectParam*>(&ids[3 + index]);
}

struct Graph : ImageSpaceEffect
{
    unsigned step = 0;
    bool finalPass = false;

    void BorrowTextures(ImageSpaceEffectParam* params) override
    {
        assert(step == 0 && params == parentParams);
        ++step;
    }
    bool UpdateParams(ImageSpaceEffectParam* params) override
    {
        assert(params == parentParams && step % 2 == 1);
        const unsigned index = step / 2;
        assert(index < pEffectList.GetSize());
        auto& slots = pEffectList.GetAt(index)->pTextures;
        auto* output = pTextures.GetAt(pEffectOutput.GetAt(index));
        assert(slots.GetAt(0) == output && (!output || output->iFilterMode == 0));
        for (unsigned i = 1; i < slots.GetAllocatedSize(); ++i)
        {
            const auto& input = pEffectInputs.GetAt(index)[i - 1];
            if (input.iTexIndex < 0)
                continue;
            auto* texture = pTextures.GetAt(input.iTexIndex);
            assert(slots.GetAt(i) == texture);
            if (texture && texture != output)
                assert(texture->iFilterMode == input.iFilterMode);
        }
        ++step;
        return false; // PC calls Render even when this return value is false.
    }
    void ReturnTextures() override
    {
        assert(step == 1 + 2 * pEffectList.GetSize());
        ++step;
    }
};

struct Pass : ImageSpaceEffect
{
    Graph& graph;
    const unsigned index;
    Pass(Graph& owner, unsigned id) : graph(owner), index(id)
    {
        pTextures.SetSize(id + 3);
    }
    void Render(NiObject* object, GraphicsRenderer* device, ImageSpaceEffectParam* params, bool last) override
    {
        assert(graph.step == 2 + 2 * index && last == graph.finalPass);
        assert(object == geometry && device == renderer && params == ChildParams(index));
        ++graph.step;
    }
};

static void CheckBind()
{
    Graph graph{};
    auto& slots = graph.pTextures;
    slots.SetSize(4);
    ImageSpaceTexture a, b;
    a.bForceAniso = true;
    a.iClampMode = NiTexturingProperty::WRAP_S_CLAMP_T;
    graph.SetTexture(2, &a, 3);
    assert(slots.GetSize() == 3 && slots.GetEffectiveSize() == 1 && slots.GetAt(2) == &a);
    assert(a.iFilterMode == 3 && a.bForceAniso && a.iClampMode == NiTexturingProperty::WRAP_S_CLAMP_T);
    graph.SetTexture(2, &b, 2);
    assert(slots.GetEffectiveSize() == 1 && b.iFilterMode == 2 && a.iFilterMode == 3);
    graph.SetTexture(2, nullptr, 5);
    graph.SetTexture(2, nullptr, 5);
    assert(!slots.GetAt(2) && slots.GetSize() == 3 && !slots.GetEffectiveSize());
    graph.ProcessItems(geometry, renderer, parentParams, false);
    assert(graph.step == 2); // Empty graph still brackets the loop.
}

template<size_t Count>
static void CheckBlock(const ImageSpaceEffect::EffectInput* block, const int (&words)[Count])
{
    assert(FnvMemory::Size(block) == sizeof(words));
    assert(!std::memcmp(block, words, sizeof(words)));
}

static void CheckSingleInput()
{
    Graph graph{};
    graph.SetTextureArraySize(3);
    graph.SetEffectParamAt(2, -1, 5);
    graph.SetEffectParamAt(0, 1, 0);
    assert(graph.pEffectInputs.GetSize() == 3 && graph.pEffectInputs.GetEffectiveSize() == 2);
    assert(graph.pEffectParamList.GetEffectiveSize() == 0);
    assert(!graph.pEffectInputs.GetAt(1));
    CheckBlock(graph.pEffectInputs.GetAt(2), {-1, 5});
    CheckBlock(graph.pEffectInputs.GetAt(0), {1, 0});
    for (unsigned i : {0u, 2u})
    {
        g_memoryManager.Deallocate(graph.pEffectInputs.GetAt(i));
        graph.pEffectInputs.SetAt(i, nullptr);
    }
    assert(!graph.pEffectInputs.GetEffectiveSize());
}

static void CheckGraph()
{
    Graph graph{};
    ImageSpaceTexture textures[5], sentinel;
    Pass first(graph, 0), second(graph, 1), third(graph, 2);
    graph.pTextures.SetSize(6);
    for (unsigned i = 0; i < 5; ++i)
        graph.SetTexture(i, &textures[i], 1);
    graph.SetTexture(5, nullptr, 5);
    graph.SetTextureArraySize(3);
    assert(graph.pTextures.GetAllocatedSize() == 6 && graph.pTextures.GetEffectiveSize() == 5);
    assert(graph.pEffectList.GetAllocatedSize() == 3 && graph.pEffectParamList.GetAllocatedSize() == 3);
    assert(graph.pEffectInputs.GetAllocatedSize() == 3 && graph.pEffectOutput.GetAllocatedSize() == 3);
    graph.SetEffectAt(0, &first, ChildParams(0), 0);
    graph.SetEffectAt(1, &second, ChildParams(1), 4);
    graph.SetEffectAt(2, &third, ChildParams(2), 3);
    assert(graph.pEffectList.GetSize() == 3 && graph.pEffectList.GetEffectiveSize() == 3);
    assert(graph.pEffectParamList.GetEffectiveSize() == 3 && graph.pEffectOutput.GetEffectiveSize() == 2);

    graph.SetArrayEntry(0, 1, 2, 3, 6);
    graph.SetThreeInputs(1, 2, -1, 5, 6, 4, 3);
    graph.SetEntryRanges(2, 0, 1, 2, 3, 2, 4, 6, 1);
    assert(graph.pEffectInputs.GetSize() == 3 && graph.pEffectInputs.GetEffectiveSize() == 3);
    CheckBlock(graph.pEffectInputs.GetAt(0), {1, 3, 2, 6});
    CheckBlock(graph.pEffectInputs.GetAt(1), {2, 6, -1, 4, 5, 3});
    CheckBlock(graph.pEffectInputs.GetAt(2), {0, 2, 1, 4, 2, 6, 3, 1});

    second.SetTexture(2, &sentinel, 7);
    second.SetTexture(3, &sentinel, 7);
    for (unsigned run = 0; run < 2; ++run)
    {
        graph.step = 0;
        graph.finalPass = run != 0;
        graph.ProcessItems(geometry, renderer, parentParams, graph.finalPass);
        assert(graph.step == 8);
        assert(first.pTextures.GetSize() == 3 && first.pTextures.GetEffectiveSize() == 3);
        assert(second.pTextures.GetSize() == 4 && second.pTextures.GetEffectiveSize() == 3);
        assert(second.pTextures.GetAt(2) == &sentinel && sentinel.iFilterMode == 7); // Negative: skip.
        assert(!second.pTextures.GetAt(3)); // Nonnegative index, null texture: clear.
        assert(third.pTextures.GetSize() == 5 && third.pTextures.GetEffectiveSize() == 5);
        for (unsigned i = 0; i < 4; ++i)
            assert(third.pTextures.GetAt(i + 1) == &textures[i]);
        assert(textures[0].iFilterMode == 2 && textures[1].iFilterMode == 4 && textures[2].iFilterMode == 6);
        assert(textures[3].iFilterMode == 0); // Output wins even when aliased to input 4.
    }
    graph.SetTexture(3, nullptr, 0);
    graph.SetEffectParams(2);
    assert(!third.pTextures.GetAt(0) && !third.pTextures.GetAt(4) && third.pTextures.GetEffectiveSize() == 3);

    // Release just the raw pair blocks owned by this graph. The array and
    // texture lifetimes remain independent of the production renderer.
    for (unsigned i = 0; i < graph.pEffectInputs.GetSize(); ++i)
    {
        auto* block = graph.pEffectInputs.GetAt(i);
        g_memoryManager.Deallocate(block);
        assert(!FnvMemory::Size(block));
        graph.pEffectInputs.SetAt(i, nullptr);
    }
    assert(!graph.pEffectInputs.GetEffectiveSize());
}

// Only GPU resources are raw storage. A permanent reference on each keeps
// DeleteThis out of this check. All three slots are constructed normally.
static void CheckTextureSlots()
{
    alignas(BSRenderedTexture) unsigned char targetBytes[sizeof(BSRenderedTexture)]{};
    alignas(NiRenderedTexture) unsigned char imageBytes[sizeof(NiRenderedTexture)]{};
    auto* target = reinterpret_cast<BSRenderedTexture*>(targetBytes);
    auto* image = reinterpret_cast<NiRenderedTexture*>(imageBytes);
    target->IncRefCount();
    image->IncRefCount();
    target->spTexture[0] = image;
    ImageSpaceTexture a, b, c;
    assert(!a.GetTexture() && !a.GetRenderedTexture());
    a.ImageSpaceTexture_SetTexture(target);
    a.ImageSpaceTexture_SetTexture(target);
    a.bIsTextureBorrowed = true;
    a.iFilterMode = NiTexturingProperty::FILTER_BILERP;
    b.bForceAniso = true;
    b.NiShader_SetImplementation(2);
    b.SetTexture(image);
    assert(b.GetTexture() == image && !b.GetRenderedTexture());
    assert(a.GetTexture() == image && a.GetRenderedTexture() == target);
    assert(target->GetRefCount() == 2 && image->GetRefCount() == 3);
    assert(b.InitializeFields_00ba3940(&a) == &b);
    assert(target->GetRefCount() == 3 && image->GetRefCount() == 2);
    assert(b.bIsTextureBorrowed && !a.bIsTextureBorrowed && b.GetTexture() == image);
    assert(b.iFilterMode == a.iFilterMode && b.bForceAniso && b.iClampMode == 2);
    c.InitializeFields_00ba3940(&b);
    assert(!b.bIsTextureBorrowed && c.bIsTextureBorrowed && target->GetRefCount() == 4);
    c.InitializeFields_00ba3940(&c);
    assert(!c.bIsTextureBorrowed && c.ImageSpaceTexture_GetRenderedTexture() == target);
    assert(target->GetRefCount() == 4);
    a.ImageSpaceTexture_SetTexture(nullptr);
    assert(a.bIsRenderedTexture && !a.GetTexture() && !a.GetRenderedTexture());
    b.ImageSpaceTexture_ClearTexture();
    c.ImageSpaceTexture_ClearTexture();
    assert(b.bForceAniso && !b.iFilterMode && !b.iClampMode && !b.bIsRenderedTexture);
    assert(target->GetRefCount() == 1 && image->GetRefCount() == 2);
    target->spTexture[0] = static_cast<NiRenderedTexture*>(nullptr);
    assert(image->GetRefCount() == 1);
    std::puts("Win32: direct, rendered, empty, repeated and transferred texture slots passed");
}

// Isolated device boundary. No renderer, texture allocation or FFT kernel is
// faked inside the game; these callbacks only record the production CPU pass.
struct RecordedTarget
{
    alignas(BSRenderedTexture) unsigned char target[sizeof(BSRenderedTexture)]{};
    alignas(NiRenderedTexture) unsigned char image[sizeof(NiRenderedTexture)]{};
    BSRenderedTexture* Target() { return reinterpret_cast<BSRenderedTexture*>(target); }
    NiRenderedTexture* Image() { return reinterpret_cast<NiRenderedTexture*>(image); }
};
static RecordedTarget targets[7];
static unsigned issued, returned, initialized;
static unsigned returnOrder[7];
static bool failBorrow;

// Record just the device boundary, not the production math or grid lifetime.
template<class WriteRow>
static void UploadWaterRows(ImageSpaceTexture& slot, unsigned width, unsigned height,
                            unsigned stride, WriteRow write)
{
    assert(FnvMemory::Context() == 29 && issued == 4);
    auto& water = *WaterFFT::instance;
    assert(!water.m_b8 && water.weightsA && water.weightsB);
    ImageSpaceTexture* const expected[] = {&water.s58, &water.s68, &water.s88, &water.s78};
    const unsigned n = WaterFFT::resolution;
    assert(initialized < 4 && &slot == expected[initialized] && slot.GetTexture());
    assert(width == n && height == (initialized < 2 ? n : initialized == 2 ? 1u : 16u));
    assert(stride == (initialized == 0 ? 4u : initialized == 2 ? 2u : 16u));
    const unsigned bytes = n * stride;
    alignas(float) unsigned char storage[256 * 16 + 16];
    bool nonzero = false;
    for (unsigned i = 0; i < height; ++i)
    {
        std::memset(storage, 0xcd, sizeof(storage));
        write(i, storage, bytes);
        for (unsigned j = bytes; j < sizeof(storage); ++j)
            assert(storage[j] == 0xcd);
        const float* values = reinterpret_cast<const float*>(storage);
        for (unsigned j = 0; j < n; ++j)
        {
            if (&slot == &water.s58)
            {
                const double x = (i - n * 0.5) * WaterFFT::frequencyStep;
                const double y = (j - n * 0.5) * WaterFFT::frequencyStep;
                const double f = std::sqrt(std::sqrt(x * x + y * y) * WaterFFT::gravity);
                assert(std::fabs(values[j] - f) < 0.00001 && values[j] == water.weightsA[i][j]);
            }
            else if (&slot == &water.s68)
            {
                assert(std::isfinite(values[4*j]) && std::isfinite(values[4*j+2]));
                assert(values[4*j] == values[4*j+1] && values[4*j] == water.weightsB[n-i][n-j]);
                assert(values[4*j+2] == values[4*j+3] && values[4*j+2] == water.weightsB[i][j]);
                if (values[4*j+2] != 0) nonzero = true;
                if (WaterFFT::highResolution && i < 32 && j < 32) assert(values[4*j+2] == 0);
                if (WaterFFT::highResolution && i > n-32 && j < 32)
                    assert(values[4*j+2] == water.weightsB[i + 64 - n][j]);
            }
            else if (&slot == &water.s88)
            {
                unsigned mirror = 0;
                for (unsigned k = 1; k < n; k <<= 1)
                    mirror = 2 * mirror + ((j & k) != 0);
                const auto index = static_cast<unsigned short>((mirror + .5) * 65535.0 / n);
                assert(reinterpret_cast<const unsigned short*>(storage)[j] == index);
            }
            else if (i < unsigned(WaterFFT::iterations))
            {
                const unsigned half = 1u << i;
                const unsigned low = j & ~half;
                assert(values[4*j] == ((j & half) ? -1 : 1) * (low + half + .5) / n);
                assert(values[4*j+1] == (low + .5) / n);
                const double phase = (j % half) * 3.1415927410125732 / half;
                assert(std::fabs(values[4*j+2] - std::cos(phase)) < .00001);
                assert(std::fabs(values[4*j+3] - std::sin(phase)) < .00001);
            }
            else
                for (unsigned c = 0; c < 4; ++c) assert(values[4*j+c] == 0);
        }
    }
    if (&slot == &water.s68) assert(nonzero);
    ++initialized;
}

BSRenderedTexture* BSTextureManager::CreateRenderTargetTexture(
    NiRenderer* device, int type, unsigned flags, BSRenderedTexture* alias, unsigned offset)
{
    assert(device == DAT_011f9508 && !flags && !alias && !offset);
    if (failBorrow)
    {
        assert(type == 33);
        return nullptr;
    }
    const int kinds[] = {13, 14, 15, 16, 7, 7, 7};
    assert(issued < 7 && type == kinds[issued]);
    return targets[issued++].Target();
}

void BSTextureManager::AddRenderedTexture(BSRenderedTexture* target)
{
    if (failBorrow)
    {
        assert(!target);
        ++returned;
        return;
    }
    assert(returned < 7 && target && target->GetRefCount() >= 2);
    unsigned slot = 0;
    while (slot < issued && targets[slot].Target() != target)
        ++slot;
    assert(slot < issued);
    for (unsigned i = 0; i < returned; ++i)
        assert(returnOrder[i] != slot);
    returnOrder[returned++] = slot;
}

static unsigned passNumber;
static ImageSpaceTexture* finalSlots;
struct WaterPass final : ImageSpaceEffect
{
    unsigned index;
    ImageSpaceShaderParam* expected;
    void Render(NiObject* object, GraphicsRenderer* device, ImageSpaceEffectParam* params, bool endFrame) override
    {
        assert(object == geometry && device == renderer && params == expected && endFrame);
        const unsigned n = WaterFFT::iterations;
        const unsigned last = 2 * n + 3;
        assert(passNumber <= last);
        unsigned expectedPass = 0;
        if (passNumber == 1) expectedPass = 3;
        else if (passNumber == last) expectedPass = WaterFFT::usePassFive ? 5 : 6;
        else if (passNumber == n + 2) expectedPass = 4;
        else if (passNumber >= 2) expectedPass = passNumber < n + 2 ? 1 : 2;
        assert(index == expectedPass);
        auto* out = pTextures.GetAt(0);
        auto* input = pTextures.GetAt(1);
        const float* constants = expected->m_pfPixelShaderConstants;
        if (passNumber < last)
        {
            const unsigned output = index == 0 ? 4 : ((passNumber & 1) ? 5 : 6);
            const unsigned first = index == 0 ? 3 : ((index == 3 || index == 4) ? 0 : 1);
            const unsigned second = index == 0 ? 2 : (index == 3 ? 4 : 11 - output);
            if (passNumber == last - 1)
                assert(out == finalSlots + 1);
            else
                assert(out->GetTexture() == targets[output].Image());
            assert(input->GetTexture() == targets[first].Image());
            assert(pTextures.GetAt(2)->GetTexture() == targets[second].Image());
        }
        else
        {
            assert(out == finalSlots && input == finalSlots + 1);
            if (index == 5)
                assert(constants[8] == WaterFFT::inverseResolution && constants[9] == 4.0f);
        }
        if (index == 0)
            assert(constants[0] == 2.5f && constants[1] == 0);
        if (index == 1 || index == 2)
        {
            const unsigned i = passNumber - (index == 1 ? 2 : n + 3);
            assert(constants[4] == (i * 2 + 1) / 32.0f && constants[5] == 4.0f);
        }
        ++passNumber;
    }
};

static void CheckWater(bool high, bool alternate)
{
    issued = returned = initialized = passNumber = 0;
    WaterFFT::highResolution = high;
    for (auto& entry : targets)
    {
        if (!entry.Target()->GetRefCount())
        {
            entry.Target()->IncRefCount();
            entry.Image()->IncRefCount();
        }
        entry.Target()->spTexture[0] = entry.Image();
    }
    {
        ImageSpaceTexture outputs[2];
        finalSlots = outputs;
        ImageSpaceShaderParam params[7];
        WaterPass children[7]{};
        ImageSpaceEffectWaterFFT water{};
        water.m_b0 = water.m_b4 = -1.0f;
        WaterFFT::Initialize(&water, water.m_b0, water.m_b4);
        assert(water.m_b0 == 0 && water.m_b4 == 0 && WaterFFT::instance == &water);
        assert(WaterFFT::highResolution == high && WaterFFT::usePassFive);
        assert(WaterFFT::resolution == (high ? 256 : 128) && WaterFFT::iterations == (high ? 8 : 7));
        assert(WaterFFT::inverseResolution == 1.0f / WaterFFT::resolution);
        assert(WaterFFT::windDegrees == 90 && WaterFFT::windSpeed == 5 && WaterFFT::amplitudeScale == 0.5f);
        assert(WaterFFT::timeScale == 1 && WaterFFT::shaderScale == 4);
        assert(ImageSpaceEffectWaterFFT_Phillips(0, 1) > 0);
        assert(ImageSpaceEffectWaterFFT_Phillips(0, -1) == 0);
        WaterFFT::usePassFive = alternate;
        water.m_b0 = 2.5f;
        water.bParamsChanged = false;
        water.m_b8 = false;
        water.pEffectList.SetSize(7);
        water.pEffectParamList.SetSize(7);
        water.pTextures.SetSize(2);
        for (unsigned i = 0; i < 7; ++i)
        {
            children[i].index = i;
            children[i].expected = &params[i];
            children[i].pTextures.SetSize(3);
            params[i].m_pfPixelShaderConstants = static_cast<float*>(g_memoryManager.Allocate(12 * sizeof(float)));
            params[i].m_iPixelShaderConstantCount = 3;
            water.pEffectList.SetAt(i, &children[i]);
            water.pEffectParamList.SetAt(i, &params[i]);
        }
        water.SetTexture(0, outputs, 0);
        water.SetTexture(1, outputs + 1, 0);
        const int count = high ? 61953 : 16641;
        std::srand(73);
        for (int i = 0; i < 2 * count; ++i) rand();
        const int after = rand();
        std::srand(73);
        const int previousContext = FnvMemory::SetContext(42);
        water.Render(geometry, renderer, nullptr, false);
        assert(initialized == 4 && issued == 7 && passNumber == (high ? 20u : 18u) && returned == 3);
        assert(water.m_b8 && !water.weightsA && !water.weightsB && FnvMemory::Context() == 42);
        FnvMemory::SetContext(previousContext);
        assert(rand() == after);
        assert(returnOrder[0] == 4 && returnOrder[1] == 6 && returnOrder[2] == 5);
    }
    assert(returned == 7);
    // BA26F0 checks +88/+78/+58/+68. BA12D0 destroys +98 (empty), +88/+78/+68/+58.
    const unsigned expected[] = {0, 1, 3, 2};
    for (unsigned i = 0; i < 4; ++i)
        assert(returnOrder[3 + i] == expected[i]);
    for (auto& entry : targets)
    {
        assert(entry.Target()->GetRefCount() == 1);
        entry.Target()->spTexture[0] = static_cast<NiRenderedTexture*>(nullptr);
        assert(entry.Image()->GetRefCount() == 1);
    }
    finalSlots = nullptr;
}

static void CheckBorrowLifecycle()
{
    alignas(BSTextureManager) unsigned char manager[sizeof(BSTextureManager)]{};
    DAT_011f91a8 = reinterpret_cast<BSTextureManager*>(manager);
    DAT_011f9508 = reinterpret_cast<NiRenderer*>(&ids[5]);
    failBorrow = true;
    {
        auto* empty = new ImageSpaceTexture;
        empty->CreateRenderTargetTexture(BSTextureManager::BSTM_RT_SCENE_DEPTH_BUFFER);
        assert(empty->bIsTextureBorrowed && empty->bIsRenderedTexture && !empty->GetTexture());
        delete empty;
        assert(!FnvMemory::Size(empty) && returned == 1);
    }
    failBorrow = false;
    assert(!WaterFFT::instance && !WaterFFT::highResolution && !WaterFFT::usePassFive);
    assert(!WaterFFT::resolution && !WaterFFT::iterations && !WaterFFT::timeScale);
    for (bool high : {false, true})
        for (bool alternate : {false, true})
            CheckWater(high, alternate);
    DAT_011f91a8 = nullptr;
    DAT_011f9508 = nullptr;
    std::puts("Win32: failed checkout, 128/256 FFT sizing, four pass sequences and ordered returns passed");
}

static void CheckWaterCurve()
{
    // Export the actual Win32 float words for comparison to the PC reference
    // hashes. All output stays in the test directory.
    FILE* output = nullptr;
    assert(!fopen_s(&output, "curve.bin", "wb"));
    assert(fwrite(g_akBA13D0Curve, 1, sizeof(g_akBA13D0Curve), output) == 424);
    assert(!fclose(output));
    assert(!fopen_s(&output, "samples.bin", "wb"));
    for (int draw = 0; draw <= RAND_MAX; ++draw)
    {
        const float value = WaterCurveSample(draw);
        assert(fwrite(&value, sizeof(float), 1, output) == 1);
    }
    assert(!fclose(output));
    assert(WaterCurveSample(16383) == 1.0f && WaterCurveSample(16384) == 0.0f);
    assert(WaterCurveSample(25240) == .71f && WaterCurveSample(25241) == .74f);
    std::srand(420);
    const int first = rand();
    const int next = rand();
    std::srand(420);
    assert(randnormal(2.0f, .5f) == WaterCurveSample(first) * .5f + 2.0f && rand() == next);
}

int main()
{
    _set_error_mode(_OUT_TO_STDERR);
    assert(FnvMemory::Initialize());
    CheckWaterCurve();
    CheckTextureSlots();
    CheckBorrowLifecycle();
    CheckBind();
    CheckSingleInput();
    CheckGraph();
    std::puts("Win32: typed texture bindings, 1/2/3/4 input blocks, child filters, counts and pass order passed");
}
