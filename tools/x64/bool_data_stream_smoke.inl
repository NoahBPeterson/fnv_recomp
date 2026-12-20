#include "NiBoolData.h"

namespace {
struct BoolDataWire final : NiBinaryStream {
    const unsigned char* bytes;
    unsigned length;

    BoolDataWire(const unsigned char* data, unsigned size) : bytes(data), length(size)
    {
        m_pfnRead = [](NiBinaryStream* io, void* dst, unsigned n, unsigned* width, unsigned count) {
            std::memcpy(dst, static_cast<BoolDataWire*>(io)->Next(n, width, count), n);
            return n;
        };
        m_pfnWrite = [](NiBinaryStream* io, const void* src, unsigned n, unsigned* width, unsigned count) {
            const auto* expected = static_cast<BoolDataWire*>(io)->Next(n, width, count);
            assert(!std::memcmp(src, expected, n));
            return n;
        };
    }

    const unsigned char* Next(unsigned n, unsigned* width, unsigned count) const
    {
        assert(count == 1 && width && *width == n && (n == 4 || n == 1));
        assert(GetPosition() + n <= length);
        return bytes + GetPosition();
    }
};

void CheckBoolDataStreams()
{
    // Both boundary versions still carry NiObject's group ID on input.
    constexpr unsigned explicitMode = 0x0a010068;
    const unsigned char legacy[] = {
        0xff, 0xff, 0xff, 0xff,  2, 0, 0, 0,
        0, 0, 0x80, 0x3f, 0x80,  0, 0, 0x20, 0x40, 0
    };
    unsigned char current[] = {
        0xff, 0xff, 0xff, 0xff,  2, 0, 0, 0,  5, 0, 0, 0,
        0, 0, 0x80, 0x3f, 1,  0, 0, 0x20, 0x40, 0
    };
    const unsigned char noInterp[] = {0xff, 0xff, 0xff, 0xff,  1, 0, 0, 0,  0, 0, 0, 0};
    const unsigned char empty[] = {0, 0, 0, 0};
    NiStream stream;
    auto load = [&](NiObject* object, unsigned version, const auto& bytes) {
        BoolDataWire input(bytes, sizeof(bytes));
        stream.m_uiNifFileVersion = version;
        stream.m_pkIstr = &input;
        object->LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == sizeof(bytes));
    };
    auto save = [&](NiObject* object, const unsigned char* bytes, unsigned length) {
        BoolDataWire output(bytes, length);
        stream.m_pkOstr = &output;
        object->SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        assert(output.GetPosition() == length);
    };
    auto block = [](NiObject* object) {
        auto* data = static_cast<NiBoolData*>(object);
        assert(data->m_uiNumKeys == 2 && data->m_eType == NiAnimationKey::STEPKEY);
        assert(data->m_pkKeys && data->m_ucKeySize == sizeof(TrackBoolKey));
        auto* prefix = reinterpret_cast<const unsigned char*>(data->m_pkKeys) - sizeof(unsigned);
        assert(FnvMemory::Size(prefix) >= sizeof(unsigned) + 2 * sizeof(TrackBoolKey));
        return prefix;
    };

    NiObject* first = NiBoolData::CreateObject();
    NiObject* second = NiBoolData::CreateObject();
    assert(first && second && first != second);
    assert(FnvMemory::Size(first) && FnvMemory::Size(second));
    const auto* type = first->GetRTTI();
    assert(type && type == second->GetRTTI() && !std::strcmp(type->m_pcName, "NiBoolData"));
    assert(type->m_pkBaseRTTI == &NiObject::ms_RTTI);
    save(first, empty, sizeof(empty));
    load(first, explicitMode - 1, legacy);
    const auto* old = block(first);
    assert(!first->IsEqual(second));
    save(first, current + 4, sizeof(current) - 4);
    load(second, explicitMode, current);
    const auto* other = block(second);
    assert(old != other && first->IsEqual(second));

    current[sizeof(current) - 1] = 1;
    load(first, explicitMode, current);
    const auto* replacement = block(first);
    assert(!FnvMemory::Size(old) && !first->IsEqual(second));
    load(first, 0x0a010072, empty);
    assert(block(first) == replacement);
    save(first, current + 4, sizeof(current) - 4);

    // A nonzero count dispatches NOINTERP's null-returning loader, unlike an empty read.
    load(second, explicitMode, noInterp);
    assert(!FnvMemory::Size(other));
    save(second, empty, sizeof(empty));
    delete first;
    assert(!FnvMemory::Size(first) && !FnvMemory::Size(replacement));
    delete second;
    assert(!FnvMemory::Size(second));
}
} // namespace
