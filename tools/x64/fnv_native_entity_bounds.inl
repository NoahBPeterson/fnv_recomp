void AllocateChildBounds(hkpCollidableBoundingVolumeData&, int);
void hkpCollidable_freeBoundingVolumeData(hkpCollidableBoundingVolumeData&);

// 00c9c040: use the live dispatcher and a native pointer to each array.
void hkpEntity_updateBoundingVolume(hkpEntity* self, hkpWorld* world, const hkpShape* shape)
{
    auto& bounds = self->m_kCollidable.m_boundingVolumeData;
    hkpCollidable_freeBoundingVolumeData(bounds);
    if (!world || !shape) return;
    auto* dispatcher = static_cast<hkpCollisionDispatcher*>(world->m_collisionDispatcher);
    const auto type = static_cast<hkpShapeType>(shape->m_type);
    if (unsigned(type) >= hkpCollisionDispatcher::HK_MAX_SHAPE_TYPE) return;
    const unsigned flags = dispatcher->m_auiAlternateTypeFlags[type];
    const auto motion = static_cast<hkpMotion::MotionType>(self->m_motion.m_type);
    if (!(flags & 0x80) && (!(flags & 0x100) || motion == 4 || motion == 5)) return;
    AllocateChildBounds(bounds, shape->GetShapeContainer()->GetNumChildShapes());
    if (motion == 5) synchronizeEntity(self);
}
