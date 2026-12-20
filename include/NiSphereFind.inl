#include "NiSphereBV.h"
#include "NiVolumeQueries.h"
#include "NiTriangleContact.h"
#include <cfloat>
#include <cmath>

// @fnv 0x00eabb20
// pdb: NiSphereBV::SphereSphereFindIntersect
bool __cdecl IntersectSpheres(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    const auto& a = static_cast<const NiSphereBV&>(first).m_kSphere;
    const auto& b = static_cast<const NiSphereBV&>(second).m_kSphere;
    const auto center = [](const NiSphere& sphere) {
        NiPoint3 c;
        c.x = sphere.m_kCenter;
        c.y = sphere.y;
        c.z = sphere.z;
        return c;
    };
    const NiPoint3 c0 = center(a), c1 = center(b);
    const NiPoint3 motion = NiCollision::Difference(v1, v0);
    const NiPoint3 delta = NiCollision::Difference(c1, c0);
    const float speed2 = motion.DotProduct(motion);
    const float dist2 = delta.DotProduct(delta);
    const float radius = a.m_fRadius + b.m_fRadius;
    const float radius2 = radius * radius;
    if (speed2 > 0)
    {
        const float approach = delta.DotProduct(motion);
        if (approach <= 0)
        {
            // Unlike Test, the end-of-interval check has a tolerance
            // (0101DAE8), and even a passing endpoint must pass the quadratic.
            if (!(approach >= -double(time) * speed2))
            {
                const double end2 = time * (double(time) * speed2 + 2.0 * approach) + dist2;
                if (!(end2 <= double(radius2) + 1.0e-5f))
                    return false;
            }
            const float gap = dist2 - radius2;
            const float discriminant = static_cast<float>(double(approach) * approach - double(speed2) * gap);
            if (!(discriminant >= 0))
                return false;

            if (gap <= 0)
            {
                contactTime = 0;
                point = c0;
                point += c1;
                point *= 0.5f;
                if (calcNormals)
                {
                    if (dist2 > FLT_EPSILON)
                    {
                        normal0 = delta;
                        normal0.Unitize_004a0c10();
                    }
                    else
                    {
                        // 011A946C: the first identity axis.
                        normal0.x = 1;
                        normal0.y = normal0.z = 0;
                    }
                    normal1 = normal0;
                    normal1 *= -1;
                }
                return true;
            }

            // EABDA5: the CRT square root is stored as a float before
            // adding the approach term and dividing by the squared speed.
            const float root = static_cast<float>(std::sqrt(double(discriminant)));
            contactTime = static_cast<float>(-(double(root) + approach) / speed2);
            if (contactTime < 0)
                contactTime = 0;
            else if (contactTime > time)
                contactTime = time;

            NiPoint3 separation = motion;
            separation *= contactTime;
            separation += delta;
            NiPoint3 offset = separation;
            offset *= a.m_fRadius / radius;
            NiPoint3 travel = v0;
            travel *= contactTime;
            point = c0;
            point += travel;
            point += offset;
            if (calcNormals)
            {
                normal0 = separation;
                normal0.Unitize_004a0c10();
                normal1 = normal0;
                normal1 *= -1;
            }
            return true;
        }
    }

    if (!(dist2 <= radius2))
        return false;

    // EABF7B: stationary or separating overlap. Both normals are written
    // even when not requested. Ties put the contact on the second sphere.
    contactTime = 0;
    const bool onFirst = v1.DotProduct(v1) > v0.DotProduct(v0);
    NiPoint3& normal = onFirst ? normal0 : normal1;
    NiPoint3& opposite = onFirst ? normal1 : normal0;
    normal = onFirst ? delta : NiCollision::Difference(c0, c1);
    normal.Unitize_004a0c10();
    NiPoint3 offset = normal;
    offset *= onFirst ? a.m_fRadius : b.m_fRadius;
    point = onFirst ? c0 : c1;
    point += offset;
    opposite = normal;
    opposite *= -1;
    return true;
}
