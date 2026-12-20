// Test the shipping draw and bound methods against a recording renderer.
// The triangle fixtures only supply storage and avoid NIF factory dependencies.
#include "NiTimeController.h"
#include "NiControllerTypes.h"
#include "NiUpdateData.h"
#include "NiObjectTypeChecks.h"
#include "NiShadeProperty.h"
#include "controller_type_checks.inl"
#include "BSResizableTriShape.h"
#include <cstring>

namespace MeshDispatch
{
struct TestTriangles : NiGeometry
{
    void RenderImmediate(NiRenderer*) override;
    void RenderWithRenderer(NiRenderer*) override;
};

struct TestResizable : TestTriangles
{
    unsigned int uiNumPrimitives = 19;
    NiBound LocalBound;
    void SetLocalBound(NiBound bound);
    void* GetBoundingVolume();
    void RenderImmediate(NiRenderer*) override;
    void RenderWithRenderer(NiRenderer*) override;
};

struct TestSegmented : TestTriangles
{
    using Segment = BSSegmentedTriShape::Segment;
    Segment* segments;
    unsigned int segmentCount;
    bool dirty, singleSegment;
    void FinalizeEntries();
    void RenderImmediate(NiRenderer*) override;
    void RenderWithRenderer(NiRenderer*) override;
};

static_assert(sizeof(TestSegmented) == sizeof(BSSegmentedTriShape));
static_assert(sizeof(TestResizable) == sizeof(BSResizableTriShape));
static_assert(offsetof(TestResizable, LocalBound) == offsetof(BSResizableTriShape, LocalBound));
static_assert(offsetof(NiRenderer, m_eFrameState) == 0x200 && offsetof(NiRenderer, m_bRenderTargetGroupActive) == 0x208);
static_assert(offsetof(NiTimeController, m_spNext) == 0x30 && offsetof(NiObjectNET, m_spControllers) == 0xc);

static float g_cellAnimationTime;
#include "mesh_dispatch_bodies.inl"

static NiRenderer* device;
static TestTriangles* active;
static TestSegmented* split;
static unsigned visits, immediate, other;

static void CheckPrepared()
{
    assert(device->m_pkCurrProp == &active->m_PropertyState);
    if (active == split)
    {
        assert(!split->dirty && split->segments[0].selected);
        assert(split->segments[0].runCount == 5 && !split->segments[1].selected);
    }
    else
    {
        auto* shape = static_cast<TestResizable*>(active);
        assert(shape->uiNumPrimitives == 19);
        assert(shape->LocalBound == shape->NiAVObject::GetBoundingVolume());
    }
}

struct Visit : ControllerFixture<>
{
    unsigned digit;
    NiTimeController* redirect = nullptr;
    void OnPreDisplay() override
    {
        CheckPrepared();
        visits = 10 * visits + digit;
        if (redirect)
            m_spNext = redirect;
    }
};

static void __fastcall First(NiRenderer* target, void*, TestTriangles* object)
{
    assert(device == target && object == active && visits == 13);
    CheckPrepared();
    ++immediate;
}
static void __fastcall Second(NiRenderer* target, void*, TestTriangles* object)
{
    assert(device == target && object == active && visits == 13);
    CheckPrepared();
    ++other;
}

// Supply controlled return values to the production scene search.
struct TaggedVisit final : Visit
{
    const NiRTTI* type;
    explicit TaggedVisit(const NiRTTI* descriptor) : type(descriptor) {}
    const NiRTTI* GetRTTI() const override { return type; }
};

static void CheckBookShade()
{
    static_assert(NiProperty::SHADE == 3 && offsetof(NiShadeProperty, iShaderPropertyType) == 0x1c);
    NiGeometry scene;
    assert(!BookLightingProperty(&scene));
    NiPointer<NiShadeProperty> prop(new NiShadeProperty);
    scene.AttachProperty(static_cast<NiObject*>(prop.m_pObject));
    const auto refs = prop->GetRefCount();
    const int values[] = {-1, 0, 7, 8, 9, 10, 11, 12, 13, 0x7fffffff};
    for (const int type : values)
    {
        prop->iShaderPropertyType = type;
        assert(BookLightingProperty(&scene) == (type >= 8 && type <= 12 ? prop.m_pObject : nullptr));
        assert(prop->GetRefCount() == refs);
    }
    std::puts("Win32 book shade: missing and ten signed shader types passed.");
}

static void CheckControllerTypes()
{
    using namespace NiControllerTypes;
    NiPointer<NiTimeController> time(new Visit);
    const NiRTTI* parent = time->GetRTTI();
    assert(parent && !std::strcmp(parent->m_pcName, "NiTimeController"));
    assert(parent->m_pkBaseRTTI == &NiObject::ms_RTTI);
    struct Entry { NiRTTI* type; const char* name; const NiRTTI* parent; };
    const Entry types[] = {
        { &Interp, "NiInterpController", parent },
        { &GeomMorpher, "NiGeomMorpherController", &Interp },
        { &MultiTargetTransform, "NiMultiTargetTransformController", &Interp },
        { &MultiTargetTread, "BSMultiTargetTreadTransfController", &Interp },
        { &SingleInterp, "NiSingleInterpController", &Interp },
        { &Transform, "NiTransformController", &SingleInterp },
        { &Force, "bhkForceController", parent },
    };
    assert(!NiObject_IsExactKindOf(&Force, nullptr));
    assert(!NiObject_DynamicCast(&Force, nullptr));
    NiGeometry scene;
    for (const auto& row : types)
    {
        assert(!std::strcmp(row.type->m_pcName, row.name) && row.type->m_pkBaseRTTI == row.parent);
        NiPointer<NiTimeController> item(new TaggedVisit(row.type));
        scene.SetControllers(item.m_pObject);
        assert(NiObject_IsExactKindOf(row.type, item.m_pObject));
        assert(!NiObject_IsExactKindOf(row.parent, item.m_pObject));
        assert(NiObject_DynamicCast(parent, item.m_pObject) == item.m_pObject);
        assert(scene.GetController(row.parent) == item.m_pObject);
        for (const auto& target : types)
        {
            const bool match = row.type == target.type || target.type == row.parent
                || (row.type == &Transform && target.type == &Interp);
            assert(NiObject_DynamicCast(target.type, item.m_pObject) == (match ? item.m_pObject : nullptr));
            assert(scene.GetController(target.type) == (match ? item.m_pObject : nullptr));
            assert(NiObject_IsExactKindOf(target.type, item.m_pObject) == (row.type == target.type));
        }
        scene.RemoveAllControllers();
        assert(item->GetRefCount() == 1);
    }
    std::puts("Win32 controller types: seven descriptors, 49 pairwise ancestry and exact checks passed.");
}

static void CheckMorphTraversal()
{
    using namespace NiControllerTypes;
    NiRTTI derived("DerivedMorph", &GeomMorpher);
    NiRTTI unrelated(GeomMorpher.m_pcName, &Interp);
    struct Recorder final : ControllerFixture<>
    {
        const NiRTTI* type;
        unsigned& trace;
        unsigned digit;
        Recorder(const NiRTTI* t, unsigned& order, unsigned value)
            : type(t), trace(order), digit(value) {}
        const NiRTTI* GetRTTI() const override { return type; }
        void Update(NiUpdateData& data) override
        {
            assert(data.fTime == g_cellAnimationTime && data.pad1 == 1 && !data.pad2);
            trace = trace * 10 + digit;
        }
    };
    unsigned trace = 0;
    NiPointer<NiNode> root(new NiNode(0)), branch(new NiNode(0));
    NiPointer<NiGeometry> leaf(new NiGeometry);
    NiPointer<NiTimeController> first(new Recorder(&derived, trace, 1));
    NiPointer<NiTimeController> second(new Recorder(&GeomMorpher, trace, 9));
    NiPointer<NiTimeController> wrong(new Recorder(&unrelated, trace, 8));
    NiPointer<NiTimeController> child(new Recorder(&GeomMorpher, trace, 2));
    root->ReplaceNthObject(3, branch.m_pObject);
    branch->AttachChildInAvailableSlot(leaf.m_pObject, true);
    branch->PrependController(wrong.m_pObject);
    assert(!HasMorpherController(nullptr) && !HasMorpherController(root.m_pObject));
    leaf->PrependController(child.m_pObject);
    assert(HasMorpherController(root.m_pObject));
    root->PrependController(second.m_pObject);
    root->PrependController(first.m_pObject);
    g_cellAnimationTime = 37.5f;
    UpdateControllersRecursive(nullptr);
    UpdateControllersRecursive(root.m_pObject);
    assert(trace == 12 && first->GetRefCount() == 2 && child->GetRefCount() == 2);
    std::puts("Win32 morph controller: sparse traversal, inherited first match, time and flags passed.");
}

static void CheckControllerLookup()
{
    auto& force = NiControllerTypes::Force;
    auto& base = *force.m_pkBaseRTTI;
    NiRTTI other(force.m_pcName, &base);
    NiRTTI derived("Derived", &force);
    NiPointer<NiNode> root(new NiNode(0)), branch(new NiNode(0));
    NiPointer<NiGeometry> leaf(new NiGeometry);
    NiPointer<NiTimeController> empty(new TaggedVisit(nullptr)), equalName(new TaggedVisit(&other));
    NiPointer<NiTimeController> first(new TaggedVisit(&derived)), second(new TaggedVisit(&force));
    NiPointer<NiTimeController> onLeaf(new TaggedVisit(&force));
    assert(!root->GetController(&force));
    root->ReplaceNthObject(3, branch.m_pObject);
    branch->AttachChildInAvailableSlot(static_cast<NiAVObject*>(leaf.m_pObject), true);
    root->PrependController(second.m_pObject);
    root->PrependController(first.m_pObject);
    root->PrependController(equalName.m_pObject);
    root->PrependController(empty.m_pObject);
    leaf->PrependController(onLeaf.m_pObject);
    assert(!root->GetController(nullptr));
    assert(root->GetController(&base) == equalName.m_pObject);
    assert(root->GetController(&other) == equalName.m_pObject);
    assert(root->GetController(&force) == first.m_pObject);
    assert(root->GetController(&derived) == first.m_pObject);
    assert(first->GetRefCount() == 2 && second->GetRefCount() == 2);
    bhkForceController_RemoveForce(nullptr);
    bhkForceController_RemoveForce(root.m_pObject);
    assert(!root->GetController(&derived) && first->GetRefCount() == 1);
    assert(root->GetController(&force) == second.m_pObject);
    assert(!leaf->m_spControllers && onLeaf->GetRefCount() == 1);
    bhkForceController_RemoveForce(root.m_pObject);
    assert(!root->GetController(&force) && second->GetRefCount() == 1);
    assert(root->GetController(&other) == equalName.m_pObject);
    assert(root->m_spControllers == empty.m_pObject);
    std::puts("Win32 controller search: type identity, ancestry, first match, sparse traversal and removal passed.");
}

static void CheckControllerChain()
{
    NiGeometry object;
    NiPointer<NiTimeController> head(new Visit), middle(new Visit), tail(new Visit), absent(new Visit);
    object.RemoveController(nullptr);
    object.RemoveController(absent.m_pObject);
    object.PrependController(nullptr);
    assert(!object.m_spControllers);
    object.PrependController(tail.m_pObject);
    object.PrependController(middle.m_pObject);
    object.PrependController(head.m_pObject);
    object.SetControllers(head.m_pObject);
    assert(object.m_spControllers == head.m_pObject && head->GetRefCount() == 2);
    assert(head->m_spNext.m_pObject == middle.m_pObject && middle->GetRefCount() == 2);
    assert(middle->m_spNext.m_pObject == tail.m_pObject && tail->GetRefCount() == 2);
    object.RemoveController(absent.m_pObject);
    object.RemoveController(nullptr);
    assert(absent->GetRefCount() == 1 && head->GetRefCount() == 2);
    {
        NiPointer<NiTimeController> saved(object.m_spControllers);
        object.RemoveAllControllers();
        assert(!object.m_spControllers && saved->GetRefCount() == 2);
        assert(saved->m_spNext.m_pObject == middle.m_pObject);
        object.SetControllers(saved.m_pObject);
        assert(head->GetRefCount() == 3);
    }
    assert(head->GetRefCount() == 2);
    object.RemoveController(middle.m_pObject);
    assert(middle->GetRefCount() == 1 && !middle->m_spNext.m_pObject);
    assert(head->m_spNext.m_pObject == tail.m_pObject && tail->GetRefCount() == 2);
    object.RemoveController(tail.m_pObject);
    assert(!head->m_spNext.m_pObject && tail->GetRefCount() == 1);
    object.PrependController(tail.m_pObject);
    object.RemoveController(tail.m_pObject);
    assert(!tail->m_spNext.m_pObject && tail->GetRefCount() == 1);
    assert(object.m_spControllers == head.m_pObject && head->GetRefCount() == 2);
    object.RemoveController(head.m_pObject);
    assert(!object.m_spControllers && head->GetRefCount() == 1);

    // Remove a link owned only by the list. Its successor must survive.
    const auto live = NiRefObject::ms_lObjectCount;
    auto* owned = new Visit;
    object.SetControllers(tail.m_pObject);
    object.PrependController(owned);
    object.PrependController(head.m_pObject);
    object.RemoveController(owned);
    assert(NiRefObject::ms_lObjectCount == live);
    assert(head->m_spNext.m_pObject == tail.m_pObject && tail->GetRefCount() == 2);
    object.RemoveController(head.m_pObject);
    assert(!head->m_spNext.m_pObject && object.m_spControllers == tail.m_pObject);
    object.RemoveAllControllers();
    object.RemoveAllControllers();
    assert(tail->GetRefCount() == 1 && !object.m_spControllers);
    std::puts("Win32 controller chains: save/restore, shared and sole ownership, removal and cleanup passed.");
}

static void Check()
{
    CheckControllerChain();
    CheckBookShade();
    CheckControllerTypes();
    CheckMorphTraversal();
    CheckControllerLookup();
    alignas(NiRenderer) unsigned char bytes[sizeof(NiRenderer)]{};
    device = reinterpret_cast<NiRenderer*>(bytes);
    void* slots[110]{};
    slots[107] = reinterpret_cast<void*>(First);
    slots[109] = reinterpret_cast<void*>(Second);
    void** vtable = slots;
    std::memcpy(bytes, &vtable, sizeof(vtable));
    TestSegmented::Segment data[] = {{0, 2, 1}, {2, 3, 1}};
    TestSegmented mesh;
    mesh.segments = data;
    mesh.segmentCount = 2;
    mesh.singleSegment = false;
    split = &mesh;
    TestResizable plain;
    plain.EnsureWorldBound();
    NiBound bound;
    bound.m_kCenter = NiPoint3(-3, 19, 0.5f);
    bound.m_fRadius = 7.75f;
    plain.SetLocalBound(bound);
    assert(plain.GetBoundingVolume() == &plain.LocalBound && plain.NiAVObject::GetBoundingVolume() == bound);

    NiPointer<Visit> one(new Visit), skip(new Visit), three(new Visit);
    one->digit = 1;
    skip->digit = 2;
    three->digit = 3;
    one->redirect = three.m_pObject;
    for (int kind = 0; kind < 2; ++kind)
    {
        active = kind ? static_cast<TestTriangles*>(&mesh) : static_cast<TestTriangles*>(&plain);
        active->PrependController(one.m_pObject);
        for (int state = -1; state <= 3; ++state)
            for (int target = 0; target < 2; ++target)
                for (int mode = 0; mode < 2; ++mode)
                {
                    visits = immediate = other = 0;
                    device->m_pkCurrProp = nullptr;
                    device->m_eFrameState = state;
                    device->m_bRenderTargetGroupActive = target != 0;
                    one->m_spNext = skip.m_pObject;
                    mesh.dirty = true;
                    data[0].runCount = 0;
                    plain.NiAVObject::GetBoundingVolume().m_fRadius = -1;
                    if (mode)
                        active->RenderWithRenderer(device);
                    else
                        active->RenderImmediate(device);
                    const bool draw = target && (state == 1 || state == 2);
                    assert(visits == 13 && immediate == (draw && !mode) && other == (draw && mode));
                    CheckPrepared();
                }
        active->RemoveAllControllers();
        one->m_spNext = static_cast<NiTimeController*>(nullptr);
        assert(skip->GetRefCount() == 1 && three->GetRefCount() == 1);
    }
    active = nullptr;
    split = nullptr;
    device = nullptr;
    std::puts("Win32 mesh dispatch: 40 cases, controller redirect, prepared bounds and segments, slots 107/109 passed.");
}
}
