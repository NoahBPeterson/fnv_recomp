// Exercise the real NiColorData vtable with the same providers as CRT
// registrations A2A4D0 (linear) and A2D140 (step). Neither uses a Fill pass.
namespace {
void CheckColorDataStreams()
{
    using ColorKey = NiAnimationKey;
    using namespace NiTrackSampling;
    const auto saved = FnvKeys::registry;
    FnvKeys::SetStreams<19>(LoadLinearColor, SaveColor);
    FnvKeys::SetStreams<23>(LoadStepColor, SaveColor);
    for (unsigned slot : {19u, 23u}) {
        FnvKeys::registry.sizes[slot] = sizeof(TrackColorKey);
        FnvKeys::Set(slot, FnvKeys::Delete, &NiStepPosKey_DeleteArray);
        FnvKeys::Set(slot, FnvKeys::Equal, &NiNoInterp::EqualColor);
    }

    const TrackColorKey records[] = {{1.f, {.25f, 0.f, 2.f, .5f}}, {5.f, {1.f, -1.f, .25f, 0.f}}};
    auto load = [&](NiObject* target, ColorKey::KeyType mode, unsigned count) {
        SplineTransfer input;
        input.Append(&count, sizeof(count));
        if (count) {
            input.Append(&mode, sizeof(mode));
            input.Append(records, count * sizeof(TrackColorKey));
        }
        NiStream stream;
        stream.m_uiNifFileVersion = 0x14020007;
        stream.m_pkIstr = &input;
        target->LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == input.used && input.calls * 4 == input.used);
        SplineTransfer output;
        stream.m_pkOstr = &output;
        target->SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        if (count) {
            assert(output.calls == input.calls && output.used == input.used);
            assert(!std::memcmp(output.bytes, input.bytes, input.used));
        }
    };
    auto block = [](NiColorData* data) {
        auto* address = reinterpret_cast<unsigned char*>(data->m_pkKeys) - sizeof(unsigned);
        assert(FnvMemory::Size(address) >= sizeof(unsigned) + 2 * sizeof(TrackColorKey));
        assert(*reinterpret_cast<const unsigned*>(address) == 2);
        return address;
    };
    for (auto mode : {ColorKey::LINKEY, ColorKey::STEPKEY}) {
        NiPointer<NiObject> first(NiColorData::CreateObject()), second(NiColorData::CreateObject());
        auto* lhs = static_cast<NiColorData*>(first.m_pObject);
        auto* rhs = static_cast<NiColorData*>(second.m_pObject);
        assert(lhs && rhs && lhs != rhs && lhs->GetRTTI() == &NiColorData::ms_RTTI);
        assert(!lhs->m_pkKeys && !lhs->m_uiNumKeys && lhs->m_eType == ColorKey::NOINTERP);
        load(lhs, mode, 2);
        load(rhs, mode, 2);
        assert(lhs->m_eType == mode && lhs->m_uiNumKeys == 2 && lhs->m_ucKeySize == 20);
        assert(first->IsEqual(rhs) && !std::memcmp(lhs->m_pkKeys, records, sizeof(records)));
        auto* old = block(lhs);
        load(lhs, mode, 0);
        assert(block(lhs) == old && first->IsEqual(rhs));
        auto* keys = reinterpret_cast<TrackColorKey*>(rhs->m_pkKeys);
        keys[1].color[3] = .125f;
        assert(!first->IsEqual(rhs));
        keys[1].color[3] = 0.f;
        keys[0].time = -1.f;
        assert(!first->IsEqual(rhs));
        load(lhs, mode == ColorKey::LINKEY ? ColorKey::STEPKEY : ColorKey::LINKEY, 2);
        assert(!FnvMemory::Size(old));
        auto* replacement = block(lhs);
        lhs->ReplaceAnim(nullptr, 0, mode);
        assert(!FnvMemory::Size(replacement) && !lhs->m_pkKeys && !lhs->m_uiNumKeys);
        assert(lhs->m_eType == ColorKey::NOINTERP && !lhs->m_ucKeySize);
        auto* finalBlock = block(rhs);
        second = static_cast<NiObject*>(nullptr);
        assert(!FnvMemory::Size(finalBlock));
    }
    FnvKeys::registry = saved;
}
}
