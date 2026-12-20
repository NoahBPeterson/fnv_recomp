namespace {
void CheckStepBool()
{
    using namespace NiTrackSampling;
    constexpr unsigned mode = NiAnimationKey::STEPKEY;
    constexpr unsigned slot = NiAnimationKey::BOOLKEY * FnvKeys::Modes + mode;
    auto& table = FnvKeys::registry;
    auto insert = reinterpret_cast<InsertCallback>(table.functions[FnvKeys::Insert][slot]);
    auto interpolate = reinterpret_cast<decltype(&InterpolateStepBool)>(table.functions[FnvKeys::Interpolate][slot]);
    assert(insert == InsertStepBool && interpolate == InterpolateStepBool);

    struct ByteKey : NiAnimationKey { unsigned char value; };
    ByteKey a{}, b{};
    a.value = 0x80;
    b.value = 0xfe;
    auto threshold = [&](float t, unsigned char expected) {
        unsigned char output[] = {0, 0xa5, 0xa5, 0xa5};
        interpolate(t, &a, &b, output);
        assert(output[0] == expected && output[1] == 0xa5);
    };
    threshold(std::nextafter(1.f, 0.f), a.value);
    threshold(1.f, b.value);
    threshold(std::numeric_limits<float>::quiet_NaN(), b.value);

    constexpr unsigned char stride = 13;
    const float times[] = {2, 4, 8, 12, 16, 20};
    const unsigned char values[] = {0x80, 0, 0x45, 1, 0xfe, 0x73};
    constexpr unsigned n = sizeof(values);
    unsigned char packed[n * stride]{};
    for (unsigned i = 0; i < n; ++i) {
        std::memcpy(packed + i * stride, times + i, sizeof(float));
        packed[i * stride + 4] = values[i];
    }
    unsigned last = 0;
    auto sample = [&](float t, unsigned key, unsigned index) {
        assert(SampleBool(t, packed, mode, n, &last, stride) == values[key]);
        assert(last == index);
    };
    sample(8, 2, 1); // Cold lookup stops at the preceding interval's upper endpoint.
    sample(9, 2, 2);
    sample(8, 2, 2); // The warm lower endpoint is also inclusive.
    sample(20, 5, 4);
    sample(-FLT_MAX, 0, 4);
    sample(3, 0, 0);
    sample(5, 1, 1);
    sample(2, 0, 0);
    assert(SampleBool(9, packed, mode, 1, &last, stride) == values[0] && last == 0);
    assert(SampleBoolDefault(2, nullptr, mode, 0, stride) == 0);
    assert(SampleBoolDefault(1, packed, mode, n, stride) == values[0]);
    assert(SampleBoolDefault(8, packed, mode, n, stride) == values[2]);
    assert(SampleBoolDefault(21, packed, mode, n, stride) == values[5]);

    void* data = nullptr;
    unsigned count = 0;
    auto block = [&]() { return data ? static_cast<unsigned char*>(data) - sizeof(unsigned) : nullptr; };
    auto add = [&](float time, unsigned index, unsigned char expected) {
        const auto* previous = block();
        const unsigned before = count;
        assert(insert(time, &data, &count));
        assert(count == before + 1 && data && (!previous || !FnvMemory::Size(previous)));
        assert(FnvMemory::Size(block()) >= sizeof(unsigned) + count * sizeof(TrackBoolKey));
        assert(*reinterpret_cast<const unsigned*>(block()) == count);
        auto* keys = static_cast<TrackBoolKey*>(data);
        assert(keys[index].time == time && keys[index].value == expected);
        return keys;
    };
    add(4, 0, 0)[0].value = a.value;
    auto* keys = add(12, 1, a.value);
    keys[1].value = b.value;
    for (unsigned i = 0; i < count; ++i)
        std::memset(reinterpret_cast<unsigned char*>(keys + i) + 5, 0xa0 + i, 3);
    unsigned char snapshot[2][sizeof(TrackBoolKey)];
    std::memcpy(snapshot, keys, sizeof(snapshot));
    assert(!insert(12, &data, &count));
    assert(data == keys && count == 2 && FnvMemory::Size(block()));
    assert(!std::memcmp(data, snapshot, sizeof(snapshot)));

    // Observe the source pair while the old allocation is still live.
    static const TrackBoolKey* source;
    source = keys;
    FnvKeys::Set(slot, FnvKeys::Interpolate,
        +[](float t, const NiAnimationKey* left, const NiAnimationKey* right, void* output) {
            assert(source && t == .25f);
            assert(FnvMemory::Size(reinterpret_cast<const unsigned char*>(source) - sizeof(unsigned)));
            assert(static_cast<const void*>(left) == source && static_cast<const void*>(right) == source + 1);
            InterpolateStepBool(t, left, right, output);
            source = nullptr;
        });
    keys = add(6, 1, a.value);
    FnvKeys::Set(slot, FnvKeys::Interpolate, interpolate);
    assert(!source && !std::memcmp(keys, snapshot[0], sizeof(TrackBoolKey)));
    assert(!std::memcmp(keys + 2, snapshot[1], sizeof(TrackBoolKey)));
    add(2, 0, a.value);
    const auto* finalBlock = block();
    NiStepPosKey_DeleteArray(data);
    assert(!FnvMemory::Size(finalBlock));
}
} // namespace
