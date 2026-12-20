#include "NiCamera.h"
#include "NiUpdateData.h"

namespace {
static_assert(sizeof(NiCamera) == 0x114 && offsetof(NiCamera, m_aafWorldToCam) == 0x9c);
static_assert(offsetof(NiCamera, m_kViewFrustum) == 0xdc && offsetof(NiCamera, m_kPort) == 0x100);
static_assert(offsetof(NiCamera, m_fLODAdjust) == 0x110);

struct CameraRecordIO final : NiBinaryStream
{
    unsigned char bytes[320]{};
    unsigned limit = sizeof(bytes);

    CameraRecordIO()
    {
        m_pfnRead = [](NiBinaryStream* s, void* dst, unsigned n, unsigned*, unsigned) {
            auto& io = *static_cast<CameraRecordIO*>(s);
            const unsigned pos = io.GetPosition();
            assert(pos <= io.limit);
            if (n > io.limit - pos)
                n = io.limit - pos;
            std::memcpy(dst, io.bytes + pos, n);
            return n;
        };
        m_pfnWrite = [](NiBinaryStream* s, const void* src, unsigned n, unsigned*, unsigned) {
            auto& io = *static_cast<CameraRecordIO*>(s);
            const unsigned pos = io.GetPosition();
            assert(pos <= io.limit && n <= io.limit - pos);
            std::memcpy(io.bytes + pos, src, n);
            return n;
        };
    }

    // Independent PC fixture. Populate obsolete arrays on input so leaving
    // their link counts or IDs unread cannot pass the cursor checks.
    unsigned record(unsigned version, unsigned bs, bool ortho, bool legacyLinks)
    {
        unsigned pos = 0;
        auto put = [&](auto value) {
            assert(pos + sizeof(value) < sizeof(bytes));
            std::memcpy(bytes + pos, &value, sizeof(value));
            pos += sizeof(value);
        };
        if (version < 0x0a010072)
            put(0u); // Object group.
        put(version < 0x14010001 ? 0u : 0xffffffffu); // Inline name vs string table.
        put(0u); put(0xffffffffu); // Extras and controller.
        if (bs < 28)
            put(static_cast<unsigned short>(0xe));
        else
            put(0x8000eu);
        for (float f : {1.f, 2.f, 3.f, 1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f, 2.f})
            put(f); // Translation, rotation and scale.
        put(0u); put(0xffffffffu); // Properties and collision.
        if (version >= 0x0a000102)
            put(static_cast<unsigned short>(legacyLinks ? 0x1234 : 0));
        for (float f : {-2.f, 3.f, 5.f, -4.f, 0.25f, 64.f})
            put(f);
        if (version >= 0x0a000105)
            put(static_cast<unsigned char>(ortho));
        for (float f : {0.125f, 0.875f, 0.75f, 0.25f, 1.5f})
            put(f);
        put(0xffffffffu); // Obsolete scene link.
        const bool extra = version >= 0x0a000107 && version < 0x0a00010f;
        for (unsigned i = 0; i < (extra ? 3u : 2u); ++i) {
            put(legacyLinks ? 1u : 0u);
            if (legacyLinks)
                put(0xffffffffu);
        }
        bytes[pos] = 0x7d;
        return pos;
    }
};

void checkCameraStream()
{
    constexpr unsigned modern = 0x14020007;
    for (unsigned version : {0x0a000101u, 0x0a000102u, 0x0a000104u, 0x0a000105u,
                             0x0a000106u, 0x0a000107u, 0x0a00010eu, 0x0a00010fu, modern}) {
        const unsigned bs = version == modern ? 34 : 23;
        const bool ortho = version >= 0x0a000105 && version != 0x0a000106;
        const bool extra = version >= 0x0a000107 && version < 0x0a00010f;
        CameraRecordIO input;
        const unsigned size = input.record(version, bs, ortho, true);
        NiPointer<NiObject> object(NiCamera::CreateObject());
        auto& camera = *static_cast<NiCamera*>(object.m_pObject);
        auto& f = camera.m_kViewFrustum;
        f.m_bOrthographic = !ortho;
        NiStream load;
        load.m_uiNifFileVersion = version;
        load.m_BSStreamHeader.uiVersion = bs;
        load.m_pkIstr = &input;
        object->LoadBinary(load);
        load.m_pkIstr = nullptr;
        assert(input.GetPosition() == size);
        assert(f.m_fLeftBound == -2 && f.m_fRightBound == 3 && f.m_fTopBound == 5 &&
               f.m_fBottomBound == -4 && f.m_fNearPlane == 0.25f && f.m_fFarPlane == 64 &&
               f.m_bOrthographic == ortho);
        const auto& p = camera.m_kPort;
        assert(p.m_fMinimumU == 0.125f && p.m_fMaximumU == 0.875f &&
               p.m_fMinimumV == 0.75f && p.m_fMaximumV == 0.25f && camera.m_fLODAdjust == 1.5f);
        object->LinkObject(load);
        assert(load.m_uiLinkBlockIndex == (extra ? 5u : 4u) && load.m_uiLinkIndex == (extra ? 6u : 5u));

        CameraRecordIO output, expected;
        const unsigned savedSize = expected.record(modern, 34, ortho, false);
        NiStream save;
        save.m_BSStreamHeader.uiVersion = 34;
        save.m_pkOstr = &output;
        object->SaveBinary(save);
        save.m_pkOstr = nullptr;
        assert(savedSize == 135 && output.GetPosition() == savedSize);
        assert(!std::memcmp(output.bytes, expected.bytes, savedSize));
    }

    CameraRecordIO input;
    input.record(modern, 34, true, false);
    input.limit = 122; // Only three bytes of the LOD adjustment.
    NiStream load;
    load.m_uiNifFileVersion = modern;
    load.m_BSStreamHeader.uiVersion = 34;
    load.m_pkIstr = &input;
    NiPointer<NiObject> object(NiCamera::CreateObject());
    try {
        object->LoadBinary(load);
        std::abort();
    } catch (const std::runtime_error&) {
        assert(input.GetPosition() == input.limit);
    }
    load.m_pkIstr = nullptr;
}

void checkCameraViewer(NiObject& object)
{
    NiViewerStringsArray lines(0, 2);
    object.GetViewerStrings(&lines);
    assert(lines.m_usSize == 26 && lines.m_usESize == lines.m_usSize);
    unsigned index = 0;
    auto line = [&](const char* expected) { checkViewerText(lines.m_pBase[index++], expected); };
    char address[64];
    sprintf_s(address, "this = %p", static_cast<void*>(&object));
    line("--- NiObject ---");
    line(address);
    line("m_uiRefCount = 1");
    line("--- NiObjectNET ---");
    line("m_kName = NULL");
    line("--- NiAVObject ---");
    line("m_bAppCulled = false");
    line("m_localTranslate = (2,3,4)");
    line("m_localRotate = ((0,-1,0),(1,0,0),(0,0,1))");
    line("m_fLocalScale = 5");
    line("m_worldTranslate = (2,3,4)");
    line("m_worldRotate = ((0,-1,0),(1,0,0),(0,0,1))");
    line("m_worldScale = 5");
    line("WorldBound = (2, 3, 4) , 9.5");
    line("SelUpdate = true");
    line("SelUpdateTransforms = true");
    line("SelUpdateRigid = false");
    line("SelUpdatePropControllers = true");
    line("--- NiCamera ---");
    line("m_kViewFrustum = (N=2,F=10,L=-1,R=3,T=3,B=-1,O=1)");
    line("m_kPort = (L=0.125,R=0.875,T=0.75,B=0.25)");
    line("m_kWorldDir = (0,1,0)");
    line("m_kWorldUp = (-1,0,0)");
    line("m_kWorldRight = (0,0,1)");
    line("m_fMinNearPlaneDist = 0.25");
    line("m_fMaxFarNearRatio = 500");
    assert(index == lines.m_usSize);
}

void checkCameraAim()
{
    NiPointer<NiCamera> camera(new NiCamera);
    NiPoint3 target, up;
    target.x = target.y = target.z = 0;
    up.x = up.z = 0;
    up.y = 4;
    assert(!camera->SetLookAt(target, up)); // At the eye.
    target.y = 2;
    assert(!camera->SetLookAt(target, up)); // Parallel.
    target.y = 0;
    target.x = 2;
    assert(camera->SetLookAt(target, up));
    const auto& basis = camera->m_kWorld.m_Rotate.m_pEntry;
    for (unsigned row = 0; row < 3; ++row)
        for (unsigned col = 0; col < 3; ++col)
            assert(basis[row][col] == (row == col ? 1.f : 0.f));
    NiFrustum parameters{};
    parameters.Init(-2.f, 3.f, 4.f, -5.f, 6.f, 70.f, true);
    assert(parameters.ortho && parameters.left == -2.f && parameters.right == 3.f);
    assert(parameters.top == 4.f && parameters.bottom == -5.f);
    assert(parameters.nearPlane == 6.f && parameters.farPlane == 70.f);
    auto expected = parameters;
    expected.ortho = false;
    parameters.Init(false);
    assert(!std::memcmp(&parameters, &expected, sizeof(parameters)));

    NiFrustum clip = camera->GetViewFrustum();
    clip.nearPlane = 0.001f;
    clip.farPlane = 2;
    camera->UpdateViewFrustum(clip);
    assert(camera->GetViewFrustum().nearPlane == 0.1f);
    clip.farPlane = 20000;
    camera->UpdateViewFrustum(clip);
    assert(camera->GetViewFrustum().nearPlane == 2);
    camera->AdjustAspectRatio(2, 1);
    assert(camera->GetViewFrustum().top == 0.25f && camera->GetViewFrustum().bottom == -0.25f);
    camera->AdjustAspectRatio(4, 0);
    assert(camera->GetViewFrustum().left == -1 && camera->GetViewFrustum().right == 1);
}

void checkCameraFactory()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        TestContext context;
        const auto before = FnvNif::FindFactory("NiCamera");
        if (!before)
            assert(NiStream::RegisterObjectLoader("NiCamera", NiCamera::CreateObject) == 0);
        const auto create = FnvNif::FindFactory("NiCamera");
        assert(create == NiCamera::CreateObject);
        NiPointer<NiObject> object(create());
        if (!before)
            NiStream::UnregisterObjectLoader("NiCamera");
        assert(FnvNif::FindFactory("NiCamera") == before);
        assert(object.m_pObject && object->GetRTTI() == &NiCamera::ms_kRTTI);
        assert(!std::strcmp(NiCamera::ms_kRTTI.m_pcName, "NiCamera") &&
               NiCamera::ms_kRTTI.m_pkBaseRTTI == &FnvStartup::NiAVObjectRTTI);
        auto& camera = *static_cast<NiCamera*>(object.m_pObject);
        NiAVObject& av = camera;
        auto& f = camera.m_kViewFrustum;
        auto& p = camera.m_kPort;
        assert(f.m_fLeftBound == -0.5f && f.m_fRightBound == 0.5f &&
               f.m_fTopBound == 0.5f && f.m_fBottomBound == -0.5f &&
               f.m_fNearPlane == 1 && f.m_fFarPlane == 2 && !f.m_bOrthographic);
        assert(p.m_fMinimumU == 0 && p.m_fMaximumU == 1 && p.m_fMinimumV == 1 && p.m_fMaximumV == 0);
        assert(camera.m_fMinNearPlaneDist == 0.1f && camera.m_fMaxFarNearRatio == 10000 &&
               camera.m_fLODAdjust == 1);
        auto matrix = [](const NiCamera& c, const float (&expected)[4][4]) {
            for (unsigned row = 0; row < 4; ++row)
                for (unsigned col = 0; col < 4; ++col)
                    assert(c.m_aafWorldToCam[row][col] == expected[row][col]);
        };
        matrix(camera, {{0,0,2,0}, {0,2,0,0}, {2,0,0,-2}, {1,0,0,0}});
        const auto* original = av.m_kWorldBound;
        assert(original && !testSphere(av).m_fRadius);
        testSphere(av).m_fRadius = 9.5f;
        av.m_kLocal.m_Translate.x = 2;
        av.m_kLocal.m_Translate.y = 3;
        av.m_kLocal.m_Translate.z = 4;
        av.m_kLocal.m_fScale = 5;
        auto& r = av.m_kLocal.m_Rotate.m_pEntry;
        r[0][0] = r[1][1] = 0;
        r[0][1] = -1;
        r[1][0] = 1;
        f.m_fLeftBound = f.m_fBottomBound = -1;
        f.m_fTopBound = f.m_fRightBound = 3;
        f.m_fNearPlane = 2;
        f.m_fFarPlane = 10;
        p.m_fMinimumU = 0.125f;
        p.m_fMaximumU = 0.875f;
        p.m_fMinimumV = 0.75f;
        p.m_fMaximumV = 0.25f;
        camera.m_fMinNearPlaneDist = 0.25f;
        camera.m_fMaxFarNearRatio = 500;
        camera.m_fLODAdjust = 1.5f;

        // Asymmetric projection, non-unit scale. The PC basis comes from
        // rotation columns, not scaled rows. Both projections are dyadic.
        NiUpdateData update;
        av.UpdateWorldData(update);
        matrix(camera, {{0,-0.5f,0.5f,-0.5f}, {-0.5f,-0.5f,0,2.5f},
                        {0,1.25f,0,-6.25f}, {0,1,0,-3}});
        f.m_bOrthographic = true;
        av.UpdateWorldData(update);
        matrix(camera, {{0,0,0.5f,-1.5f}, {-0.5f,0,0,1.5f},
                        {0,0.125f,0,-0.625f}, {0,0,0,1}});
        av.UpdateWorldBound();
        assert(av.m_kWorldBound == original && testSphere(av).m_fRadius == 9.5f);
        checkCameraViewer(*object.m_pObject);

        // 0x00A70F60 copies the cached matrix and world translation, not
        // world rotation/scale. Deliberately leave the local transform newer.
        av.m_kLocal.m_Translate.x = -7;
        NiPointer<NiObject> clone(object->CreateSharedClone(context));
        assert(clone.m_pObject && clone.m_pObject != object.m_pObject &&
               clone->GetRTTI() == &NiCamera::ms_kRTTI);
        assert(object->CreateSharedClone(context) == clone.m_pObject && clone->GetRefCount() == 1);
        auto& copy = *static_cast<NiCamera*>(clone.m_pObject);
        assert(copy.m_kWorldBound && copy.m_kWorldBound != original);
        assert(copy.m_kLocal.m_Translate.x == -7 && copy.m_kLocal.m_fScale == 5);
        assert(copy.m_kWorld.m_Translate.x == 2 && copy.m_kWorld.m_Translate.y == 3 &&
               copy.m_kWorld.m_Translate.z == 4 && copy.m_kWorld.m_fScale == 1);
        for (unsigned row = 0; row < 3; ++row)
            for (unsigned col = 0; col < 3; ++col) {
                assert(copy.m_kLocal.m_Rotate.m_pEntry[row][col] == r[row][col]);
                assert(copy.m_kWorld.m_Rotate.m_pEntry[row][col] == (row == col ? 1.f : 0.f));
            }
        matrix(copy, camera.m_aafWorldToCam);
        const auto& view = copy.m_kViewFrustum;
        assert(view.m_fLeftBound == -1 && view.m_fRightBound == 3 && view.m_fTopBound == 3 &&
               view.m_fBottomBound == -1 && view.m_fNearPlane == 2 && view.m_fFarPlane == 10);
        assert(copy.m_kPort.m_fMinimumU == 0.125f && copy.m_kPort.m_fMaximumU == 0.875f &&
               copy.m_kPort.m_fMinimumV == 0.75f && copy.m_kPort.m_fMaximumV == 0.25f);
        assert(copy.m_fMinNearPlaneDist == 0.25f && copy.m_fMaxFarNearRatio == 500 &&
               view.m_bOrthographic && copy.m_fLODAdjust == 1.5f);
        // The PC equality predicate omits orthographic mode and clip limits.
        copy.m_kViewFrustum.m_bOrthographic = false;
        copy.m_fMinNearPlaneDist = 1;
        copy.m_fMaxFarNearRatio = 100;
        assert(object->IsEqual(clone.m_pObject));
        copy.m_fLODAdjust = 3;
        assert(!object->IsEqual(clone.m_pObject));

        av.SetObjectBound(nullptr);
        assert(!av.m_kWorldBound);
        av.UpdateWorldBound();
        const auto& bound = testSphere(av);
        assert(bound.m_kCenter.x == 2 && bound.m_kCenter.y == 3 &&
               bound.m_kCenter.z == 4 && bound.m_fRadius == 0);
    }
    checkCameraAim();
    checkCameraStream();
    assert(NiRefObject::ms_lObjectCount == live);
}
} // namespace
