// Test only the parameter methods, without constructing the entire effect graph.
#include <cassert>
#include <cstdarg>
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiStream.h"
#include "BSSimpleList.h"
#include "ImageSpaceModifierInstanceTemp.h"
#include "BSFormat.h"
#include <cstdio>
#include <mutex>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "ImageSpaceEffect.h"
#include "fnv_native_allocator.h"
#include "AutoMemContext.h"
#include "ImageSpaceModifierState.h"
#include "imagespacemanager_types_ImageSpaceManager.h"
#include "ImageSpaceLighting.h"
#include "ImageSpaceBlur.h"
#include "ImageSpaceManager.h"

#ifdef NDEBUG
#error This test requires assertions
#endif

ImageSpaceManager::ImageSpaceManager() = default;
ImageSpaceManager::~ImageSpaceManager() = default;
float DAT_0120240c; // independent second input to the hit-effect predicate
#include "parameters.inl"

// Exercise the real getters on small records; the form registry and
// construction of full engine objects are outside this test.
namespace
{
struct TESForm
{
    virtual ~TESForm() = default;
    static TESForm* GetFormByID(unsigned);
};
struct TESImageSpace : TESForm {};
TESForm* interior;
TESForm* exterior;
unsigned queries, lastId;
TESForm* TESForm::GetFormByID(unsigned id)
{
    ++queries;
    lastId = id;
    assert(id == 0x160 || id == 0x161);
    return id == 0x160 ? interior : exterior;
}

struct BSExtraData
{
    unsigned char cEtype;
    BSExtraData* pNext;
};
struct ExtraCellImageSpace : BSExtraData { void* pImageSpace; };
struct BaseExtraList
{
    BSExtraData* pHead{};
    BSExtraData* GetExtraData(unsigned char);
    BSExtraData* GetExtraData(unsigned char) const;
};
struct ExtraDataList : BaseExtraList { TESImageSpace* GetImageSpace(); };
struct TESWorldSpace
{
    enum PARENT_USE_FLAG { PU_IMAGESPACE = 5 };
    TESImageSpace* pImageSpace{};
    unsigned short sParentUseFlags{};
    TESWorldSpace* pParentWorld{};
    bool GetParentUseFlag(PARENT_USE_FLAG);
    TESWorldSpace* GetParentWorld(PARENT_USE_FLAG);
    TESImageSpace* GetUsableImageSpace();
};
struct TESObjectCELL
{
    unsigned char cCellFlags{};
    ExtraDataList extraData;
    TESWorldSpace* pParentWorldSpace{};
    bool IsCellInterior() const;
    unsigned char GetFakeExterior();
    ExtraDataList* GetExtraDataList();
    TESWorldSpace* GetParentWorldSpace();
    TESImageSpace* GetImageSpace();
    TESImageSpace* GetUsableImageSpace();
};
#include "parameter_routing.inl"

void checkCellRouting()
{
    TESImageSpace local, world, indoor, outdoor;
    TESForm wrongType;
    interior = &indoor;
    exterior = &outdoor;
    TESWorldSpace root, child, leaf;
    root.pImageSpace = &world;
    child.pParentWorld = &root;
    leaf.pParentWorld = &child;
    child.sParentUseFlags = 0x20;
    leaf.sParentUseFlags = 0x20;
    TESObjectCELL cell;
    cell.pParentWorldSpace = &leaf;
    ExtraCellImageSpace entry{{0x59, nullptr}, &local};
    BSExtraData other{0x58, &entry};
    cell.extraData.pHead = &other;
    assert(cell.GetUsableImageSpace() == &local);
    entry.pImageSpace = nullptr;
    assert(cell.GetUsableImageSpace() == &world);
    other.pNext = nullptr;
    leaf.pImageSpace = &local;
    assert(cell.GetUsableImageSpace() == &local && queries == 0);
    leaf.pImageSpace = nullptr;
    child.sParentUseFlags = 0x10;
    assert(cell.GetUsableImageSpace() == &outdoor && lastId == 0x161);
    child.sParentUseFlags = 0x20;
    cell.cCellFlags = 1;
    assert(cell.GetUsableImageSpace() == &indoor && lastId == 0x160);
    interior = &wrongType;
    assert(!cell.GetUsableImageSpace() && lastId == 0x160 && queries == 3);
    cell.cCellFlags = 0x81;
    assert(cell.GetUsableImageSpace() == &outdoor && lastId == 0x161 && queries == 4);
    interior = exterior = nullptr;
}
}

using Data = ImageSpaceModifierParameterData;

// Validate the calls on a small effect table, without constructing a renderer.
struct RecordingEffect final : ImageSpaceParameterSink
{
    Data* data;
    int* step;
    ImageSpaceParameterSink** table;
    ImageSpaceParameterSink* replacement;
    int slot;
    void v0() override { assert(false); }
    void v1() override { assert(false); }
    void v2() override { assert(false); }
    void v3() override { assert(false); }
    void v4() override { assert(false); }
    void v5() override { assert(false); }
    void v6() override { assert(false); }
    void v7() override { assert(false); }
    void v8(void* record) override
    {
        switch ((*step)++)
        {
        case 0: assert(slot == 0 && record == data->m_afSecondParameterSet); break;
        case 1: assert(slot == 1 && record == data->m_afFirstParameterSet); break;
        case 2: assert(slot == 8 && record == data->m_afThirdParameterSet); break;
        default: assert(false);
        }
    }
    void v9(void* colors, int word) override
    {
        assert((*step)++ == 3 && slot == 3);
        assert(colors == data->m_afColorAndAlphaParameters && word == 0x125678ab);
        table[3] = replacement;
    }
    void v10(void* fourth) override
    {
        assert((*step)++ == 4 && slot == 9);
        assert(fourth == data->m_afFourthParameterSet);
    }
};

// The frame method runs against a small world fixture. The list, reference
// counts, time checks, destructors, allocator and frame body are production code.
struct Main { void OnIdle_UpdateImageSpace(bool); };
struct ModifierWorld
{
    BSSimpleList<NiPointer<ImageSpaceModifierInstance>> modifiers;
    auto* GetActiveImageSpaceModifierList() { return &modifiers; }
};
static ModifierWorld* g_TES;
static struct { float fDelta; } g_timeGlobal;
static ImageSpaceManager* DAT_011f91ac;
#include "modifier_lifetime.inl"

struct TrackedEffect final : ImageSpaceModifierInstanceTemp
{
    int& applied;
    int& destroyed;
    TrackedEffect(float duration, int& calls, int& released)
        : ImageSpaceModifierInstanceTemp(0, 1, nullptr, duration), applied(calls), destroyed(released)
    {
        bIsWeather = false;
        iFlags = 0;
    }
    ~TrackedEffect() override { ++destroyed; }
    void Apply() override { ++applied; }
};

static void checkLifetime(ImageSpaceManager& manager)
{
    const auto objects = NiRefObject::ms_lObjectCount;
    int applied = 0, destroyed = 0;
    {
        ModifierWorld world;
        Main frame;
        DAT_011f91ac = &manager;
        g_TES = &world;
        g_timeGlobal.fDelta = 0.25f;
        ImageSpaceModifierState::currentTime = 1.0f;
        SetImageSpaceModifiersEnable(1);
        auto& list = world.modifiers;
        list.AddTail(ModifierItem(nullptr));
        assert(list.IsEmpty());
        list.AddTail(ModifierItem(new TrackedEffect(1.0f, applied, destroyed)));
        list.AddTail(ModifierItem(new TrackedEffect(1.0f, applied, destroyed)));
        auto* held = new TrackedEffect(0, applied, destroyed);
        list.AddTail(ModifierItem(held));
        assert(held->GetRefCount() == 1 && !held->GetInstanceForm());
        char label[2048];
        list.GetItem()->PrintInfo(label);
        assert(!std::strcmp(label, "  Temp"));
        assert(BSsprintf(label, 2048, "%s %s Str: %1.3f ", "W", "(NULL)", 0.5) == 20);
        assert(!std::strcmp(label, "W (NULL) Str: 0.500 "));

        frame.OnIdle_UpdateImageSpace(false); // equal to duration is not expired
        assert(applied == 3 && destroyed == 0 && ImageSpaceModifierState::currentTime == 1);
        frame.OnIdle_UpdateImageSpace(true);
        assert(applied == 4 && destroyed == 2 && ImageSpaceModifierState::currentTime == 1.25f);
        assert(list.GetItem().m_pObject == held && !list.GetNext() && held->GetRefCount() == 1);
        SetImageSpaceModifiersEnable(0);
        list.AddTail(ModifierItem(new TrackedEffect(0.5f, applied, destroyed)));
        frame.OnIdle_UpdateImageSpace(false);
        assert(applied == 4 && destroyed == 3 && list.GetNext() && list.GetNext()->IsEmpty());
        list.AddTail(ModifierItem(held)); // reuse empty tail
        assert(held->GetRefCount() == 2 && !list.GetNext()->GetNext());
        list.Remove(ModifierItem(held));
        assert(held->GetRefCount() == 1 && !list.GetNext() && destroyed == 3);
        SetImageSpaceModifiersEnable(1);
        g_TES = nullptr;
        DAT_011f91ac = nullptr;
    }
    assert(destroyed == 4 && NiRefObject::ms_lObjectCount == objects);
}

static void checkDepth(ImageSpaceManager& manager)
{
    ImageSpaceEffectDepthOfFieldParams dof{};
    ImageSpaceEffectDepthRadialBlurParams depth{};
    ImageSpaceModifierRampState radial{};
    ImageSpaceModifierStrengthState motion{};
    ImageSpaceEffect* effects[13]{};
    effects[4] = reinterpret_cast<ImageSpaceEffect*>(&dof);
    effects[5] = reinterpret_cast<ImageSpaceEffect*>(&depth);
    effects[6] = reinterpret_cast<ImageSpaceEffect*>(&radial);
    effects[12] = reinterpret_cast<ImageSpaceEffect*>(&motion);
    ImageSpaceEffect** base = effects;
    std::memcpy(manager.pEffectList + sizeof(void*), &base, sizeof(base));
    dof.passes.SetSize(5);
    bool* slots = dof.passes.m_pBase;
    slots[4] = true; // outside the PC's four pass switches

    for (int mode : {1, 2, 0, 3, -1, 0x7fffffff})
    {
        depth.bParamsChanged = false;
        depth.SetMode(mode);
        assert(depth.iMode == mode && depth.bParamsChanged && !depth.bIsActive);
        assert(depth.fFront == (mode == 0 || mode == 1 ? 1.0f : 0.0f));
        assert(depth.fBack == (mode == 0 || mode == 2 ? 1.0f : 0.0f));
        depth.fFront = 8;
        depth.fBack = 9;
        depth.bParamsChanged = false;
        depth.SetMode(mode);
        assert(!depth.bParamsChanged && depth.fFront == 8 && depth.fBack == 9);
    }

    for (bool mask : {false, true, true, false})
    {
        manager.BeginParamModifiers();
        manager.fHighestDOFStrengthValue = 1;
        manager.fCurrentDOFDistanceValue = 11;
        manager.fCurrentDOFRangeValue = 3;
        manager.fCurrentDOFMaskConst = 4;
        manager.fCurrentDOFMode = 2;
        manager.bCurrentDOFUseMask = mask;
        manager.fHighestDepthRadialBlurStrengthValue = 5;
        manager.fCurrentDepthRadialBlurDistance = 20;
        manager.fCurrentDepthRadialBlurRange = 6;
        manager.fCurrentDepthRadialBlurMode = 1;
        manager.fCurrentDepthRadialBlurRampupValue = 7;
        manager.fCurrentDepthRadialBlurStartValue = 8;
        manager.fHighestRadialBlurStrengthValue = 9;
        manager.fHighestMotionBlurStrengthValue = 10;
        manager.EndParamModifiers();
        assert(dof.passes.m_pBase == slots && dof.passes.m_usSize == 4 && dof.passes.m_usESize == 3);
        assert(slots[0] && slots[1] && slots[2] != mask && slots[3] == mask && slots[4]);
        assert(dof.bParamsChanged && !dof.bIsActive && dof.eMode == 2 && dof.m_fMaskConstant == 4);
        assert(dof.fStrength == 1 && dof.fDistance == 11 && dof.fRange == 3);
        assert(depth.iMode == 1 && depth.fFront == 1 && depth.fBack == 0);
        assert(depth.fNear == 14 && depth.fFar == 26 && depth.fRange == 6);
        assert(depth.fStrength == 5 && depth.fRadialStrength == 5 && depth.m_fRampUp == 7 && depth.fStart == 8);
        assert(radial.fWaterLevelItem == 9 && motion.fWaterLevelItem == 10);
    }
    checkLifetime(manager);
    std::memset(manager.pEffectList, 0, sizeof(manager.pEffectList));
}

static void checkLighting(ImageSpaceManager& manager)
{
    using namespace ImageSpaceLighting;
    assert(luminanceRamp == 1 && skyTransitionRamp == 1);
    assert(!grassDimmer && !treeDimmer && !sunlightDimmer && !lighting);
    Data& data = manager.CurrentParameterData;
    data.ShaderConstantData = 0x125678ab;
    auto& values = data.m_afFirstParameterSet;
    values[2] = 2;
    values[8] = 8;
    values[11] = 11;
    values[12] = 12;
    values[13] = 13;
    ImageSpaceParameterSink* entries[9]{};
    ImageSpaceParameterSink** base = entries;
    std::memcpy(manager.pEffectList + sizeof(void*), &base, sizeof(base));
    RecordingEffect recorders[10];
    int step = 0;
    for (int slot = 0; slot < 10; ++slot)
    {
        auto& r = recorders[slot];
        r.data = &data;
        r.step = &step;
        r.slot = slot;
        r.table = entries;
        r.replacement = &recorders[9];
        if (slot < 9)
            entries[slot] = &r;
    }
    manager.ApplyCurrentParameterData(false);
    assert(step == 5 && luminanceRamp == 8 && skyTransitionRamp == 1);
    assert(lighting == 2 && sunlightDimmer == 11 && grassDimmer == 12 && treeDimmer == 13);
    for (auto& entry : entries)
        entry = nullptr;
    values[8] = 0.125f;
    values[13] = 0.75f;
    manager.ApplyCurrentParameterData(true);
    assert(step == 5 && luminanceRamp == 8 && skyTransitionRamp == 0.125f);
    assert(treeDimmer == 0.75f && grassDimmer == 12);
    std::memset(manager.pEffectList, 0, sizeof(manager.pEffectList));
}

static void checkModifiers(ImageSpaceManager& manager)
{
    assert(ImageSpaceModifierState::currentTime == 0.0f);
    assert(TESImageSpaceModifier_GetEnable() == 1);
    SetImageSpaceModifiersEnable(0);
    assert(!TESImageSpaceModifier_GetEnable());
    SetImageSpaceModifiersEnable(7);
    assert(TESImageSpaceModifier_GetEnable() == 7);
    TESImageSpaceModifier_AdvanceCurrentTime(0.125f);
    TESImageSpaceModifier_AdvanceCurrentTime(0.375f);
    assert(ImageSpaceModifierState::currentTime == 0.5f);

    manager.CurrentParameterData = {};
    manager.CurrentParameterData.m_afFirstParameterSet[13] = 4.0f;
    manager.CurrentParameterData.m_afSecondParameterSet[2] = 2.0f;
    manager.CurrentParameterData.m_afColorAndAlphaParameters[3] = 8.0f;
    manager.BeginParamModifiers();
    Data empty{};
    for (auto& data : manager.WeatherParameterData)
    {
        assert(std::memcmp(&data, &empty, sizeof(Data)) == 0);
        data.m_afThirdParameterSet[2] = 3.5f;
        data.m_afFourthParameterSet[1] = 4.5f;
        data.ShaderConstantData = 0x11223344;
    }
    manager.ResetWeatherData();
    for (int i = 0; i != 2; ++i)
    {
        const auto& data = manager.WeatherParameterData[i];
        const float expected = i == 0 ? 1.0f : 0.0f;
        for (float value : data.m_afFirstParameterSet)
            assert(value == expected);
        for (float value : data.m_afSecondParameterSet)
            assert(value == expected);
        for (float value : data.m_afColorAndAlphaParameters)
            assert(value == expected);
        assert(data.m_afThirdParameterSet[2] == 3.5f);
        assert(data.m_afFourthParameterSet[1] == 4.5f);
        assert(data.ShaderConstantData == 0x11223344);
    }
    float first[] = {2.0f, -1.0f}, second[] = {-1.0f, 3.0f}, rgba[] = {1.0f, 2.0f};
    manager.AccumulateComponentValues(1, 13, first, 0.5f);
    manager.AccumulateComponentValues(0, 2, second, 0.25f);
    manager.AccumulateComponentValues(3, 3, rgba, 0.25f);
    manager.AccumulateComponentValues(2, 3, nullptr, 1.0f);
    assert(FnvMemory::Context() == 17);

    NiColorA tint(0.25f, 0.5f, 0.75f, 0.75f), weatherTint(0.5f, 0.25f, 1.0f, 0.25f);
    NiColorA fade(1.0f, 0.5f, 0.0f, 0.25f), weatherFade(0.5f, 1.0f, 0.5f, 0.5f);
    manager.ApplyTintColorParamModifier(tint);
    manager.SetFadeColorParamModifier(fade);
    manager.ApplyTintColorParamModifierWeather(weatherTint);
    manager.ApplyFadeColorParamModifierWeather(weatherFade);
    assert(tint.r == 0.1875f && fade.r == 0.25f);
    assert(manager.kWeatherTintColor.r == 0.5f && manager.kWeatherFadeColor.g == 1.0f);
    manager.EndWeatherModifiers();
    assert(FnvMemory::Context() == 17);
    const Data& current = manager.CurrentParameterData;
    assert(current.m_afFirstParameterSet[13] == 7.5f);
    assert(current.m_afSecondParameterSet[2] == 2.25f);
    assert(current.m_afColorAndAlphaParameters[3] == 10.5f);
    assert(manager.fHighestTintValue == 0.75f && manager.fHighestFadeValue == 0.5f);
    const auto& t = manager.kTintColor;
    const auto& f = manager.kFadeColor;
    assert(t.r == 0.3125f && t.g == 0.4375f && t.b == 0.8125f && t.a == 1.0f);
    assert(f.r == 0.5f && f.g == 0.625f && f.b == 0.25f && f.a == 0.75f);
}

int main()
{
    const int original = FnvMemory::SetContext(17);
    ImageSpaceManager manager;
    DAT_011ff940.m_afFirstParameterSet[14] = 4.0f;
    DAT_011ff940.ShaderConstantData = 0xabcdef01u;
    manager.InitDefaultParameter();
    assert(DAT_011ff940.m_afFirstParameterSet[14] == 4.0f);
    assert(DAT_011ff940.ShaderConstantData == 0xabcdef01u);
    DAT_011ff940.m_afFirstParameterSet[14] = 0;
    DAT_011ff940.ShaderConstantData = 0;
    assert(_setmode(_fileno(stdout), _O_BINARY) != -1);
    assert(std::fwrite(&DAT_011ff940, sizeof(Data), 1, stdout) == 1);

    Data base = DAT_011ff940;
    Data overrideData = DAT_011ff940;
    base.m_afFirstParameterSet[0] = 2.25f;
    base.ShaderConstantData = 0x12345678u;
    overrideData.m_afColorAndAlphaParameters[11] = -3.5f;
    overrideData.ShaderConstantData = 0xfedcba98u;
    manager.WeatherParameterData[0] = base;
    manager.WeatherParameterData[1] = overrideData;
    manager.bIsReady = true;
    auto check = [&](const Data* normal, const Data* alternate, const Data& expected) {
        manager.SetBaseParameters(normal);
        assert(FnvMemory::Context() == 17);
        manager.SetOverrideParameters(alternate);
        assert(FnvMemory::Context() == 17);
        ImageSpaceBlur::amount = 3.0f;
        ImageSpaceBlur::doubleVision = 0;
        assert(!ImageSpaceEffectGetHit_IsActive());
        ImageSpaceBlur::doubleVision = 0.25f;
        assert(ImageSpaceEffectGetHit_IsActive());
        manager.ResetToBaseParameterData();
        assert(!ImageSpaceEffectGetHit_IsActive() && ImageSpaceBlur::amount == 0.0f);
        assert(ImageSpaceBlur::doubleVision == 0.0f);
        assert(!std::memcmp(&manager.CurrentParameterData, &expected, sizeof(Data)));
        assert(manager.pBaseParameterData == normal && manager.pOverRideBaseParameterData == alternate);
        assert(!std::memcmp(&manager.WeatherParameterData[0], &base, sizeof(Data)));
        assert(!std::memcmp(&manager.WeatherParameterData[1], &overrideData, sizeof(Data)));
        assert(manager.bIsReady);
    };
    check(&base, &overrideData, overrideData);
    check(&base, &manager.CurrentParameterData, overrideData);
    check(&base, nullptr, base);
    check(nullptr, &overrideData, overrideData);
    check(nullptr, nullptr, DAT_011ff940);
    DAT_0120240c = 1.0f;
    assert(ImageSpaceEffectGetHit_IsActive());
    checkModifiers(manager);
    checkLighting(manager); // check untouched globals before the frame dispatch writes them
    checkDepth(manager);
    checkCellRouting();
    FnvMemory::SetContext(original);
}
