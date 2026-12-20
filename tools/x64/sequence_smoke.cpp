// Win32 NiSequence, using in-memory payloads and a temporary two-root KF.
#if !defined(_M_IX86) || defined(NDEBUG)
#error The sequence test requires Win32 with assertions enabled
#endif
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include "NiRTTI.h"
#include "NiControllerTypes.h"
#include "NiSceneTypes.h"
#include "NiSequenceStreamHelper.h"
#include "NiStringExtraData.h"
#include "ni_target_fixture.inl"
#include "NiTransformController.h"
#include "NiTextKeyExtraData.h"
#include "NiSequence.h"
#include "fnv_native_allocator.h"
#include "fnv_native_binary_stream.inl"
#include "fnv_native_nistream.h"
#include "archive_nif_test_stream.inl"
#include "MemoryManagerGlobals.h"
#include "fnv_native_file_streams.inl"
#include "sequence_targets.inl"

#include "sequence_kf.inl"

// Only empty controller targets use local lifetimes. Text keys and the
// sequence use production constructors, virtual methods and destructors.
NiTransformController::NiTransformController() = default;
NiTransformController::~NiTransformController() = default;
#define UNUSED_LINKS(T) \
    UNTESTED(void T::LoadBinary(NiStream&)) \
    UNTESTED(void T::LinkObject(NiStream&))
UNUSED_LINKS(NiTimeController)
UNUSED_LINKS(NiInterpController)
UNUSED_LINKS(NiSingleInterpController)
UNUSED_LINKS(NiTransformController)
#undef UNUSED_LINKS
UNTESTED(bool NiInterpController::RegisterStreamables(NiStream&))
UNTESTED(void NiInterpController::SaveBinary(NiStream&))
UNTESTED(bool NiInterpController::IsEqual(NiObject*) const)
UNTESTED(void NiInterpController::GetViewerStrings(NiViewerStringsArray*))
UNTESTED(void NiSingleInterpController::SetInterpolator(NiInterpolator*, unsigned short))
UNTESTED(NiObject* NiTransformController::MakeClone(CloningProcess&))
UNTESTED(bool NiTransformController::RegisterStreamables(NiStream&))
UNTESTED(void NiTransformController::SaveBinary(NiStream&))
UNTESTED(bool NiTransformController::IsEqual(NiObject*) const)
UNTESTED(void NiTransformController::GetViewerStrings(NiViewerStringsArray*))
UNTESTED(void NiTransformController::Update(NiUpdateData&))
UNTESTED(NiInterpolator* NiTransformController::GetInterpolatorAtIndex(unsigned short))
UNTESTED(void NiTransformController::SetInterpolatorForTarget(NiInterpolator*, unsigned short))
UNTESTED(NiBlendInterpolator* NiTransformController::GetBlendInterpolator(unsigned short, bool, bool, float, unsigned char))
UNTESTED(bool NiTransformController::TargetIsRequired(NiObjectNET*) const)
UNTESTED(bool NiTransformController::ControlsTransform(NiInterpolator*, unsigned short) const)
#undef UNTESTED

static_assert(sizeof(NiSequence) == 0x34);
static_assert(offsetof(NiSequence, m_pcName) == 0x08);
static_assert(offsetof(NiSequence, m_kStringArray) == 0x0c);
static_assert(offsetof(NiSequence, m_kControllers) == 0x1c);
static_assert(offsetof(NiSequence, m_spTextKeyData) == 0x2c);
static_assert(offsetof(NiSequence, m_uiSequenceValue) == 0x30);

namespace {
void checkFactory()
{
    NiPointer<NiObject> owner(NiSequence::CreateObject());
    assert(owner && owner->GetRefCount() == 1 && owner->GetRTTI() == &NiSequence::ms_RTTI);
    assert(owner->GetStreamableRTTI() == &NiSequence::ms_RTTI);
    assert(!std::strcmp(NiSequence::ms_RTTI.m_pcName, "NiSequence"));
    assert(NiSequence::ms_RTTI.m_pkBaseRTTI == &NiObject::ms_RTTI);
    auto& sequence = *static_cast<NiSequence*>(owner.m_pObject);
    assert(!sequence.m_pcName && !sequence.m_spTextKeyData && !sequence.m_uiSequenceValue);
    auto& names = sequence.m_kStringArray;
    auto& links = sequence.m_kControllers;
    assert(names.m_usMaxSize == 12 && names.m_usGrowBy == 12 && !names.m_usSize && !names.m_usESize);
    assert(links.m_usMaxSize == 12 && links.m_usGrowBy == 12 && !links.m_usSize && !links.m_usESize);
    assert(names.m_pBase && links.m_pBase);
}

void checkGrowth()
{
    NiPointer<NiTransformController> first(new NiTransformController), second(new NiTransformController);
    {
        char name[] = "Walk";
        NiSequence sequence(name, 1, 2);
        assert(sequence.m_pcName != name && FnvMemory::Size(sequence.m_pcName) >= sizeof(name));
        name[0] = 'T';
        assert(!std::strcmp(sequence.m_pcName, "Walk"));
        sequence.SetName(name);
        assert(sequence.m_pcName != name && !std::strcmp(sequence.m_pcName, "Talk"));
        sequence.SetName(nullptr);
        assert(!sequence.m_pcName);
        sequence.SetName("");
        assert(sequence.m_pcName && !*sequence.m_pcName);

        auto& names = sequence.m_kStringArray;
        auto& links = sequence.m_kControllers;
        assert(names.m_usMaxSize == 1 && links.m_usMaxSize == 1);
        char bone[] = "Head";
        assert(sequence.AddNameControllerPair(bone, first.m_pObject) == 0);
        char* saved = names.m_pBase[0];
        assert(saved && saved != bone && first->GetRefCount() == 2);
        bone[0] = 'R';
        assert(sequence.AddNameControllerPair("Arm", nullptr) == 1);
        assert(names.m_usMaxSize == 3 && links.m_usMaxSize == 3);
        assert(sequence.AddNameControllerPair("Head", second.m_pObject) == 2);
        assert(sequence.AddNameControllerPair("", first.m_pObject) == 3);
        assert(names.m_usMaxSize == 5 && links.m_usMaxSize == 5);
        assert(names.m_usGrowBy == 2 && links.m_usGrowBy == 2);
        assert(names.m_usSize == 4 && names.m_usESize == 4);
        assert(links.m_usSize == 4 && links.m_usESize == 3);
        assert(names.m_pBase[0] == saved && !std::strcmp(saved, "Head"));
        assert(!std::strcmp(names.m_pBase[1], "Arm") && !std::strcmp(names.m_pBase[2], saved));
        assert(names.m_pBase[2] != saved && names.m_pBase[3] && !*names.m_pBase[3]);
        assert(links.m_pBase[0].m_pObject == first.m_pObject && !links.m_pBase[1]);
        assert(links.m_pBase[2].m_pObject == second.m_pObject && links.m_pBase[3].m_pObject == first.m_pObject);
        assert(first->GetRefCount() == 3 && second->GetRefCount() == 2);
    }
    assert(first->GetRefCount() == 1 && second->GetRefCount() == 1);
}

struct Input final : NiBinaryStream
{
    unsigned char bytes[128];
    unsigned size = 0;

    Input()
    {
        m_pfnRead = [](NiBinaryStream* io, void* dst, unsigned n, unsigned* width, unsigned count) {
            auto& input = *static_cast<Input*>(io);
            assert(count == 1 && width && (*width == 1 || *width == 4));
            assert(input.GetPosition() + n <= input.size);
            std::memcpy(dst, input.bytes + input.GetPosition(), n);
            return n;
        };
    }

    void put(unsigned value)
    {
        assert(size + sizeof(value) <= sizeof(bytes));
        std::memcpy(bytes + size, &value, sizeof(value));
        size += sizeof(value);
    }

    void text(const char* value)
    {
        const auto n = static_cast<unsigned>(std::strlen(value));
        put(n);
        assert(size + n <= sizeof(bytes));
        std::memcpy(bytes + size, value, n);
        size += n;
    }
};

void checkObjectNETLinks()
{
    struct Outgoing final : ControllerFixture<> {
        NiObjectNET& owner;
        NiTimeController& incoming;
        unsigned& observed;
        Outgoing(NiObjectNET& node, NiTimeController& next, unsigned& refs)
            : owner(node), incoming(next), observed(refs) {}
        ~Outgoing() override
        {
            assert(owner.m_spControllers == this && !GetRefCount());
            observed = incoming.GetRefCount();
        }
    };

    NiPointer<NiExtraData> first(new NiExtraData), second(new NiExtraData);
    first->SetName(NiFixedString("A"));
    second->SetName(NiFixedString("B"));
    NiPointer<NiTimeController> incoming(new ControllerFixture<>);
    unsigned refsAtRelease = 0;
    NiObjectNET node;
    node.SetControllers(new Outgoing(node, *incoming, refsAtRelease));
    {
        NiStream stream;
        stream.m_uiNifFileVersion = 0x14010001;
        assert(stream.RegisterSaveObject(first.m_pObject));
        assert(stream.RegisterSaveObject(second.m_pObject));
        assert(stream.RegisterSaveObject(incoming.m_pObject));
        Input input;
        // Null name, four extra IDs (one null and one duplicate), controller ID.
        for (unsigned word : {0xffffffffu, 4u, 0u, 0xffffffffu, 0u, 1u, 2u})
            input.put(word);
        stream.m_pkIstr = &input;
        node.LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == input.size && !node.m_ppkExtra && !refsAtRelease);
        node.LinkObject(stream);
        assert(stream.m_uiLinkBlockIndex == 1 && stream.m_uiLinkIndex == 5);
        assert(node.m_usMaxSize == 4 && node.m_usExtraDataSize == 2);
        assert(first->GetRefCount() == 3 && second->GetRefCount() == 3);
        // The old head dies before the node retains the incoming controller.
        assert(refsAtRelease == 2 && node.m_spControllers == incoming.m_pObject && incoming->GetRefCount() == 3);
    }
    auto* removed = node.m_ppkExtra[0];
    auto* kept = node.m_ppkExtra[1];
    assert(node.RemoveExtraDataAt(0) && node.m_usMaxSize == 4 && node.m_usExtraDataSize == 1);
    assert(node.m_ppkExtra[0] == kept && !node.m_ppkExtra[1]);
    assert(removed->GetRefCount() == 1 && kept->GetRefCount() == 2);
    node.RemoveAllExtraData();
    assert(!node.m_ppkExtra && !node.m_usMaxSize && !node.m_usExtraDataSize && kept->GetRefCount() == 1);
    assert(incoming->GetRefCount() == 2);
    node.RemoveAllControllers();
    assert(!node.m_spControllers && incoming->GetRefCount() == 1);
}

void checkStream(unsigned version, bool hasText)
{
    constexpr unsigned none = 0xffffffffu;
    NiPointer<NiTransformController> first(new NiTransformController), second(new NiTransformController);
    NiPointer<NiTextKeyExtraData> text(new NiTextKeyExtraData{}), old(new NiTextKeyExtraData{});
    NiPointer<NiObject> owner(NiSequence::CreateObject());
    auto& sequence = *static_cast<NiSequence*>(owner.m_pObject);
    sequence.SetTextKeyData(old.m_pObject);
    sequence.SetTextKeyData(old.m_pObject);
    assert(old->GetRefCount() == 2);
    auto& names = sequence.m_kStringArray;
    auto& links = sequence.m_kControllers;
    {
        NiStream stream;
        stream.m_uiNifFileVersion = version;
        assert(stream.RegisterSaveObject(first.m_pObject));
        assert(stream.RegisterSaveObject(text.m_pObject));
        assert(stream.RegisterSaveObject(second.m_pObject));
        Input input;
        if (version >= 0x05000006 && version < 0x0a010072)
            input.put(none);
        input.text("Run");
        input.put(0x87654321);
        const unsigned ids[] = {hasText ? 1u : none, 2, none, 0, 2};
        input.put(ids[0]);
        input.put(4);
        unsigned i = 1;
        for (const char* key : {"Arm", "Head", "", "Leg"}) {
            input.text(key);
            input.put(ids[i++]);
        }
        stream.m_pkIstr = &input;
        owner->LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == input.size && !std::strcmp(sequence.m_pcName, "Run"));
        assert(sequence.m_uiSequenceValue == 0x87654321);
        assert(names.m_usSize == 4 && names.m_usESize == 3);
        assert(!std::strcmp(names.m_pBase[0], "Arm") && !std::strcmp(names.m_pBase[1], "Head"));
        assert(!names.m_pBase[2] && !std::strcmp(names.m_pBase[3], "Leg"));
        assert(links.m_usSize == 0 && sequence.m_spTextKeyData.m_pObject == old.m_pObject);
        assert(stream.m_uiLinkIndex == 0 && stream.m_kLinkIDs.m_uiUsed == 5);
        assert(!std::memcmp(stream.m_kLinkIDs.m_pBase, ids, sizeof(ids)));
        assert(first->GetRefCount() == 2 && second->GetRefCount() == 2 && text->GetRefCount() == 2);

        owner->LinkObject(stream);
        assert(stream.m_uiLinkIndex == 5 && old->GetRefCount() == 1);
        assert(sequence.m_spTextKeyData.m_pObject == (hasText ? text.m_pObject : nullptr));
        assert(links.m_usSize == 4 && links.m_usESize == 3);
        assert(links.m_pBase[0].m_pObject == second.m_pObject && !links.m_pBase[1]);
        assert(links.m_pBase[2].m_pObject == first.m_pObject && links.m_pBase[3].m_pObject == second.m_pObject);
        assert(first->GetRefCount() == 3 && second->GetRefCount() == 4 && text->GetRefCount() == (hasText ? 3 : 2));
    }
    assert(first->GetRefCount() == 2 && second->GetRefCount() == 3 && text->GetRefCount() == (hasText ? 2 : 1));
    owner = nullptr;
    assert(first->GetRefCount() == 1 && second->GetRefCount() == 1 && text->GetRefCount() == 1);
}

void checkEmptyStream()
{
    NiSequence sequence;
    NiObject& object = sequence;
    NiStream stream;
    stream.m_uiNifFileVersion = 0x04010003;
    Input input;
    input.text("");
    input.put(17);
    input.put(0xffffffff);
    input.put(0);
    stream.m_pkIstr = &input;
    object.LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(input.GetPosition() == input.size && !sequence.m_pcName && sequence.m_uiSequenceValue == 17);
    assert(stream.m_uiLinkIndex == 0 && stream.m_kLinkIDs.m_uiUsed == 1);
    object.LinkObject(stream);
    assert(stream.m_uiLinkIndex == 1 && !sequence.m_spTextKeyData);
    assert(!sequence.m_kStringArray.m_usSize && !sequence.m_kControllers.m_usSize);
    assert(sequence.AddNameControllerPair("Root", nullptr) == 0);
    assert(sequence.m_kStringArray.m_usSize == 1 && sequence.m_kControllers.m_usSize == 1);
    assert(sequence.m_kStringArray.m_usESize == 1 && !sequence.m_kControllers.m_usESize);
}

void checkTopObjects()
{
    NiPointer<NiSequence> first(new NiSequence("Walk")), second(new NiSequence("Run")), result(first);
    NiStream stream;
    stream.m_uiNifFileVersion = 0x04010003;
    stream.InsertObject(second.m_pObject);
    stream.InsertObject(new NiObject);
    stream.InsertObject(nullptr);
    stream.InsertObject(first.m_pObject);
    assert(stream.GetObjectCount() == 4 && first->GetRefCount() == 3 && second->GetRefCount() == 2);
    NiSequence::CreateFromKFFile(stream, 0, result, nullptr);
    assert(result.m_pObject == second.m_pObject && !std::strcmp(result->m_pcName, "Run"));
    assert(first->GetRefCount() == 2 && second->GetRefCount() == 3);

    char name[] = "Sprint";
    NiSequence::CreateFromKFFile(stream, 0, result, name);
    name[0] = 'P';
    assert(result.m_pObject == second.m_pObject && stream.GetRootObject(0) == second.m_pObject);
    assert(!std::strcmp(second->m_pcName, "Sprint") && second->GetRefCount() == 3);
    NiSequence::CreateFromKFFile(stream, 3, result, nullptr);
    assert(result.m_pObject == first.m_pObject && second->GetRefCount() == 2);
    for (unsigned index : {1u, 2u, 4u, 0xffffffffu}) {
        result = first;
        NiSequence::CreateFromKFFile(stream, index, result, "ignored");
        assert(!result && first->GetRefCount() == 2 && !std::strcmp(first->m_pcName, "Walk"));
    }
}

// The old KF branch receives a populated helper, not a modern NiSequence.
// This fixture starts after the separate legacy linked-list reader.
void checkLegacyHelper()
{
    NiPointer<NiTransformController> first(new NiTransformController), last(new NiTransformController);
    NiPointer<NiTimeController> other(new ControllerFixture<>);
    NiPointer<NiTextKeyExtraData> text(new NiTextKeyExtraData);
    NiPointer<NiSequence> result;
    {
        NiPointer<NiObject> owner(NiSequenceStreamHelper::CreateObject());
        assert(owner && owner->GetRTTI() == &NiSequenceStreamHelper::ms_RTTI);
        auto& helper = *static_cast<NiSequenceStreamHelper*>(owner.m_pObject);
        helper.SetName(NiFixedString("Walk"));
        helper.SetControllers(first.m_pObject);
        first->m_spNext = other.m_pObject;
        other->m_spNext = last.m_pObject;

        // AddExtraData sorts by interned handle, not name text. Ensure the text
        // record is in the middle so its removal must compact the other rows.
        NiFixedString tags[] = {"A", "B", "C", "D"};
        const NiFixedString* order[] = {&tags[0], &tags[1], &tags[2], &tags[3]};
        std::sort(order, order + 4, [](const NiFixedString* a, const NiFixedString* b) {
            return reinterpret_cast<std::uintptr_t>(a->m_kHandle) < reinterpret_cast<std::uintptr_t>(b->m_kHandle);
        });
        const char* bones[] = {"Head", "Arm", "Foot"};
        NiPointer<NiStringExtraData> names[3];
        for (unsigned i = 0; i < 3; ++i) {
            names[i] = new NiStringExtraData;
            names[i]->SetName(*order[i ? i + 1 : 0]);
            FnvNif::AssignFixedString(names[i]->m_kString, NiFixedString(bones[i]));
            assert(helper.AddExtraData(names[i].m_pObject));
        }
        text->SetName(*order[1]);
        assert(helper.AddExtraData(text.m_pObject));
        assert(helper.m_usExtraDataSize == 4 && helper.m_ppkExtra[1] == text.m_pObject);

        NiStream stream;
        stream.InsertObject(new NiObject);
        stream.InsertObject(&helper);
        stream.InsertObject(nullptr);
        stream.m_uiNifFileVersion = 0x04010003;
        assert(!NiSequence::ConvertSequence(stream, 1, nullptr));
        stream.m_uiNifFileVersion = 0x04010002;
        for (unsigned index : {0u, 2u, 3u, 0xffffffffu})
            assert(!NiSequence::ConvertSequence(stream, index, nullptr));
        assert(helper.m_usExtraDataSize == 4 && text->GetRefCount() == 2);
        assert(first->GetRefCount() == 2 && other->GetRefCount() == 2 && last->GetRefCount() == 2);

        NiSequence::CreateFromKFFile(stream, 1, result, nullptr);
        assert(result && result->GetRefCount() == 1 && !result->m_uiSequenceValue);
        assert(result->m_pcName != helper.m_kName.m_kHandle && !std::strcmp(result->m_pcName, "Walk"));
        assert(result->m_spTextKeyData.m_pObject == text.m_pObject && text->GetRefCount() == 2);
        assert(!helper.m_ppkExtra && !helper.m_usExtraDataSize && !helper.m_usMaxSize);
        assert(helper.m_spControllers == first.m_pObject && !first->m_spNext && !other->m_spNext && !last->m_spNext);
        assert(first->GetRefCount() == 3 && other->GetRefCount() == 1 && last->GetRefCount() == 2);
        auto& labels = result->m_kStringArray;
        auto& links = result->m_kControllers;
        assert(labels.m_usSize == 3 && labels.m_usESize == 3 && links.m_usSize == 3 && links.m_usESize == 2);
        for (unsigned i = 0; i < 3; ++i) {
            assert(names[i]->GetRefCount() == 1 && labels.m_pBase[i] != names[i]->GetString().m_kHandle);
            assert(!std::strcmp(labels.m_pBase[i], bones[i]));
        }
        assert(links.m_pBase[0].m_pObject == first.m_pObject && !links.m_pBase[1]);
        assert(links.m_pBase[2].m_pObject == last.m_pObject);
    }
    assert(first->GetRefCount() == 2 && last->GetRefCount() == 2 && text->GetRefCount() == 2);
    result = nullptr;
    assert(first->GetRefCount() == 1 && last->GetRefCount() == 1 && text->GetRefCount() == 1);

    // Go directly through the converter so the outer reader's SetName cannot
    // hide failure to honor an explicit name inside ConvertSequence itself.
    NiStream stream;
    stream.m_uiNifFileVersion = 0x04010002;
    auto* helper = static_cast<NiSequenceStreamHelper*>(NiSequenceStreamHelper::CreateObject());
    helper->SetName(NiFixedString("Idle"));
    stream.InsertObject(helper);
    char name[] = "Turn";
    result = NiSequence::ConvertSequence(stream, 0, name);
    name[0] = 'B';
    assert(result && !std::strcmp(result->m_pcName, "Turn") && !std::strcmp(helper->m_kName.m_kHandle, "Idle"));
    assert(!result->m_spTextKeyData && !result->m_kControllers.m_usSize && !result->m_kStringArray.m_usSize);
    NiSequence::CreateFromKFFile(stream, 1, result, nullptr);
    assert(!result);
}

void checkKFFile()
{
    assert(NiStream::RegisterObjectLoader("NiSequence", &NiSequence::CreateObject) == 0);
    NiPointer<NiSequence> result;
    NiSequence::CreateFromKFFile("sequence.kf", 0, result, nullptr);
    assert(result && result->GetRefCount() == 1 && !std::strcmp(result->m_pcName, "Run"));
    assert(result->m_uiSequenceValue == 29 && !result->m_spTextKeyData);
    assert(result->m_kStringArray.m_usSize == 1 && !std::strcmp(result->m_kStringArray.m_pBase[0], "Arm"));
    assert(result->m_kControllers.m_usSize == 1 && !result->m_kControllers.m_pBase[0]);
    NiPointer<NiSequence> previous(result);
    NiSequence::CreateFromKFFile("sequence.kf", 1, result, "Override");
    assert(result && result->GetRefCount() == 1 && previous->GetRefCount() == 1);
    assert(!std::strcmp(result->m_pcName, "Override") && result->m_uiSequenceValue == 17);
    assert(result->m_kStringArray.m_usSize == 1 && !std::strcmp(result->m_kStringArray.m_pBase[0], "Foot"));
    NiSequence::CreateFromKFFile("sequence.kf", 2, result, nullptr);
    assert(!result);
    result = previous;
    assert(previous->GetRefCount() == 2);
    NiSequence::CreateFromKFFile("missing.kf", 0, result, nullptr);
    assert(!result && previous->GetRefCount() == 1);
    NiStream::UnregisterObjectLoader("NiSequence");
}
}

int main()
{
    assert(FnvMemory::Initialize());
    const auto before = NiRefObject::ms_lObjectCount;
    checkFactory();
    checkGrowth();
    assert(NiRefObject::ms_lObjectCount == before);
    checkStream(0x0a010071, true);
    checkStream(0x0a010072, false);
    checkEmptyStream();
    checkObjectNETLinks();
    assert(NiRefObject::ms_lObjectCount == before);
    checkTopObjects();
    checkLegacyHelper();
    checkKFFile();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 NiSequence: factory, RTTI, names, growth, deferred text/controller links and ownership passed");
    std::puts("Win32 NiSequence: KF file loading, root selection, aliases, renaming and failure cleanup passed");
    std::puts("Win32 NiSequence: preloaded legacy helper conversion, names, extras and controller ownership passed");
    std::puts("Win32 NiObjectNET: linked extra capacity, removal and controller release order passed");
}
