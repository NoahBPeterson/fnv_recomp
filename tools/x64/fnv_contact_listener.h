#pragma once
#include "bhkContactListener.h"
#include "fnv_contact_queue.h"

class FOCollisionListener;
FOCollisionListener* FOCollisionListener_GetSingleton();
class bhkWorld;
void RegisterCollisionListener(bhkWorld*, hkpContactListener*);

// 00453720 / 00623430. The world keeps a listener pointer; TES drains
// exactly that object's embedded list after the physics update.
class FOCollisionListener final : public bhkContactListener
{
    friend FOCollisionListener* FOCollisionListener_GetSingleton();
    FOCollisionListener();
    struct Impact;
    FnvContact::Pending<Impact> requests;
public:
    ~FOCollisionListener() override;
    void vf04(GPContact*) override;
    void ProcessRequests();
};
static_assert(sizeof(FOCollisionListener) == 3 * sizeof(void*));
