#include "fnv_shader_attributes.h"

namespace {
const NiRTTI kSCM("NiSCMExtraData", &kExtra);
}

NiSCMExtraData::NiSCMExtraData(unsigned vertices, unsigned pixels)
{
    SetName(NiFixedString("__NDL_SCMData"));
    capacity[0] = vertices;
    capacity[2] = pixels;
    auto v = std::make_unique<Entry[]>(vertices);
    if (pixels)
        entries[2] = new Entry[pixels]{};
    if (vertices)
        entries[0] = v.release();
}

NiSCMExtraData::~NiSCMExtraData()
{
    delete[] entries[0];
    delete[] entries[2];
}

const NiRTTI* NiSCMExtraData::GetRTTI() const { return &kSCM; }
void NiSCMExtraData::Reset() { cursor[0] = cursor[2] = 0; }

// 00e80640 appends or repairs a missed binding at the current cursor.
void NiSCMExtraData::Add(unsigned reg, unsigned pass, unsigned lane, NiExtraData* value, bool global)
{
    if (lane >= 3 || cursor[lane] >= capacity[lane] || !value)
        return;
    entries[lane][cursor[lane]++] = {((global ? 0xffu : pass) << 16) | reg, value};
}

// 00e81b60 compares the incoming pass verbatim, including 255. A miss
// does not consume the next slot. Empty slots have a null data pointer.
NiExtraData* NiSCMExtraData::Find(unsigned reg, unsigned pass, unsigned lane, bool)
{
    if (lane >= 3 || cursor[lane] >= capacity[lane])
        return nullptr;
    const Entry& candidate = entries[lane][cursor[lane]];
    if (!candidate.data || candidate.key != ((pass << 16) | reg))
        return nullptr;
    ++cursor[lane];
    return candidate.data;
}

// PC MapAttributeValue (00e83840). The scratch area is consumed immediately
// by SetConstant. Separate scratch per thread avoids clobbering another draw.
const void* FnvShader::AttributeValue(unsigned flags, NiExtraData* extra)
{
    if (!extra)
        return nullptr;
    static thread_local unsigned boolean;
    static thread_local unsigned integers[4];
    static thread_local float values[12];
    const auto type = flags & 255u;
    if (type == 1) {
        auto* b = dynamic_cast<NiBooleanExtraData*>(extra);
        if (!b)
            return nullptr;
        boolean = b->m_bValue;
        return &boolean;
    }
    if (type == 3) {
        auto* i = dynamic_cast<NiIntegerExtraData*>(extra);
        if (!i)
            return nullptr;
        std::fill_n(integers, 4, static_cast<unsigned>(i->m_iValue));
        return integers;
    }
    if (type == 4) {
        auto* f = dynamic_cast<NiFloatExtraData*>(extra);
        if (!f)
            return nullptr;
        std::fill_n(values, 4, f->m_fValue);
        return values;
    }
    if (type == 7 || type == 10) {
        if (auto* color = dynamic_cast<NiColorExtraData*>(extra)) {
            std::memcpy(values, &color->m_kColorA, 4 * sizeof(float));
            return values;
        }
        if (auto* vector = dynamic_cast<VectorData*>(extra)) {
            std::copy_n(vector->data.begin(), 4, values);
            return values;
        }
    }
    if (type < 5 || type > 9)
        return nullptr;
    auto* array = dynamic_cast<NiFloatsExtraData*>(extra);
    constexpr unsigned counts[] = {2, 3, 4, 9, 16};
    if (!array || !array->m_pfValue || array->m_uiSize < counts[type - 5])
        return nullptr;
    const auto* data = array->m_pfValue;
    if (type == 9)
        return data;
    if (type == 8) {
        for (unsigned row = 0; row < 3; ++row) {
            std::copy_n(data + 3 * row, 3, values + 4 * row);
            values[4 * row + 3] = 0;
        }
    } else {
        values[0] = data[0];
        values[1] = data[1];
        values[2] = type == 5 ? data[0] : data[2];
        values[3] = type == 5 ? data[1] : type == 6 ? 1.f : data[3];
    }
    return values;
}
