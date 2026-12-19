#pragma once

#include <cstring>
#include <xmmintrin.h>
#include "hkMatrix3.h"
#include "hkQuaternion.h"
#include "hkVector4.h"

class hkpShape;
class hkReferencedObject;

// 00cf5ea0 / 00ca8c90. Only the two references change width. The PC
// constructor writes the gravity factor as a float; motion stores its high half.
struct alignas(16) hkpRigidBodyCinfo
{
    unsigned m_collisionFilterInfo = 0;
    const hkpShape* m_shape = nullptr;
    hkReferencedObject* m_localFrame = nullptr;
    unsigned char m_collisionResponse = 1, reserved = 0;
    unsigned short m_contactPointCallbackDelay = 0xffff;
    alignas(16) hkVector4 m_position;
    hkQuaternion m_rotation;
    hkVector4 m_linearVelocity, m_angularVelocity;
    hkMatrix3 m_inertiaTensor;
    hkVector4 m_centerOfMass;
    float m_mass = 1.f, m_linearDamping = 0.f, m_angularDamping = .05f;
    float m_gravityFactor = 1.f, m_friction = .5f, m_restitution = .4f;
    float m_maxLinearVelocity = 200.f, m_maxAngularVelocity = 200.f;
    float m_allowedPenetrationDepth = -1.f;
    signed char m_motionType = 1;
    unsigned char m_enableDeactivation = 1;
    signed char m_solverDeactivation = 2, m_qualityType = -1;
    unsigned char m_autoRemoveLevel = 0, m_responseModifierFlags = 0;
    signed char m_numShapeKeysInContactPointProperties = 0;
    unsigned char m_forceCollideOntoPpu = 0;

    hkpRigidBodyCinfo()
    {
        m_position.m_vComponents = m_linearVelocity.m_vComponents =
            m_angularVelocity.m_vComponents = m_centerOfMass.m_vComponents = _mm_setzero_ps();
        const float rotation[] = {0.f, 0.f, 0.f, 1.f};
        static_assert(sizeof(m_rotation) == sizeof(rotation));
        memcpy(&m_rotation, rotation, sizeof(rotation));
        m_inertiaTensor.m_kColumn0.m_vComponents = _mm_setr_ps(1.f, 0.f, 0.f, 0.f);
        m_inertiaTensor.m_kColumn1.m_vComponents = _mm_setr_ps(0.f, 1.f, 0.f, 0.f);
        m_inertiaTensor.m_kColumn2.m_vComponents = _mm_setr_ps(0.f, 0.f, 1.f, 0.f);
    }
};
static_assert(sizeof(hkpRigidBodyCinfo) == (sizeof(void*) == 4 ? 0xc0 : 0xd0));
static_assert(offsetof(hkpRigidBodyCinfo, m_mass) == (sizeof(void*) == 4 ? 0x90 : 0xa0));
static_assert(offsetof(hkpRigidBodyCinfo, m_motionType) == (sizeof(void*) == 4 ? 0xb4 : 0xc4));
