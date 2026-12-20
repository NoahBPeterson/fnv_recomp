// Exercise the native Win32 controller RTTI chain and viewer text, without rendering.
#ifdef NDEBUG
#error The controller viewer checks require assertions
#endif
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#define FNV_TEST_CONTROLLER_VIEWERS
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "NiTPrimitiveArray.h"
#include "NiLookAtController.h"
#include "NiPathController.h"
#include "NiUVController.h"
#include "NiFloatController.h"
#include "NiRollController.h"
#include "fnv_native_allocator.h"
#include "fnv_native_binary_stream.inl"
#include "archive_nif_test_stream.inl"
#include "ni_controller_fixture.inl"

extern NiRTTI DAT_011f49e4; // NiTimeController, defined by fnv_native_scene_stream.cpp
int __cdecl NiSprintf(char*, unsigned, const char*, ...);
#include "controller_viewer_bodies.inl"

// Only lifetimes are local. The getters, descriptors, formatters and
// GetViewerStrings implementations come from the Win32 sources.
NiLookAtController::NiLookAtController() = default;
NiLookAtController::~NiLookAtController() = default;
NiPathController::NiPathController() = default;
NiPathController::~NiPathController() = default;
NiUVController::~NiUVController() = default;
NiFloatController::~NiFloatController() = default;
NiRollController::NiRollController() = default;
NiRollController::~NiRollController() = default;

#define UNTESTED(method) method { std::abort(); }
UNTESTED(NiFile* NiFile::GetFile(const char*, OpenMode, unsigned))
#define UNUSED_STREAM(T) \
    UNTESTED(void T::LoadBinary(NiStream&)) \
    UNTESTED(void T::LinkObject(NiStream&)) \
    UNTESTED(bool T::RegisterStreamables(NiStream&)) \
    UNTESTED(void T::SaveBinary(NiStream&)) \
    UNTESTED(bool T::IsEqual(NiObject*) const)
#define UNUSED_ANIMATION(T) \
    UNUSED_STREAM(T) \
    UNTESTED(NiObject* T::MakeClone(CloningProcess&)) \
    UNTESTED(void T::Update(NiUpdateData&))
UNUSED_ANIMATION(NiLookAtController)
UNUSED_ANIMATION(NiPathController)
UNUSED_ANIMATION(NiUVController)
UNUSED_ANIMATION(NiRollController)
UNUSED_STREAM(NiFloatController)
UNTESTED(void NiLookAtController::ProcessClone(CloningProcess&))
UNTESTED(void NiPathController::ProcessClone(CloningProcess&))
UNTESTED(void NiFloatController::ProcessClone(CloningProcess&))
UNTESTED(void NiUVController::SetTarget(NiObjectNET*))
UNTESTED(void NiUVController::OnPreDisplay())
#undef UNUSED_STREAM
#undef UNUSED_ANIMATION
#undef UNTESTED

namespace {
void checkViewer(NiTimeController& controller, const char* title)
{
    NiObject& object = controller;
    NiObjectNET target;
    controller.m_fFrequency = 1.25f;
    controller.m_fPhase = -2.5f;
    controller.m_fLoKeyTime = -8;
    controller.m_fHiKeyTime = 12;
    controller.m_fStartTime = 0.5f;
    controller.m_fLastTime = 3.75f;
    const char* cycles[] = {
        "cycle type = LOOP", "cycle type = REVERSE", "cycle type = CLAMP", "cycle type = UNKNOWN",
    };
    for (unsigned flags = 0; flags < 32; ++flags) {
        controller.m_uiObjectFlags = static_cast<unsigned short>(flags | 0xa5e0);
        controller.m_pkTarget = flags & 1 ? &target : nullptr;
        char address[48];
        sprintf_s(address, "m_pkTarget = %p", static_cast<void*>(controller.m_pkTarget));
        const char* expected[] = {
            "--- NiTimeController ---",
            "m_fFrequency = 1.25", "m_fPhase = -2.5", "m_fLoKeyTime = -8", "m_fHiKeyTime = 12",
            "m_fStartTime = 0.5", "m_fLastTime = 3.75", address,
            flags & 1 ? "anim type = APP_INIT" : "anim type = APP_TIME",
            cycles[(flags >> 1) & 3],
            flags & 8 ? "Active = true" : "Active = false",
            flags & 16 ? "Play Backwards = true" : "Play Backwards = false", title,
        };
        NiViewerStringsArray lines(0, 2);
        object.GetViewerStrings(&lines);
        assert(lines.m_usSize == (title ? 13 : 12) && lines.m_usESize == lines.m_usSize);
        for (unsigned i = 0; i < lines.m_usSize; ++i) {
            auto* text = lines.m_pBase[i];
            assert(text && !std::strcmp(text, expected[i]));
            assert(FnvMemory::Size(text) > std::strlen(text));
            _NiFree_00aa10f0(const_cast<char*>(text));
        }
        assert(controller.m_uiObjectFlags == (flags | 0xa5e0));
    }
    controller.m_pkTarget = nullptr;
}

void checkControllers()
{
    NiTimeController base;
    NiLookAtController look;
    NiPathController path;
    NiUVController uv;
    NiFloatController scalar;
    NiRollController roll;
    const struct {
        NiTimeController* object;
        const NiRTTI *type, *parent;
        const char *name, *title;
    } cases[] = {
        {&base, &DAT_011f49e4, &NiObject::ms_RTTI, "NiTimeController", nullptr},
        {&look, &NiLookAtController::ms_RTTI, &DAT_011f49e4, "NiLookAtController", "--- NiLookAtController ---"},
        {&path, &NiPathController::ms_RTTI, &DAT_011f49e4, "NiPathController", "--- NiPathController ---"},
        {&uv, &NiUVController::ms_RTTI, &DAT_011f49e4, "NiUVController", "--- NiUVController ---"},
        {&scalar, &NiFloatController::ms_RTTI, &DAT_011f49e4, "NiFloatController", "--- NiFloatController ---"},
        // A48790 calls the time viewer directly, despite the RTTI parent being Float.
        {&roll, &NiRollController::ms_RTTI, &NiFloatController::ms_RTTI, "NiRollController", "--- NiRollController ---"},
    };
    for (const auto& item : cases) {
        auto* type = item.object->GetRTTI();
        assert(type == item.type && type->m_pkBaseRTTI == item.parent);
        assert(!std::strcmp(type->m_pcName, item.name));
        assert(item.object->GetStreamableRTTI() == type);
        assert(item.object->IsKindOfType(&NiObject::ms_RTTI));
        for (const auto& other : cases) {
            const bool matches = other.type == item.type || other.type == item.parent || other.type == &DAT_011f49e4;
            assert(item.object->DynamicCast(other.type) == (matches ? item.object : nullptr));
        }
        checkViewer(*item.object, item.title);
    }
}
}

int main()
{
    const auto before = NiRefObject::ms_lObjectCount;
    checkControllers();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 controller viewers: 6 RTTI chains, 192 flag cases, bounded cycle text and exact titles passed");
}
