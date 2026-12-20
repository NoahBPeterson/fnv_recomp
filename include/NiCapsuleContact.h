#pragma once

#include "NiCapsuleIntersector.h"

// PC EAEB50 and EAEF80 use the last parameters saved by Pseudodistance.
// In particular the overlap path uses the original, unmoved segment points.
namespace NiCapsuleContact
{
    inline void Translate(NiPoint3& point, NiPoint3 velocity, float time)
    {
        velocity *= time;
        point += velocity;
    }

    inline void Compute(NiIntersector& query, NiPoint3 a, NiPoint3 b, float radius,
                        const NiPoint3& v0, const NiPoint3& v1)
    {
        const bool contact = query.m_eResult == NiIntersector::Contact;
        if (contact)
        {
            Translate(a, v0, query.m_fTime);
            Translate(b, v1, query.m_fTime);
        }
        else
        {
            query.m_kPoint = a;
            query.m_kPoint += b;
            query.m_kPoint *= 0.5f;
            if (a.x == b.x && a.y == b.y && a.z == b.z)
            {
                // PC 011A9484. Only exact coincidence uses +Z.
                query.m_kNormal.x = 0;
                query.m_kNormal.y = 0;
                query.m_kNormal.z = 1;
                return;
            }
        }
        query.m_kNormal.x = b.x - a.x;
        query.m_kNormal.y = b.y - a.y;
        query.m_kNormal.z = b.z - a.z;
        query.m_kNormal.Unitize_004a0c10();
        if (contact)
        {
            query.m_kPoint = a;
            Translate(query.m_kPoint, query.m_kNormal, radius);
        }
    }
}
