#include "fnv_collision_factory.h"

static hkpCollisionAgent* DefaultWorldAgent(const hkpCdBody&, const hkpCdBody&,
                                            const CollisionAgentContext&, hkpContactMgr*)
{
    return hkpNullAgent_getNullAgent();
}
// The manager creation paths remain separate; reporting a contact is not
// equivalent to applying a constraint or ignoring the contact.
class SimpleContactFactory final : public hkpContactMgrFactory
{
public:
    explicit SimpleContactFactory(hkpWorld& world) : world(world) {}
    hkpContactMgr* createContactMgr(const hkpCollidable&, const hkpCollidable&,
                                    const hkpCollisionInput&) override;
    hkpWorld& world;
};
class ReportContactFactory final : public hkpContactMgrFactory
{
public:
    explicit ReportContactFactory(hkpWorld& world) : world(world) {}
    hkpContactMgr* createContactMgr(const hkpCollidable&, const hkpCollidable&,
                                    const hkpCollisionInput&) override;
    hkpWorld& world;
};

hkpContactMgrFactory* CreateNullContactMgrFactory();

namespace {
template<class T> struct ScopedReference
{
    T* object;
    ~ScopedReference() { if (object) object->hkReferencedObject::removeReference(); }
};

void SetupContactMgrFactories(hkpCollisionDispatcher& dispatcher, hkpWorld& world)
{
    ScopedReference<SimpleContactFactory> simple{FnvHavok::Own(new SimpleContactFactory(world))};
    ScopedReference<ReportContactFactory> report{FnvHavok::Own(new ReportContactFactory(world))};
    ScopedReference<hkpContactMgrFactory> none{CreateNullContactMgrFactory()};
    dispatcher.SetContactMgrFactory(simple.object, 1);
    dispatcher.SetContactMgrFactory(report.object, 2);
    dispatcher.SetContactMgrFactory(none.object, 3);
}
}
