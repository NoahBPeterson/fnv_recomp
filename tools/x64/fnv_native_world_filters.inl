#include "hkpShape.h"

// Default filters, PC 00cbfba0, 00c982a0..00c982d0, 00cbfb90.
hkpCollidableCollidableFilter::~hkpCollidableCollidableFilter() = default;
hkpRayCollidableFilter::~hkpRayCollidableFilter() = default;
hkpShapeCollectionFilter::~hkpShapeCollectionFilter() = default;
hkpRayShapeCollectionFilter::~hkpRayShapeCollectionFilter() = default;
hkpCollisionFilter::hkpCollisionFilter() : m_prepad(0), m_prepad1(0), m_type(HK_FILTER_UNKNOWN) {}

struct hkBoolRet { char m_cBooleanValue; hkBoolRet(bool b) { m_cBooleanValue = (char)b; } };

class hkpNullCollisionFilter final : public hkpCollisionFilter
{
public:
    hkpNullCollisionFilter() { m_type = HK_FILTER_NULL; }
    hkBool IsCollisionEnabled(const hkpCollidable&, const hkpCollidable&) const override { return true; }
    hkBool IsCollisionEnabled(const CollisionAgentContext&, const hkpCdBody&, const hkpCdBody&,
                              const hkpShapeContainer&, hkpShapeKey) const override { return true; }
    hkBool IsCollisionEnabled(const CollisionAgentContext&, const hkpCdBody&, const hkpCdBody&,
                              const hkpShapeContainer&, const hkpShapeContainer&,
                              hkpShapeKey, hkpShapeKey) const override { return true; }
    int FilterAabb(const CollisionAgentContext&, const hkpCdBody&, const hkpCdBody&,
                   const hkpBvTreeShape*, hkAabb&, hkpShapeKey*, int capacity) const override { return capacity; }
    hkBool IsCollisionEnabled(const WorldRayCastInput&, const hkpCollidable&) const override { return true; }
    hkBoolRet IsCollisionEnabled(const ShapeRayCastQuery&, const hkpShapeCollection&,
                                 const hkpShapeContainer&, hkpShapeKey) const override { return true; }
};

class hkpConvexListFilter : public hkReferencedObject
{
public:
    // 00cf6dc0: use list mode for shapes registered as an alternate of type 8.
    virtual int getConvexListCollisionType(const hkpCdBody&, const hkpCdBody& other,
                                           const hkpCollisionInput& input) const
    {
        const unsigned type = static_cast<hkpShapeType>(other.m_shape->m_type);
        if (type >= hkpCollisionDispatcher::HK_MAX_SHAPE_TYPE)
            throw std::out_of_range("invalid collision shape type");
        return (input.m_dispatcher.val()->m_auiAlternateTypeFlags[type] >> 8) & 1;
    }
};

static_assert(sizeof(hkpCollisionDispatcher) == (sizeof(void*) == 4 ? 7760 : 10096));
static_assert(offsetof(hkpCollisionDispatcher, m_aucByteGrid) == (sizeof(void*) == 4 ? 0x1bb0 : 9408));
static_assert(offsetof(hkpCollisionDispatcher, m_pCollisionQualityInfo) == (sizeof(void*) == 4 ? 0x1c20 : 9520));
static_assert(offsetof(hkpCollisionDispatcher, m_fExpectedMaxLinearVelocity) == (sizeof(void*) == 4 ? 7744 : 10088));

void* hkpCollisionDispatcher::operator new(std::size_t size)
{
    return hkReferencedObject::operator new(size);
}
