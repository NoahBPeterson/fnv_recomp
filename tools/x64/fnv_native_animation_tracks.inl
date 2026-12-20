// PC NiFloatKey and NiEulerRotKey callbacks. Native memory contains derived
// tangents, pointers and lookup indices; none of these are serialized.
#include "fnv_animation_keys.h"
#include "fnv_native_nistream.h"
#include <cmath>
#include <memory>
#include <new>
#include <cstring>
#include <type_traits>

namespace FnvKeys {
Registry registry{};

namespace {
using FnvStartup::ReadStreamValue;
using FnvStartup::WriteStreamValue;
constexpr unsigned MaxKeys = 0x100000;
constexpr unsigned Euler = 2 * Modes + 4;

struct Linear { float time, value; };
struct Bezier { float time, value, in, out; };
struct TCB { float time, value, tension, continuity, bias, in, out; };
static_assert(sizeof(Linear) == 8 && sizeof(Bezier) == 16 && sizeof(TCB) == 28, "float keys");

template<class T> T* AllocateKeys(unsigned count)
{
    if (count > MaxKeys)
        throw std::length_error("Animation key count exceeds limit");
    if (!count)
        return nullptr;
    // Numeric arrays retain the PC uint32 count prefix. Euler arrays need
    // native alignment, so put the count in a native-sized prefix instead.
    constexpr auto prefix = alignof(T);
    static_assert(prefix >= sizeof(unsigned), "Key array prefix");
    auto* storage = static_cast<unsigned char*>(FnvMemory::Allocate(prefix + sizeof(T) * count));
    if (!storage)
        throw std::bad_alloc();
    ::new (storage) unsigned(count);
    auto* data = reinterpret_cast<T*>(storage + prefix);
    std::uninitialized_value_construct_n(data, count);
    return data;
}

void ReleaseFloat(void* keys)
{
    if (keys)
        FnvMemory::Free(static_cast<unsigned char*>(keys) - sizeof(unsigned));
}

template<class T> constexpr unsigned StoredWidth()
{
    return std::is_same_v<T, TCB> ? 5 * sizeof(float) : sizeof(T);
}

template<class T> void* LoadFloat(NiStream& stream, unsigned count)
{
    if (count > FnvNif::RemainingBlockBytes(stream) / StoredWidth<T>())
        throw std::length_error("Truncated animation keys");
    std::unique_ptr<T, decltype(&ReleaseFloat)> data(AllocateKeys<T>(count), ReleaseFloat);
    for (unsigned i = 0; i < count; ++i)
        FnvStartup::ReadStreamBytes(stream, data.get() + i, StoredWidth<T>(), sizeof(float));
    return data.release();
}

template<class T> void SaveFloat(NiStream& stream, const void* keys, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        FnvStartup::WriteStreamBytes(stream, static_cast<const T*>(keys) + i, StoredWidth<T>(), sizeof(float));
}

template<class T> void FillFloat(void* data, unsigned count, unsigned char)
{
    if constexpr (std::is_same_v<T, TCB>) {
        if (count < 2)
            return;
        auto* keys = static_cast<TCB*>(data);
        for (unsigned i = 0; i < count; ++i) {
            auto& k = keys[i];
            const float before = i ? k.value - keys[i-1].value : keys[1].value - k.value;
            const float after = i+1 < count ? keys[i+1].value - k.value : before;
            const bool interior = i > 0 && i+1 < count;
            const float dt0 = interior ? k.time - keys[i-1].time : 1.f;
            const float dt1 = interior ? keys[i+1].time - k.time : 1.f;
            const float a = (1+k.continuity) * (1-k.tension) * 0.5f;
            const float b = (1-k.continuity) * (1-k.tension) * 0.5f;
            const float adj = 2.f / (dt0 + dt1);
            k.in = dt0 * adj * (b*(1+k.bias)*before + a*(1-k.bias)*after);
            k.out = dt1 * adj * (a*(1+k.bias)*before + b*(1-k.bias)*after);
        }
    }
}

template<class T> bool EqualFloat(const void* left, const void* right)
{
    const auto& a = *static_cast<const T*>(left);
    const auto& b = *static_cast<const T*>(right);
    if (a.time != b.time || a.value != b.value)
        return false;
    if constexpr (std::is_same_v<T, TCB>)
        // PC 00a2c550 also compares the derived tangents. They are not serialized.
        return a.tension == b.tension && a.continuity == b.continuity && a.bias == b.bias &&
               a.in == b.in && a.out == b.out;
    else if constexpr (std::is_same_v<T, Bezier>)
        return a.in == b.in && a.out == b.out;
    else
        return true;
}

template<class T, bool step> float Segment(float t, const T& a, const T& b)
{
    if constexpr (step)
        return t < 1 ? a.value : b.value;
    else if constexpr (std::is_same_v<T, Linear>)
        return (1.0f - t) * a.value + t * b.value; // A42050: weighted endpoints.
    else {
        const float diff = b.value - a.value;
        return a.value + t * (a.out + t * (3*diff - 2*a.out - b.in + t * (a.out + b.in - 2*diff)));
    }
}

template<class T, bool step> bool InsertFloat(float time, void** data, unsigned* count)
{
    auto* old = static_cast<T*>(*data);
    unsigned index = 0;
    while (index < *count && old[index].time < time)
        ++index;
    if (index != *count && old[index].time == time)
        return false;
    if (*count >= MaxKeys)
        throw std::length_error("Animation key count exceeds limit");
    auto* next = AllocateKeys<T>(*count + 1);
    for (unsigned i = 0; i < *count; ++i)
        next[i + (i >= index)] = old[i];
    auto& k = next[index];
    k.time = time;
    if (!index)
        k.value = *count ? old[0].value : 0;
    else if (index == *count)
        k.value = old[index-1].value;
    else {
        auto& a = next[index-1];
        auto& b = next[index+1];
        const float t = (time - a.time) / (b.time - a.time);
        k.value = Segment<T, step>(t, a, b);
        if constexpr (std::is_same_v<T, Bezier>) {
            // Split the Hermite segment, rescaling its endpoint derivatives.
            const float slope = a.out + t * (2 * (3*(b.value-a.value) - 2*a.out - b.in)
                + 3*t * (a.out + b.in - 2*(b.value-a.value)));
            a.out *= t;
            k.in = t * slope;
            k.out = (1-t) * slope;
            b.in *= 1-t;
        }
    }
    ReleaseFloat(old);
    *data = next;
    FillFloat<T>(next, ++*count, sizeof(T));
    return true;
}

template<class Function> void Set(unsigned slot, Operation op, Function callback)
{
    registry.functions[op][slot] = reinterpret_cast<Callback>(callback);
}

template<class T, bool step = false> void RegisterFloat(unsigned mode)
{
    registry.sizes[mode] = sizeof(T);
    Set(mode, Allocate, +[](unsigned n) -> void* { return AllocateKeys<T>(n); });
    Set(mode, Create, LoadFloat<T>);
    Set(mode, Save, SaveFloat<T>);
    Set(mode, Delete, ReleaseFloat);
    Set(mode, Fill, FillFloat<T>);
    Set(mode, Equal, EqualFloat<T>);
    Set(mode, Insert, InsertFloat<T, step>);
    Set(mode, Copy, +[](void* a, const void* b) { *static_cast<T*>(a) = *static_cast<const T*>(b); });
    Set(mode, Interpolate, +[](float t, const void* a, const void* b, float* result) {
        *result = Segment<T,step>(t, *static_cast<const T*>(a), *static_cast<const T*>(b));
    });
}

void VerifyTrack(unsigned type)
{
    if (type == 0 || type >= Modes || type == 4 || !registry.registered[type])
        throw std::runtime_error("Unsupported float animation mode");
}

template<class Fn> Fn FloatOp(Operation op, unsigned type)
{
    VerifyTrack(type);
    return View<Fn>{op, 0}[type];
}

void ReleaseTracks(EulerKey& key)
{
    for (auto& data : key.keys) {
        ReleaseFloat(data);
        data = nullptr;
    }
}

void DeleteEuler(void* ptr)
{
    if (!ptr)
        return;
    auto* keys = static_cast<EulerKey*>(ptr);
    auto* storage = static_cast<unsigned char*>(ptr) - alignof(EulerKey);
    const auto count = *reinterpret_cast<const unsigned*>(storage);
    for (unsigned i = 0; i < count; ++i)
        ReleaseTracks(keys[i]);
    FnvMemory::Free(storage);
}

void* LoadEuler(NiStream& stream, unsigned count)
{
    if (count > FnvNif::RemainingBlockBytes(stream) / 12)
        throw std::length_error("Truncated Euler keys");
    std::unique_ptr<EulerKey, decltype(&DeleteEuler)> data(AllocateKeys<EulerKey>(count), DeleteEuler);
    for (unsigned i = 0; i < count; ++i) {
        auto& key = data.get()[i];
        if (stream.m_uiNifFileVersion < 0x0a010068) {
            unsigned legacyOrder;
            ReadStreamValue(stream, legacyOrder);
        }
        for (unsigned axis = 0; axis < 3; ++axis) {
            ReadStreamValue(stream, key.counts[axis]);
            if (!key.counts[axis])
                continue;
            auto& type = key.types[axis];
            ReadStreamValue(stream, type);
            auto load = FloatOp<void*(*)(NiStream&, unsigned)>(Create, type);
            key.strides[axis] = registry.sizes[type];
            key.keys[axis] = load(stream, key.counts[axis]);
        }
    }
    return data.release();
}

void SaveEuler(NiStream& stream, const void* data, unsigned count)
{
    for (unsigned i = 0; i < count; ++i) {
        const auto& key = static_cast<const EulerKey*>(data)[i];
        for (unsigned axis = 0; axis < 3; ++axis) {
            WriteStreamValue(stream, key.counts[axis]);
            if (!key.counts[axis])
                continue;
            const auto type = key.types[axis];
            WriteStreamValue(stream, type);
            auto save = FloatOp<void(*)(NiStream&, const void*, unsigned)>(Save, type);
            save(stream, key.keys[axis], key.counts[axis]);
        }
    }
}

void FillEuler(void* data, unsigned count, unsigned char)
{
    for (unsigned i = 0; i < count; ++i) {
        auto& key = static_cast<EulerKey*>(data)[i];
        for (unsigned a = 0; a < 3; ++a)
            if (key.keys[a])
                FloatOp<void(*)(void*, unsigned, unsigned char)>(Fill, key.types[a])(
                    key.keys[a], key.counts[a], key.strides[a]);
    }
}

void CopyEuler(void* dst, const void* src)
{
    const auto& from = *static_cast<const EulerKey*>(src);
    auto copy = from;
    for (auto& data : copy.keys)
        data = nullptr;
    try {
        for (unsigned a = 0; a < 3; ++a) {
            if (!copy.counts[a])
                continue;
            copy.keys[a] = FloatOp<void*(*)(unsigned)>(Allocate, copy.types[a])(copy.counts[a]);
            std::memcpy(copy.keys[a], from.keys[a], size_t(copy.counts[a]) * registry.sizes[copy.types[a]]);
        }
    } catch (...) {
        ReleaseTracks(copy);
        throw;
    }
    auto& key = *static_cast<EulerKey*>(dst);
    ReleaseTracks(key);
    key = copy;
}

bool EqualEuler(const void* a, const void* b)
{
    const auto& left = *static_cast<const EulerKey*>(a);
    const auto& right = *static_cast<const EulerKey*>(b);
    for (unsigned i = 0; i < 3; ++i) {
        if (left.counts[i] != right.counts[i] || left.types[i] != right.types[i] ||
            left.strides[i] != right.strides[i])
            return false;
        if (!left.counts[i])
            continue;
        const auto equal = FloatOp<bool(*)(const void*, const void*)>(Equal, left.types[i]);
        for (unsigned j = 0; j < left.counts[i]; ++j) {
            const auto offset = size_t(j) * left.strides[i];
            if (!equal(static_cast<const char*>(left.keys[i]) + offset,
                       static_cast<const char*>(right.keys[i]) + offset))
                return false;
        }
    }
    return true;
}

bool InsertEuler(float time, void** data, unsigned* count)
{
    if (!*count) {
        *data = AllocateKeys<EulerKey>(1);
        *count = 1;
    }
    auto& key = *static_cast<EulerKey*>(*data);
    bool result = false;
    for (unsigned i = 0; i < 3; ++i) {
        if (!key.counts[i])
            continue;
        auto insert = FloatOp<bool(*)(float, void**, unsigned*)>(Insert, key.types[i]);
        result |= insert(time, &key.keys[i], &key.counts[i]);
        key.last[i] = 0;
    }
    return result;
}

float SampleChannel(EulerKey& key, unsigned axis, float time)
{
    if (!key.keys[axis] || !key.counts[axis])
        return 0;
    auto sample = FloatOp<void(*)(float, const void*, const void*, float*)>(Interpolate, key.types[axis]);
    const auto at = [&](unsigned i) {
        return static_cast<const unsigned char*>(key.keys[axis]) + size_t(i) * key.strides[axis];
    };
    const auto prefix = [&](unsigned i) {
        Linear pair;
        std::memcpy(&pair, at(i), sizeof(pair));
        return pair;
    };
    auto& index = key.last[axis];
    if (index >= key.counts[axis] || time < prefix(index).time)
        index = 0;
    while (index + 1 < key.counts[axis] && time > prefix(index+1).time)
        ++index;
    const auto start = prefix(index);
    if (index + 1 == key.counts[axis] || time <= start.time)
        return start.value;
    const auto end = prefix(index + 1);
    float value;
    sample((time - start.time) / (end.time - start.time), at(index), at(index+1), &value);
    return value;
}

void InterpolateEuler(float time, const void* data, const void*, void* output)
{
    // The original caches each interval index on the Euler key.
    auto& key = *const_cast<EulerKey*>(static_cast<const EulerKey*>(data));
    const auto x = SampleChannel(key, 0, time) * 0.5f;
    const auto y = SampleChannel(key, 1, time) * 0.5f;
    const auto z = SampleChannel(key, 2, time) * 0.5f;
    const float sx = std::sin(x), sy = std::sin(y), sz = std::sin(z);
    const float cx = std::cos(x), cy = std::cos(y), cz = std::cos(z);
    const float values[4] = {cx*cz*cy + sx*sz*sy, sx*cz*cy - cx*sz*sy,
                             cx*sy*cz + sx*cy*sz, cx*cy*sz - sx*sy*cz};
    std::memcpy(output, values, sizeof(values));
}
}

int RegisterTrack(unsigned slot)
{
    if (slot >= Entries || registry.registered[slot])
        return 0;
    switch (slot) {
    case 1: RegisterFloat<Linear>(slot); break;
    case 2: RegisterFloat<Bezier>(slot); break;
    case 3: RegisterFloat<TCB>(slot); break;
    case 5: RegisterFloat<Linear, true>(slot); break;
    case Euler:
        registry.sizes[slot] = sizeof(EulerKey);
        Set(slot, Create, LoadEuler);
        Set(slot, Allocate, +[](unsigned n) -> void* { return AllocateKeys<EulerKey>(n); });
        Set(slot, Save, SaveEuler);
        Set(slot, Fill, FillEuler);
        Set(slot, Delete, DeleteEuler);
        Set(slot, Equal, EqualEuler);
        Set(slot, Copy, CopyEuler);
        Set(slot, Insert, InsertEuler);
        Set(slot, Interpolate, InterpolateEuler);
        break;
    default: throw std::invalid_argument("Unknown animation track slot");
    }
    registry.registered[slot] = true;
    return 1;
}
}

// NiFloatData (0x00a3cd00): use the same registered key operations for
// stream objects and Euler channels. Only the on-disk count and mode are DWORDs.
#include "NiFloatData.h"

namespace {
const NiRTTI floatDataRTTI("NiFloatData", &NiObject::ms_RTTI);
}

NiFloatData::NiFloatData()
    : m_uiNumKeys(0), m_pkKeys(nullptr), m_eType(NiAnimationKey::NOINTERP),
      m_ucKeySize(0), m_auPadKeySize{} {}

NiObject* NiFloatData::CreateObject() { return new NiFloatData; }
const NiRTTI* NiFloatData::GetRTTI() const { return &floatDataRTTI; }
NiFloatData::~NiFloatData() { FnvKeys::ReleaseFloat(m_pkKeys); }

void NiFloatData::ReplaceAnim(TimedAnimationKey* keys, unsigned count, NiAnimationKey::KeyType type)
{
    const bool populated = keys && count && type != NiAnimationKey::NOINTERP;
    if (populated)
        FnvKeys::VerifyTrack(type);
    if (m_pkKeys != keys || !populated)
        FnvKeys::ReleaseFloat(m_pkKeys);
    m_pkKeys = populated ? keys : nullptr;
    m_uiNumKeys = populated ? count : 0;
    m_eType = populated ? type : NiAnimationKey::NOINTERP;
    m_ucKeySize = populated ? FnvKeys::registry.sizes[type] : 0;
}

void NiFloatData::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    unsigned count;
    FnvStartup::ReadStreamValue(stream, count);
    if (!count) {
        ReplaceAnim(nullptr, 0, NiAnimationKey::NOINTERP);
        return;
    }
    unsigned mode;
    FnvStartup::ReadStreamValue(stream, mode);
    using Read = void* (*)(NiStream&, unsigned);
    using Fill = void (*)(void*, unsigned, unsigned char);
    auto read = FnvKeys::FloatOp<Read>(FnvKeys::Create, mode);
    auto fill = FnvKeys::FloatOp<Fill>(FnvKeys::Fill, mode);
    std::unique_ptr<void, decltype(&FnvKeys::ReleaseFloat)> keys(read(stream, count), FnvKeys::ReleaseFloat);
    fill(keys.get(), count, FnvKeys::registry.sizes[mode]);
    ReplaceAnim(static_cast<TimedAnimationKey*>(keys.get()), count, static_cast<NiAnimationKey::KeyType>(mode));
    keys.release();
}

void NiFloatData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_uiNumKeys);
    if (!m_uiNumKeys)
        return;
    using Save = void (*)(NiStream&, const void*, unsigned);
    auto write = FnvKeys::FloatOp<Save>(FnvKeys::Save, m_eType);
    if (!m_pkKeys || m_ucKeySize != FnvKeys::registry.sizes[m_eType])
        throw std::runtime_error("Invalid NiFloatData key storage");
    FnvStartup::WriteStreamValue(stream, static_cast<unsigned>(m_eType));
    write(stream, m_pkKeys, m_uiNumKeys);
}

bool NiFloatData::IsEqual(NiObject* object) const
{
    if (!object || object->GetRTTI() != GetRTTI())
        return false;
    const auto* other = static_cast<NiFloatData*>(object);
    if (m_uiNumKeys != other->m_uiNumKeys || m_eType != other->m_eType || m_ucKeySize != other->m_ucKeySize)
        return false;
    if (!m_uiNumKeys)
        return true;
    using Compare = bool (*)(const void*, const void*);
    auto equal = FnvKeys::FloatOp<Compare>(FnvKeys::Equal, m_eType);
    const auto* a = reinterpret_cast<const unsigned char*>(m_pkKeys);
    const auto* b = reinterpret_cast<const unsigned char*>(other->m_pkKeys);
    for (unsigned i = 0; i < m_uiNumKeys; ++i, a += m_ucKeySize, b += m_ucKeySize)
        if (!equal(a, b))
            return false;
    return true;
}
