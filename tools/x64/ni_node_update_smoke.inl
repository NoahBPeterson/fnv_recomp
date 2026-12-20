namespace {
void resetSphere(NiBound& sphere, float x, float radius)
{
    sphere.m_kCenter.x = x;
    sphere.m_kCenter.y = sphere.m_kCenter.z = 0.0f;
    sphere.m_fRadius = radius;
}

void checkSphereMerge()
{
    NiBound sphere, other;
    auto check = [&](float x, float radius) {
        assert(sphere.m_kCenter.x == x && sphere.m_fRadius == radius);
        assert(sphere.m_kCenter.y == 0 && sphere.m_kCenter.z == 0);
    };
    resetSphere(sphere, 1, 2);
    resetSphere(other, 2, 1);
    sphere.Merge(&other);
    check(1, 2);
    resetSphere(other, 0, 3);
    sphere.Merge(&other);
    check(0, 3);
    resetSphere(other, 8, 1);
    sphere.Merge(&other);
    check(3, 6);
    assert(other.m_kCenter.x == 8 && other.m_fRadius == 1);
    sphere.Merge(&sphere);
    check(3, 6);
    for (float distance : {5.0e-7f, 1.0e-6f, 2.0e-6f}) {
        resetSphere(sphere, 0, 0);
        resetSphere(other, distance, 0);
        sphere.Merge(&other);
        check(distance <= 1.0e-6f ? 0.0f : distance / 2, distance / 2);
    }
    resetSphere(sphere, 0, 2);
    resetSphere(other, 0, 2);
    other.m_kCenter.y = 6;
    other.m_kCenter.z = 8;
    sphere.Merge(&other);
    assert(sphere.m_kCenter.y == 3 && sphere.m_kCenter.z == 4 && sphere.m_fRadius == 7);
}

NiBound& testSphere(NiAVObject& object)
{
    assert(object.m_kWorldBound);
    return *reinterpret_cast<NiBound*>(object.m_kWorldBound);
}

struct BoundChild final : NiAVObject {
    ControllerTrace& trace;
    char id;
    bool append = false, disableMerge = false;
    BoundChild(ControllerTrace& t, char name, unsigned flags, float x, float radius)
        : trace(t), id(name)
    {
        EnsureWorldBound();
        resetSphere(testSphere(*this), x, radius);
        m_uFlags = flags;
    }
    void record(char kind, NiUpdateData& data, unsigned flags)
    {
        assert(&data == &trace.data && data.pad1 == trace.before.pad1 && flags == 0x81u);
        trace.events += kind;
        trace.events += id;
        if (disableMerge)
            m_pkParent->m_uFlags &= ~0x80000u;
        if (append) {
            append = false;
            m_pkParent->AddObjectAt(8, new BoundChild(trace, 'D', 2, 30, 1));
        }
    }
    void UpdateDownwardPass(NiUpdateData& data, unsigned flags) override { record('F', data, flags); }
    void UpdateSelectedDownwardPass(NiUpdateData& data, unsigned flags) override { record('S', data, flags); }
    void UpdateRigidDownwardPass(NiUpdateData& data, unsigned flags) override { record('R', data, flags); }
    void UpdateTransformAndBounds(NiUpdateData& data) override
    {
        assert(&data == &trace.data);
        trace.events += 'T';
        trace.events += id;
    }
};

// The PC loops reload the array after every callback. Growth can move it,
// and a removed or replaced child must not be visited by stale address.
struct SelectionChild final : NiAVObject {
    std::string& events;
    char id;
    bool expand = false;
    MaterialPurgeProbe* expected;
    SelectionChild(std::string& out, char c, MaterialPurgeProbe* probe)
        : events(out), id(c), expected(probe) {}
    void visit()
    {
        assert(GetRefCount() == 1);
        events += id;
        if (expand) {
            expand = false;
            m_pkParent->RemoveNthObject(2);
            m_pkParent->ReplaceNthObject(3, new SelectionChild(events, 'B', expected));
            m_pkParent->AddObjectAt(16, new SelectionChild(events, 'C', expected));
        }
    }
    void SetSelectiveUpdateFlags(bool& selected, bool transforms, bool& rigid) override
    {
        assert(!selected && !transforms && rigid);
        visit();
        selected = id == 'A';
        rigid = id != 'B';
    }
    void PurgeRendererData(NiRenderer* renderer) override
    {
        assert(reinterpret_cast<void*>(renderer) == expected && expected->calls == 1);
        visit();
    }
};

void checkNodeSelection()
{
    struct Transform final : ControllerFixture<> {
        bool IsTransformController() const override { return true; }
    };
    bool selected = false, rigid = false;
    {
        NiNode parent(1);
        auto* child = new NiNode(1);
        parent.AddObjectAt(0, child);
        parent.m_uFlags = 0x40080u;
        child->m_uFlags = 0;
        parent.SetSelectiveUpdateFlags(selected, false, rigid);
        assert(selected && rigid && parent.m_uFlags == 0x40096u && child->m_uFlags == 0x16u);
        auto* transform = new Transform;
        transform->IncRefCount();
        child->m_spControllers = transform;
        parent.m_uFlags = 0;
        parent.SetSelectiveUpdateFlags(selected, false, rigid);
        assert(selected && !rigid && parent.m_uFlags == 2u && child->m_uFlags == 0x16u);
    }
    for (bool purge : {false, true}) {
        std::string events;
        void* slots[62]{};
        slots[61] = reinterpret_cast<void*>(&MaterialPurgeProbe::record);
        MaterialPurgeProbe probe{slots};
        NiNode node(4);
        auto* a = new SelectionChild(events, 'A', &probe);
        a->expand = true;
        node.AddObjectAt(0, a);
        node.AddObjectAt(2, new SelectionChild(events, 'X', &probe));
        node.AddObjectAt(3, new SelectionChild(events, 'Y', &probe));
        if (purge) {
            auto* material = new NiMaterialProperty;
            AddPropertyLink(node, *material);
            node.PurgeRendererData(reinterpret_cast<NiRenderer*>(&probe));
            assert(probe.seen == material);
        } else {
            node.m_uFlags = 0x40000u;
            node.SetSelectiveUpdateFlags(selected, false, rigid);
            assert(selected && !rigid && node.m_uFlags == 0x40002u);
        }
        assert(events == "ABC");
    }
}

void checkNodeUpdates()
{
    checkNodeSelection();
    checkSphereMerge();
    const auto live = NiRefObject::ms_lObjectCount;
    {
        struct ProbeNode final : NiNode {
            ControllerTrace& trace;
            explicit ProbeNode(ControllerTrace& t) : NiNode(4), trace(t) {}
            void UpdateWorldData(NiUpdateData& data) override { trace.record('W', data); }
        };
        ControllerTrace trace;
        ProbeNode node(trace);
        auto* controller = new TracedTimeController(trace, 'P');
        controller->IncRefCount();
        node.m_spControllers = controller;
        node.m_uFlags = 0x8000fu;
        auto* a = new BoundChild(trace, 'A', 0, 0, 1);
        auto* b = new BoundChild(trace, 'B', 2, 4, 1);
        auto* c = new BoundChild(trace, 'C', 0x12, 10, 1);
        node.AddObjectAt(0, a);
        node.AddObjectAt(2, b);
        node.AddObjectAt(3, c);

        trace.begin(0, 0, 0);
        node.UpdateDownwardPass(trace.data, 0x80);
        trace.expect("WFAFBFC");
        auto& sphere = testSphere(node);
        assert(sphere.m_kCenter.x == 5 && sphere.m_fRadius == 6);
        resetSphere(sphere, 40, 3);
        trace.begin(0x5a, 0, 1);
        node.UpdateSelectedDownwardPass(trace.data, 0x80);
        trace.expect("PWSBRC");
        assert(sphere.m_kCenter.x == 5 && sphere.m_fRadius == 6);
        resetSphere(sphere, 40, 3);
        trace.begin(0x5a, 1, 1);
        node.UpdateSelectedDownwardPass(trace.data, 0x80);
        trace.expect("PSBRC");
        assert(sphere.m_kCenter.x == 40 && sphere.m_fRadius == 3);
        node.m_uFlags &= ~8u;
        trace.begin(0x5a, 1, 0);
        static_cast<NiAVObject&>(node).UpdateRigidDownwardPass(trace.data, 0x80);
        trace.expect("PWRBRC");
        assert(sphere.m_kCenter.x == 40 && sphere.m_fRadius == 3);

        trace.begin(0x5a, 1, 0);
        node.UpdateTransformAndBounds(trace.data);
        trace.expect("WTATBTC");
        assert(sphere.m_kCenter.x == 5 && sphere.m_fRadius == 6);
        // The second phase checks the parent's current mask after each visit.
        b->disableMerge = true;
        trace.begin(0, 0, 0);
        node.UpdateDownwardPass(trace.data, 0x80);
        trace.expect("WFAFBFC");
        assert(sphere.m_kCenter.x == 0 && sphere.m_fRadius == 1);
        b->disableMerge = false;
        node.m_uFlags |= 0x80000u;
        a->append = true;
        trace.begin(1, 0, 1);
        node.UpdateDownwardPass(trace.data, 0x80);
        trace.expect("PWFAFBFC");
        assert(node.GetNumChildren() == 9 && sphere.m_fRadius == 6);
        trace.begin(1, 0, 1);
        node.UpdateDownwardPass(trace.data, 0x80);
        trace.expect("PWFAFBFCFD");
        // 00a7f4bf and 00a7f4d1 round the fraction and product to
        // single precision. 30 - float(25 * float(30/50)) is one ULP below 15.
        const float mergedX = std::nextafter(15.0f, 0.0f);
        assert(sphere.m_kCenter.x == mergedX && sphere.m_fRadius == 16);
        resetSphere(sphere, 10, 9);
        node.UpdateWorldBound();
        assert(sphere.m_kCenter.x == mergedX && sphere.m_fRadius == 16);
    }
    {
        NiNode empty(1);
        empty.EnsureWorldBound();
        auto& sphere = testSphere(empty);
        resetSphere(sphere, 34, 7);
        empty.UpdateWorldBound();
        assert(sphere.m_fRadius == 7);
        NiUpdateData data;
        empty.UpdateTransformAndBounds(data);
        assert(sphere.m_kCenter.x == 34 && sphere.m_fRadius == 0);
        ControllerTrace trace;
        empty.AddObjectAt(0, new BoundChild(trace, 'A', 0, 3, -1));
        empty.UpdateWorldBound();
        assert(sphere.m_kCenter.x == 3 && sphere.m_fRadius == -1);
        NiNode fixed(0);
        fixed.m_uFlags = 0x82000u;
        assert(!fixed.m_kWorldBound);
        data.pad2 = 1;
        fixed.UpdateSelectedDownwardPass(data, 0);
        assert(fixed.m_kWorldBound);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}
}
