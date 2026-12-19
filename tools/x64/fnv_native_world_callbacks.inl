#include "hkpWorldDeletionListener.h"

// 00d00370: dispatch backwards, then stably compact nulls. Listeners may
// unregister themselves or other listeners during dispatch.
namespace {
template<class Listener, class Arg>
void NotifyWorld(hkArray<void*>& items, void (Listener::*callback)(Arg*), Arg* arg)
{
    for (int i = items.getSize() - 1; i >= 0; --i) {
        if (auto* listener = static_cast<Listener*>(items[i]))
            (listener->*callback)(arg);
    }
    int out = 0;
    for (int i = 0; i < items.getSize(); ++i)
        if (items[i]) items[out++] = items[i];
    items.m_iElementCount = out;
}
}

void hkpWorldCallbackUtil_fireEntityAdded(hkpWorld* world, hkpEntity* body)
{
    NotifyWorld(world->m_entityListeners, &hkpEntityListener::EntityAddedCallback, body);
}

void hkpWorldCallbackUtil_fireEntityRemoved(hkpWorld* world, hkpEntity* body)
{
    NotifyWorld(world->m_entityListeners, &hkpEntityListener::EntityRemovedCallback, body);
}

void hkpWorldCallbackUtil_fireWorldDeleted(hkpWorld* world)
{
    NotifyWorld(world->m_worldDeletionListeners, &hkpWorldDeletionListener::WorldDeletedCallback, world);
}

void hkpWorldCallbackUtil_fireWorldRemoveAll(hkpWorld* world)
{
    // 00d00f30 calls slot 2, not the deletion callback in slot 1.
    NotifyWorld(world->m_worldDeletionListeners, &hkpWorldDeletionListener::worldRemoveAllCallback, world);
}
