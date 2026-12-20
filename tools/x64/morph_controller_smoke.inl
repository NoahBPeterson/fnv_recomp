// Exercise the compiled Gamebryo controller. The separate background task
// pool is not initialized here: any attempted asynchronous use must fail.
bool __cdecl NiParallelUpdateTaskManager_IsActive() { std::abort(); }
unsigned char* __cdecl NiParallelUpdateTaskManager_Get() { std::abort(); }
NiGeomMorpherUpdateTask* __cdecl PopMorpherUpdateTask() { std::abort(); }
void __fastcall SetMorpherRefObjects(NiGeomMorpherUpdateTask*, void*, NiRefObject*, NiRefObject*) { std::abort(); }

namespace {
using Morpher = NiGeomMorpherController;
static_assert(sizeof(Morpher) == 0x44 && sizeof(Morpher::InterpItem) == 8);
static_assert(sizeof(NiMorphData) == 0x18 && sizeof(NiMorphData::MorphTarget) == 16);
static_assert(offsetof(NiMorphData::MorphTarget, m_spLegacyInterpolator) == 12);
static_assert(offsetof(Morpher, m_pkInterpItems) == 0x3c && offsetof(Morpher, m_bNeedPreDisplay) == 0x40);
static_assert(offsetof(NiUpdateData, pad2) == 5 && offsetof(NiUpdateData, pad4) == 7);

void CheckMorphRecord(unsigned version)
{
    const bool keys = version < 0x0a010068;
    const bool embedded = version >= 0x14010003;
    const bool group = version >= 0x05000006 && version < 0x0a010072;
    const bool table = version >= 0x14010001;
    NiPointer<NiObject> data(NiMorphData::CreateObject());
    NiPointer<NiObject> owner(Morpher::CreateObject());
    NiPointer<NiInterpolator> direct(new NiFloatInterpolator(nullptr));
    auto& morph = *static_cast<NiMorphData*>(data.m_pObject);
    auto& controller = *static_cast<Morpher*>(owner.m_pObject);
    NiInterpController& api = controller;
    NiStream stream;
    stream.m_uiNifFileVersion = version;
    SplineTransfer targets, record;
    const auto field = [&](auto v) { targets.Append(&v, sizeof(v)); };
    if (group)
        field(~0u);
    field(2u);
    field(1u);
    field(static_cast<unsigned char>(version == 0x14010000 ? 2 : 1));
    for (unsigned i = 0; i < 2; ++i) {
        const char* name = i ? "Lift" : "Base";
        if (keys) {
            // Even the empty first track has a key type.
            field(i * 2u);
            field(1u);
            if (i) {
                field(0.f); field(.5f);
                field(2.f); field(.5f);
            }
        } else {
            if (table) {
                assert(stream.RegisterFixedString(NiFixedString(name)));
                field(i);
            } else {
                field(4u);
                targets.Append(name, 4);
            }
            if (!embedded)
                field(i ? .5f : .75f);
        }
        field(i ? 4.f : 1.f);
        field(i ? -6.f : 2.f);
        field(i ? 8.f : 3.f);
    }
    stream.m_pkIstr = &targets;
    data->LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(targets.GetPosition() == targets.used);
    assert(morph.m_uiNumTargets == 2 && morph.m_uiNumVertsPerTarget == 1);
    assert(morph.m_bRelativeTargets == (version != 0x14010000));
    assert(morph.GetTarget(1)->m_aTargetVerts[0].y == -6.f);
    assert(targets.lengths[targets.calls - 1] == (keys ? 4u : 12u));
    assert(targets.widths[targets.calls - 1] == 4);
    assert(stream.RegisterSaveObject(data.m_pObject));
    if (!keys)
        assert(stream.RegisterSaveObject(direct.m_pObject));
    const auto put = [&](auto v) { record.Append(&v, sizeof(v)); };
    if (group)
        put(~0u);
    put(~0u);
    put(static_cast<unsigned short>(0x4c));
    put(2.f); put(.5f); put(0.f); put(3.f);
    put(~0u);
    if (!keys && version < 0x0a01006d)
        put(static_cast<unsigned char>(0));
    if (version >= 0x0a000102)
        put(static_cast<unsigned short>(3));
    put(0u);
    put(static_cast<unsigned char>(1));
    if (!keys) {
        put(2u);
        put(~0u);
        if (embedded)
            put(.75f);
        put(1u);
        if (embedded)
            put(.5f);
    }
    stream.m_pkIstr = &record;
    owner->LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(record.GetPosition() == record.used);
    assert((controller.m_pkInterpItems != nullptr) == embedded);
    assert(!controller.m_spMorphData.m_pObject);
    owner->LinkObject(stream);
    assert(controller.m_spMorphData.m_pObject == &morph && controller.m_bAlwaysUpdate);
    assert(api.GetTargetCount() == 2 && !api.GetInterpolator(0));
    assert(!std::strcmp(api.GetTargetName(1), keys ? "MT 1" : "Lift"));
    assert(api.GetTargetIndex(keys ? "mt 1" : "lift") == 1);
    assert(api.GetTargetIndex(morph.GetTarget(0)->m_kName) == 0);
    assert(api.GetTargetIndex("Absent") == 0xffff);
    assert(api.GetInterpolator(1) && api.GetInterpolator(1) ==
        (keys ? morph.GetTarget(1)->m_spLegacyInterpolator.m_pObject : direct.m_pObject));
    assert(controller.m_pkInterpItems[1].m_fWeight == (keys ? 0.f : .5f));
    if (embedded) {
        const auto roundTrip = [&](NiObject* obj, const SplineTransfer& input) {
            SplineTransfer output;
            stream.m_pkOstr = &output;
            obj->SaveBinary(stream);
            stream.m_pkOstr = nullptr;
            assert(output.used == input.used && !std::memcmp(input.bytes, output.bytes, input.used));
        };
        roundTrip(&morph, targets);
        roundTrip(&controller, record);
        const auto references = morph.GetRefCount();
        {
            TestContext cloning;
            NiPointer<NiObject> copy(controller.MakeClone(cloning));
            auto* clone = static_cast<Morpher*>(copy.m_pObject);
            assert(clone->m_spMorphData.m_pObject == &morph && morph.GetRefCount() == references + 1);
            assert(clone->m_pkInterpItems != controller.m_pkInterpItems);
            assert(clone->m_pkInterpItems[1].m_fWeight == .5f && clone->m_uFlags == controller.m_uFlags);
            assert(clone->GetInterpolator(1) && clone->GetInterpolator(1) != direct.m_pObject);
            controller.ProcessClone(cloning);
        }
        assert(morph.GetRefCount() == references);

        auto* mesh = new NiTriShapeData;
        NiGeometry geometry(mesh);
        mesh->m_usVertices = 1;
        api.SetTarget(&geometry);
        assert(controller.m_bBoundCalculated && geometry.GetControllers() == &controller);
        assert(controller.GetVertexData() && mesh->m_kBound.m_fRadius > 0.f);
        NiUpdateData update(2.f);
        update.pad2 = 1;
        update.pad4 = 0;
        api.Update(update);
        assert(update.pad4 == 1 && !controller.m_bNeedPreDisplay);
        update.pad2 = 0;
        controller.m_uiObjectFlags |= NiTimeController::MANAGERCONTROLLED_MASK;
        api.Update(update);
        assert(controller.m_fScaledTime == -FLT_MAX && controller.m_bNeedPreDisplay);
        // Direct has no data or pose. Its failed update must leave .5 intact.
        assert(controller.m_pkInterpItems[1].m_fWeight == .5f);
        auto& point = mesh->m_pkVertex[0];
        assert(point.x == 3.f && point.y == -1.f && point.z == 7.f);
        mesh->m_usDirtyFlags = 0;
        api.OnPreDisplay();
        assert(!controller.m_bNeedPreDisplay && (mesh->m_usDirtyFlags & 1));
        controller.m_bIgnoreBaseTarget = true;
        api.SetInterpolator(nullptr, 1);
        for (float weight : {.00099f, .001f, -.00099f, -.001f}) {
            point.x = point.y = point.z = 0.f;
            mesh->m_usDirtyFlags = 0;
            controller.m_pkInterpItems[1].m_fWeight = weight;
            controller.UpdateMorphWeights(0.f);
            const bool contributes = std::fabs(weight) >= .001f;
            assert(point.y == (contributes ? -6.f * weight : 0.f));
            assert(bool(mesh->m_usDirtyFlags & 1) == contributes);
        }
        NiObjectNET nonGeometry;
        api.SetTarget(&nonGeometry);
        assert(!controller.m_pkTarget && !geometry.GetControllers());
    }
}

void CheckMorphController()
{
    NiPointer<NiObject> data(NiMorphData::CreateObject());
    NiPointer<NiObject> item(Morpher::CreateObject());
    assert(item->GetRTTI() == &NiControllerTypes::GeomMorpher && data->GetRTTI() == &NiMorphData::ms_RTTI);
    auto& controller = *static_cast<Morpher*>(item.m_pObject);
    assert(!controller.GetVertexData());
    controller.AdvanceControllerTime();
    assert(controller.m_fLoKeyTime == FLT_MAX && controller.m_fHiKeyTime == -FLT_MAX);
    auto* mesh = new NiTriShapeData;
    NiGeometry geometry(mesh);
    assert(geometry.m_spModelData.m_pObject == mesh);
    const auto saved = FnvKeys::registry;
    FnvKeys::RegisterTrack(Key::LINKEY);
    for (unsigned version : {0x0401000cu, 0x0a010067u, 0x0a010068u, 0x14010000u,
                             0x14010001u, 0x14010003u, 0x14020007u})
        CheckMorphRecord(version);
    FnvKeys::registry = saved;
    std::puts("Win32 morph animation: seven versioned data and controller records passed");
}
}
