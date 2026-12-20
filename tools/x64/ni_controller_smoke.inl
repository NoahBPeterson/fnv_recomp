#include "ni_controller_fixture.inl"
#include "NiAVObjectPropertyLink.h"
#include "NiMaterialProperty.h"

// Only the property type and its lifetime are used by the renderer callback.
NiMaterialProperty::NiMaterialProperty() = default;
void NiMaterialProperty::LoadBinary(NiStream&) { std::abort(); }

bool __fastcall HasAVTransformController(const NiAVObject* object);

namespace {
static_assert(offsetof(NiObjectNET, m_spControllers) == 0xc);
static_assert(offsetof(NiTimeController, m_spNext) == 0x30);
static_assert(offsetof(NiUpdateData, pad1) == 4 && offsetof(NiUpdateData, pad2) == 5);

struct ControllerTrace {
    NiUpdateData data, before;
    char expectedGate;
    std::string events;

    void begin(char gate, char skipWorld, char duringControllers)
    {
        data.fTime = 3.5f;
        data.pad1 = gate;
        data.pad2 = skipWorld;
        data.pad3 = 0x27;
        data.pad8 = 0x51;
        before = data;
        expectedGate = duringControllers;
        events.clear();
    }
    void record(char event, NiUpdateData& current)
    {
        assert(&current == &data);
        assert(current.pad1 == (event == 'W' ? before.pad1 : expectedGate));
        events += event;
    }
    void expect(const char* order) const
    {
        assert(events == order);
        assert(!std::memcmp(&before, &data, sizeof(data)));
    }
};

struct TracedTimeController final : ControllerFixture<> {
    ControllerTrace& trace;
    char event;
    bool unlinkNext = false;
    TracedTimeController(ControllerTrace& t, char id) : trace(t), event(id) {}
    void Update(NiUpdateData& data) override
    {
        trace.record(event, data);
        if (unlinkNext)
            m_spNext = nullptr;
    }
};

struct TracedProperty final : NiProperty {
    enum NiProperty::Type GetType() const override { return SHADE; }
    ControllerTrace& trace;
    NiTListItem<NiPointer<NiProperty>>* cut = nullptr;
    explicit TracedProperty(ControllerTrace& t) : trace(t) {}
    void Update(NiUpdateData& data) override
    {
        assert(m_spControllers);
        trace.record('P', data);
        if (cut)
            cut->m_pkNext = nullptr;
        NiProperty::Update(data);
    }
};

struct ControllerScene final : NiAVObject {
    ControllerTrace& trace;
    explicit ControllerScene(ControllerTrace& t) : trace(t) {}
    void UpdateWorldData(NiUpdateData& data) override
    {
        trace.record('W', data);
        NiAVObject::UpdateWorldData(data);
    }
    void UpdateWorldBound() override
    {
        trace.events += 'B';
        NiAVObject::UpdateWorldBound();
    }
    // The selected slot must not redispatch through a derived rigid slot.
    void UpdateRigidDownwardPass(NiUpdateData&, unsigned) override { std::abort(); }
};

struct MaterialPurgeProbe {
    void** table;
    NiMaterialProperty* seen = nullptr;
    unsigned calls = 0;
    static void __fastcall record(NiRenderer* self, void*, NiMaterialProperty* property)
    {
        auto* probe = reinterpret_cast<MaterialPurgeProbe*>(self);
        ++probe->calls;
        probe->seen = property;
    }
};

void checkSelectiveFlags()
{
    struct TrackingController final : ControllerFixture<> {
        mutable unsigned queries = 0;
        bool transform = false;
        bool IsTransformController() const override { ++queries; return transform; }
    };
    ControllerTrace trace;
    ControllerScene scene(trace);
    auto check = [&](unsigned before, bool requested, unsigned after, bool expectedRigid) {
        scene.m_uFlags = before;
        bool rigid = !expectedRigid, selected = !(after & 2);
        scene.SetSelectiveUpdateFlags(selected, requested, rigid);
        assert(selected == !!(after & 2) && rigid == expectedRigid);
        assert(scene.m_uFlags == after);
    };
    check(0x4000fu, false, 0x40011u, true);
    check(0x80000u, true, 0x80016u, true);
    check(0x80u, false, 0x96u, false);
    assert(!HasAVTransformController(&scene));

    void* slots[62]{};
    slots[61] = reinterpret_cast<void*>(&MaterialPurgeProbe::record);
    MaterialPurgeProbe probe{slots};
    auto* renderer = reinterpret_cast<NiRenderer*>(&probe);
    scene.PurgeRendererData(renderer);
    assert(probe.calls == 0);
    auto* a = new NiMaterialProperty;
    auto* b = new NiMaterialProperty;
    AddPropertyLink(scene, *a);
    AddPropertyLink(scene, *b);
    AddPropertyLink(scene, *new TracedProperty(trace));
    const auto refs = b->GetRefCount();
    scene.PurgeRendererData(renderer);
    assert(probe.calls == 1 && probe.seen == b && b->GetRefCount() == refs);

    auto* head = new TrackingController;
    head->IncRefCount();
    scene.m_spControllers = head;
    auto* tail = new TrackingController;
    head->m_spNext = tail;
    check(0, false, 0x12u, true);
    assert(head->queries == 1 && tail->queries == 1);
    tail->transform = true;
    check(0, false, 0x16u, false);
    assert(head->queries == 2 && tail->queries == 2);
    head->transform = true;
    assert(HasAVTransformController(&scene));
    assert(head->queries == 3 && tail->queries == 2);
    auto* materialController = new ControllerFixture<>;
    materialController->IncRefCount();
    a->m_spControllers = materialController;
    assert(!materialController->IsTransformController());
    check(0, false, 0x1eu, false);
    assert(head->queries == 4 && tail->queries == 2);
}

void checkSceneControllers()
{
    checkSelectiveFlags();
    constexpr unsigned cached = 0x40000u;
    const auto live = NiRefObject::ms_lObjectCount;
    {
        ControllerTrace trace;
        ControllerScene scene(trace);
        auto install = [&](NiObjectNET& owner, char id) {
            auto* head = new TracedTimeController(trace, id);
            head->IncRefCount(); // NiObjectNET releases this reference.
            owner.m_spControllers = head;
            return head;
        };
        auto* own = install(scene, 'D');
        NiPointer<NiTimeController> tail(new TracedTimeController(trace, 'E'));
        own->m_spNext = tail;

        scene.m_uFlags = 0x8000eu | cached;
        scene.UpdatePropertiesDownwardPass(nullptr);
        assert(scene.m_uFlags == 0x8000eu);
        auto* last = new TracedProperty(trace);
        AddPropertyLink(scene, *last);
        AddPropertyLink(scene, *new TracedProperty(trace)); // No controllers.
        AddPropertyLink(scene, *new TracedProperty(trace));
        scene.m_kPropertyList.m_pkHead->m_element = nullptr; // Null list element.
        scene.UpdatePropertiesDownwardPass(nullptr);
        assert(!(scene.m_uFlags & cached));
        install(*last, 'C');

        // A nonempty chain alone cannot enable the cached property pass.
        trace.begin(0, 0, 0);
        scene.UpdateControllers(trace.data);
        trace.expect("DE");
        scene.UpdatePropertiesDownwardPass(nullptr);
        assert(scene.m_uFlags == (0x8000eu | cached));
        auto* first = new TracedProperty(trace);
        AddPropertyLink(scene, *first);
        auto* start = install(*first, 'A');
        NiPointer<NiTimeController> second(new TracedTimeController(trace, 'B'));
        start->m_spNext = second;
        trace.begin(1, 0, 1);
        scene.UpdateTimeControllers(trace.data, false);
        trace.expect("DE");
        trace.begin(0, 0, 0);
        scene.UpdateControllers(trace.data);
        trace.expect("PABPCDE");

        // The property cursor is saved before its callback, but both
        // controller chains advance using the link left after the callback.
        first->cut = scene.m_kPropertyList.m_pkHead;
        auto* resume = first->cut->m_pkNext;
        start->unlinkNext = own->unlinkNext = true;
        trace.begin(1, 0, 1);
        scene.UpdateControllers(trace.data);
        first->cut->m_pkNext = resume;
        first->cut = nullptr;
        trace.expect("PAPCD");
        assert(second->GetRefCount() == 1 && tail->GetRefCount() == 1);

        trace.begin(0, 0, 0);
        scene.UpdateDownwardPass(trace.data, 0);
        trace.expect("WB");
        trace.begin(1, 1, 1);
        scene.UpdateDownwardPass(trace.data, 0);
        trace.expect("PAPCDWB");

        // The selected/rigid paths temporarily replace byte four with bit 3.
        // Bit 2 and byte five control the world step independently.
        scene.m_uFlags = cached | 4;
        trace.begin(0x5a, 0, 0);
        scene.UpdateSelectedDownwardPass(trace.data, 0);
        trace.expect("PAPCDWB");
        scene.m_uFlags |= 8;
        trace.begin(0, 1, 1);
        scene.NiAVObject::UpdateRigidDownwardPass(trace.data, 0);
        trace.expect("PAPCD");
        trace.begin(0, 1, 0);
        scene.UpdateTransformAndBounds(trace.data);
        trace.expect("WB");
        scene.m_uFlags &= ~4u;
        trace.begin(0, 0, 1);
        scene.UpdateSelectedDownwardPass(trace.data, 0);
        trace.expect("PAPCD");
        trace.begin(0, 0, 0);
        scene.UpdateTransformAndBounds(trace.data);
        trace.expect("");
    }
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 controllers: property cache, chain order, link changes, update gates and cleanup passed");
}
}
