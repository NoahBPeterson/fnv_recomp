// Included after transform_bodies.inl. Exercise the real key handlers, not the
// owning data object's count/type header or its separate FillDerivedVals pass.
namespace {
namespace KeyStreamSmoke {
using Load = void* (__cdecl*)(NiStream&, unsigned);
using Save = void (__cdecl*)(NiStream&, void*, unsigned);

struct Format {
    Load load;
    Save save;
    unsigned stride, wire;
    bool rotation = false;
};

constexpr unsigned Records = 3;
constexpr unsigned MaxWire = 40; // Bezier position: time, point, in, out

struct Payload final : NiBinaryStream {
    unsigned char bytes[Records * MaxWire]{};
    unsigned calls = 0, transferred = 0;
    bool boolean, shortFirst;

    Payload(const Format& format, bool shortTransfer)
        : boolean(format.wire == 5), shortFirst(shortTransfer)
    {
        m_pfnRead = [](NiBinaryStream* io, void* dest, unsigned n, unsigned* width, unsigned count) {
            auto& p = *static_cast<Payload*>(io);
            const unsigned actual = p.Transfer(n, width, count);
            std::memcpy(dest, p.bytes + p.GetPosition(), actual);
            return actual;
        };
        m_pfnWrite = [](NiBinaryStream* io, const void* src, unsigned n, unsigned* width, unsigned count) {
            auto& p = *static_cast<Payload*>(io);
            const unsigned actual = p.Transfer(n, width, count);
            std::memcpy(p.bytes + p.GetPosition(), src, actual);
            return actual;
        };
    }

    unsigned Transfer(unsigned n, unsigned* width, unsigned count)
    {
        const unsigned expected = boolean && (calls & 1) ? 1 : 4;
        assert(count == 1 && width && *width == expected && n == expected);
        assert(GetPosition() == transferred && transferred + n <= sizeof(bytes));
        // A short first timestamp must not suppress subsequent scalar calls.
        const unsigned actual = shortFirst && !calls ? 2 : n;
        ++calls;
        transferred += actual;
        return actual;
    }

    void Check(const Format& format, unsigned count) const
    {
        assert(calls == count * (boolean ? 2 : format.wire / 4));
        assert(GetPosition() == count * format.wire - (shortFirst && count ? 2 : 0));
    }
};

unsigned char* CheckAllocation(void* data, const Format& format, unsigned count)
{
    assert(data);
    auto* block = static_cast<unsigned char*>(data) - sizeof(unsigned);
    assert(FnvMemory::Size(block) >= sizeof(unsigned) + count * format.stride);
    assert(*reinterpret_cast<const unsigned*>(block) == count);
    return block;
}

void CheckFormat(NiStream& stream, const Format& format)
{
    Payload input(format, false), output(format, false);
    stream.m_pkIstr = &input;
    stream.m_pkOstr = &output;
    void* empty = format.load(stream, 0);
    auto* emptyBlock = CheckAllocation(empty, format, 0);
    format.save(stream, nullptr, 0);
    input.Check(format, 0);
    output.Check(format, 0);
    NiStepPosKey_DeleteArray(empty);
    assert(!FnvMemory::Size(emptyBlock));

    // PC wire records are packed prefixes, not arrays at the in-memory stride.
    // Tiny time/TCB/color values must survive; only quaternion lanes snap.
    constexpr float edge = 1.e-8f;
    const float outside = std::nextafter(edge, 1.f);
    const float rows[Records][10] = {
        {-edge, edge, -edge, -0.f, outside, -edge, 6.f, 7.f, 8.f, 9.f},
        {1.25f, -outside, 0.5f * edge, -0.5f * edge, edge, 15.f, edge, 17.f, 18.f, 19.f},
        {4.5f, 2.f, -3.f, 23.f, 24.f, 25.f, 26.f, -edge, 28.f, 29.f},
    };
    const unsigned char boolBytes[Records] = {0, 0x80, 0xff};
    const bool boolean = format.wire == 5;
    for (unsigned i = 0; i < Records; ++i) {
        auto* record = input.bytes + i * format.wire;
        std::memcpy(record, rows[i], boolean ? 4 : format.wire);
        if (boolean)
            record[4] = boolBytes[i];
    }

    auto* keys = static_cast<unsigned char*>(format.load(stream, Records));
    auto* block = CheckAllocation(keys, format, Records);
    input.Check(format, Records);
    unsigned char expected[Records * MaxWire]{};
    for (unsigned i = 0; i < Records; ++i) {
        auto* key = keys + i * format.stride;
        auto* record = expected + i * format.wire;
        std::memcpy(record, input.bytes + i * format.wire, format.wire);
        if (boolean)
            record[4] = boolBytes[i] != 0;
        assert(!std::memcmp(key, record, format.wire));
        // Never inspect uninitialized controls or padding. Seed them only now
        // and check that saving neither serializes nor modifies them.
        std::memset(key + format.wire, 0xa5, format.stride - format.wire);
        if (boolean)
            key[4] = boolBytes[i]; // independent noncanonical writer input
    }
    if (format.rotation) {
        // A6E0F0: nonzero |v| <= epsilon becomes +0, but -0 stays -0.
        std::memset(expected + 4, 0, 8);
        std::memset(expected + format.wire + 8, 0, 12);
    }
    format.save(stream, keys, Records);
    output.Check(format, Records);
    assert(!std::memcmp(output.bytes, expected, Records * format.wire));
    for (unsigned i = 0; i < Records; ++i) {
        const auto* key = keys + i * format.stride;
        const auto* record = expected + i * format.wire;
        assert(!std::memcmp(key, record, boolean ? 4 : format.wire));
        if (boolean)
            assert(key[4] == boolBytes[i]);
        for (unsigned j = format.wire; j < format.stride; ++j)
            assert(key[j] == 0xa5);
    }

    Payload shortInput(format, true), shortOutput(format, true);
    stream.m_pkIstr = &shortInput;
    stream.m_pkOstr = &shortOutput;
    // Don't inspect the partially initialized timestamp or pass it to Save.
    void* partial = format.load(stream, Records);
    auto* partialBlock = CheckAllocation(partial, format, Records);
    shortInput.Check(format, Records);
    format.save(stream, keys, Records);
    shortOutput.Check(format, Records);
    stream.m_pkIstr = nullptr;
    stream.m_pkOstr = nullptr;
    NiStepPosKey_DeleteArray(partial);
    NiStepPosKey_DeleteArray(keys);
    assert(!FnvMemory::Size(partialBlock) && !FnvMemory::Size(block));
}
} // namespace KeyStreamSmoke

void CheckKeyStreams()
{
    using namespace NiTrackSampling;
    // Linear/step position and linear/step rotation each share one PC pair.
    const KeyStreamSmoke::Format formats[] = {
        {LoadBasicPosition, SaveBasicPosition, sizeof(LinearPositionKey), 16},
        {LoadBezierPosition, SaveBezierPosition, sizeof(BezierPositionKey), 40},
        {LoadTCBPosition, SaveTCBPosition, sizeof(TCBPositionKey), 28},
        {LoadBasicRotation, SaveBasicRotation, sizeof(BasicRotationKey), 20, true},
        {LoadBezierRotation, SaveBezierRotation, sizeof(BezierRotationKey), 20, true},
        {LoadTCBRotation, SaveTCBRotation, sizeof(TCBRotationKey), 32, true},
        {LoadLinearColor, SaveColor, sizeof(TrackColorKey), 20},
        {LoadStepColor, SaveColor, sizeof(TrackColorKey), 20},
        {LoadStepBool, SaveStepBool, sizeof(TrackBoolKey), 5},
    };
    NiStream stream;
    for (const auto& format : formats)
        KeyStreamSmoke::CheckFormat(stream, format);
}
} // namespace
