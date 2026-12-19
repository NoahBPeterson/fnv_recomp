#pragma once

#include <emmintrin.h>

// Keep the packed 8-byte record layout while evaluating the old MMX
// operations in the low half of an SSE2 register.
namespace fnv_x64
{
inline __m128i load_mmx(__m64 value)
{
    return _mm_loadl_epi64(reinterpret_cast<const __m128i*>(&value));
}

inline __m64 store_mmx(__m128i value)
{
    __m64 result;
    _mm_storel_epi64(reinterpret_cast<__m128i*>(&result), value);
    return result;
}

inline __m64 mmx_zero() { return store_mmx(_mm_setzero_si128()); }
inline __m64 mmx_set32(int hi, int lo) { return store_mmx(_mm_set_epi32(0, 0, hi, lo)); }
inline __m64 mmx_add16(__m64 a, __m64 b) { return store_mmx(_mm_add_epi16(load_mmx(a), load_mmx(b))); }
inline __m64 mmx_sub16(__m64 a, __m64 b) { return store_mmx(_mm_sub_epi16(load_mmx(a), load_mmx(b))); }
inline __m64 mmx_eq16(__m64 a, __m64 b) { return store_mmx(_mm_cmpeq_epi16(load_mmx(a), load_mmx(b))); }
inline __m64 mmx_gt16(__m64 a, __m64 b) { return store_mmx(_mm_cmpgt_epi16(load_mmx(a), load_mmx(b))); }
inline __m64 mmx_and(__m64 a, __m64 b) { return store_mmx(_mm_and_si128(load_mmx(a), load_mmx(b))); }
inline __m64 mmx_unpack16(__m64 a, __m64 b) { return store_mmx(_mm_unpacklo_epi16(load_mmx(a), load_mmx(b))); }
inline __m64 mmx_unpack32(__m64 a, __m64 b) { return store_mmx(_mm_unpacklo_epi32(load_mmx(a), load_mmx(b))); }
inline __m64 mmx_shift_right16(__m64 value, int count)
{
    return store_mmx(_mm_srl_epi16(load_mmx(value), _mm_cvtsi32_si128(count)));
}
inline __m64 mmx_shift_left16(__m64 value, int count)
{
    return store_mmx(_mm_sll_epi16(load_mmx(value), _mm_cvtsi32_si128(count)));
}
inline __m64 mmx_shift_right64(__m64 value, int count)
{
    return store_mmx(_mm_srl_epi64(load_mmx(value), _mm_cvtsi32_si128(count)));
}
}
