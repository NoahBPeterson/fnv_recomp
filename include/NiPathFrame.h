#pragma once

#include "NiMatrix3.h"
#include "NiPosData.h"
#include "NiTransformKeys.h"
#include "fnv_animation_keys.h"
#include <cmath>

// 00A277C0 returns the tangent first, not the sampled position.
void __cdecl ComputeFrenetFrame(float time, const NiAnimationKey* first, const NiAnimationKey* second,
                                NiAnimationKey::KeyType type, NiPoint3& tangent, NiPoint3& normal,
                                NiPoint3& binormal, float& curvature);

namespace NiPathFrame
{
    using Callback = void (__cdecl*)(float, const NiAnimationKey*, const NiAnimationKey*, void*);

    inline NiPoint3 Sample(const NiPosData* path, unsigned i, unsigned j, float t, FnvKeys::Operation op)
    {
        const auto type = path ? path->m_eType : NiAnimationKey::NOINTERP;
        const auto* keys = path ? reinterpret_cast<const unsigned char*>(path->m_pkKeys) : nullptr;
        const FnvKeys::View<Callback> callback{op, NiAnimationKey::POSKEY * FnvKeys::Modes};
        NiPoint3 value;
        callback[type](t, keys ? reinterpret_cast<const NiAnimationKey*>(keys + i * path->m_ucKeySize) : nullptr,
                       keys ? reinterpret_cast<const NiAnimationKey*>(keys + j * path->m_ucKeySize) : nullptr, &value);
        return value;
    }

    inline float Speed(const NiPosData* path, unsigned first, unsigned second, float time)
    {
        const auto v = Sample(path, first, second, time, FnvKeys::Derivative1);
        return std::sqrt(v.Dot(v));
    }

    // A3E680 and A4A6A0 use identical single-precision quadrature tables
    // (011A8538 / 011A854C and 011A8B2C / 011A8B40, respectively).
    template<class Track>
    inline float Length(Track& track, unsigned first, unsigned second, float time)
    {
        static constexpr float weights[] = {0x1.e539ecp-4f, 0x1.ea1da2p-3f, 0x1.234568p-2f, 0x1.ea1da2p-3f, 0x1.e539ecp-4f};
        static constexpr float nodes[] = {0x1.804990p-5f, 0x1.d89b80p-3f, 0.5f, 0x1.89d920p-1f, 0x1.e7fb66p-1f};
        float sum = 0.0f;
        for (unsigned i = 0; i < 5; ++i)
            sum += track.PathSpeed(first, second, nodes[i] * time) * weights[i];
        return sum * time;
    }

    // The two percent lookups do the same 32-step refinement with a
    // double-precision correction. The caller owns the cached segment.
    template<class Track>
    inline void Percent(Track& track, const NiPosData* data, float total, const float* lengths,
                        float fPercent, unsigned& uiI1, unsigned& uiI2, float& fNormTime)
    {
        const unsigned uiNumKeys = data ? data->m_uiNumKeys : 0;
        if (fPercent == 0.0f)
        {
            uiI1 = 0;
            uiI2 = 1;
            fNormTime = 0.0f;
            return;
        }
        if (fPercent < 0.0f)
            fPercent = (float)std::fmod(fPercent, 1.0f) + 1.0f;
        if (fPercent == 1.0f)
        {
            uiI1 = uiNumKeys - 2;
            uiI2 = uiNumKeys - 1;
            fNormTime = 1.0f;
            return;
        }
        if (fPercent > 1.0f)
            fPercent = (float)std::fmod(fPercent, 1.0f);

        float fTargetDistance = fPercent * total;
        float fAccumulatedDistance = 0.0f;
        float fLocalTime = 0.0f;
        unsigned int i1 = 0, i2 = 1;
        for (; i1 < uiNumKeys - 1; i1++, i2++)
        {
            if (fTargetDistance <= lengths[i2])
            {
                fAccumulatedDistance = fTargetDistance - lengths[i1];
                fLocalTime = fAccumulatedDistance / (lengths[i2] - lengths[i1]);
                break;
            }
        }
        for (int it = 0; it < 32; it++)
        {
            float fError = track.PathLength(i1, i2, fLocalTime) - fAccumulatedDistance;
            if (std::fabs(fError) <= 0.0001f)
                break;
            fLocalTime = (float)(fLocalTime - static_cast<double>(fError) / track.PathSpeed(i1, i2, fLocalTime));
        }
        uiI1 = i1;
        uiI2 = i2;
        fNormTime = fLocalTime;
    }

    struct BankFactor
    {
        float value;
        unsigned initialized;

        float Get()
        {
            if (!(initialized & 1))
            {
                initialized |= 1;
                value = 0x1.45f306p+0f; // PC 01097304, 3FA2F983
            }
            return value;
        }
    };

    // A3DE50 and A49E70 use the same basis, but separate banking caches.
    struct Settings
    {
        unsigned short flags;
        float smoothing;
        short axis;
        int bankDirection;
        float bankAngle;
        float maxCurvature;
    };

    inline void Calculate(const NiPosData* path, unsigned i, unsigned j, float t,
                          const Settings& params, BankFactor& bankFactor, NiMatrix3& result)
    {
        if (!path || path->m_uiNumKeys < 2)
        {
            result = NiMatrix3::IDENTITY;
            return;
        }
        const auto last = path->m_uiNumKeys - 1;
        auto key = [path](unsigned n) {
            return path->m_pkKeys->GetKeyAtIndex(n, path->m_ucKeySize);
        };
        NiPoint3 tangent, normal, binormal;
        float curvature;
        ComputeFrenetFrame(t, key(i), key(j), path->m_eType, tangent, normal, binormal, curvature);

        NiPoint3 x = tangent, y, z;
        if (params.flags & 4)
        {
            const float width = params.smoothing;
            const bool wrap = !(params.flags & 2);
            // Smooth normals and curvature across a joint, retaining the tangent at t.
            auto smooth = [&](float here, unsigned adjacent, float there, float weight, float otherWeight) {
                NiPoint3 scratch, other;
                float otherCurvature;
                ComputeFrenetFrame(here, key(i), key(j), path->m_eType, scratch, normal, binormal, curvature);
                ComputeFrenetFrame(there, key(adjacent), key(adjacent + 1), path->m_eType,
                                   scratch, other, binormal, otherCurvature);
                normal *= weight;
                other *= otherWeight;
                normal += other;
                normal.Unitize_004a0c10();
                curvature = weight * curvature + otherWeight * otherCurvature;
                binormal = tangent.Cross(normal);
            };
            if (width != 0.0f)
            {
                if (t >= 1.0f - width)
                {
                    const unsigned next = wrap && j == last ? 0 : j;
                    if (next < last)
                    {
                        const float weight = (width + (1.0f - t)) / (2.0f * width);
                        smooth(1.0f - width, next, width, weight, 1.0f - weight);
                    }
                }
                else if (t <= width)
                {
                    const unsigned previous = wrap && i == 0 ? last : i;
                    if (previous)
                    {
                        const float weight = (width - t) / (2.0f * width);
                        smooth(width, previous - 1, 1.0f - width, 1.0f - weight, weight);
                    }
                }
            }
            y = normal;
            y *= -1.0f;
            z = binormal;
            z *= -1.0f;
        }
        else
        {
            y = NiPoint3::UNIT_Z.CrossProduct(tangent);
            z.x = tangent.y * y.z - tangent.z * y.y;
            z.y = tangent.z * y.x - tangent.x * y.z;
            z.z = tangent.x * y.y - tangent.y * y.x;
        }

        if (params.flags & 0x40)
        {
            x *= -1.0f;
            y *= -1.0f;
        }
        if (params.axis == 1 || params.axis == 2)
        {
            auto& column = params.axis == 1 ? y : z;
            const auto original = x;
            x = column;
            x *= -1.0f;
            column = original;
        }
        NiMatrix3 basis(x, y, z);
        if (params.flags & 8)
        {
            const float factor = bankFactor.Get();
            float angle = float(params.bankDirection) * params.bankAngle;
            if (curvature < params.maxCurvature)
            {
                const float ratio = curvature / params.maxCurvature;
                angle *= factor * static_cast<float>(std::atan(static_cast<double>(ratio)));
            }
            NiMatrix3 bank;
            bank.MakeRotation(angle, tangent.x, tangent.y, tangent.z);
            basis = bank * basis;
        }
        result = basis;
    }
}
