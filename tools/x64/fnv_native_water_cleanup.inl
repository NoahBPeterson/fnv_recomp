// PC 0062e500 / 0061ff30. Remove one matching collidable, keeping
// the target as long as another part of it is still touching the water.
static void RemoveWaterCollidable(WaterZone& zone, TESObjectREFR* ref, void* source)
{
    auto** entry = &zone.targets;
    while (*entry && (*entry)->reference != ref)
        entry = &(*entry)->next;
    if (!*entry)
        return;
    auto* target = *entry;
    auto& contacts = target->contacts;
    for (unsigned i = 0; i < contacts.iSize; ++i)
        if (contacts.pBuffer[i] == source)
        {
            --contacts.iSize;
            if (i != contacts.iSize)
                contacts.pBuffer[i] = contacts.pBuffer[contacts.iSize];
            break;
        }
    if (!contacts.iSize)
    {
        *entry = target->next;
        // 0087e9b0 / 00553380: aligned target storage, not a list-pool node.
        FnvMemory::Free(target);
    }
}

// 0062fc70. Both the deferred and immediate paths use the same payload.
void TESWaterListener::RemoveReferenceFromZone(WaterRecord* record)
{
    auto* zone = record->zone;
    auto* ref = record->reference;
    auto* group = zone ? zone->pGroup : nullptr;
    if (zone)
        RemoveWaterCollidable(*zone, ref, record->source);
    if (record->body)
    {
        SpawnWaterSplash(record->body, static_cast<const TESObjectREFR*>(record->water)->GetPos()->z);
        reinterpret_cast<bhkWorldObject*>(record->body)->iFlags &= ~0x80u;
    }
    auto* contact = static_cast<WaterContactReference*>(ref);
    if (zone)
        ref->SetInZone(zone, false);
    contact->TESObjectREFR_SetUnderwater(0);

    auto* extra = ref->GetExtraData();
    if (group && !extra->GetFirstWaterZone())
        if (auto* zones = extra->GetWaterZoneMap())
            for (unsigned i = 0; i < zones->m_uiHashSize; ++i)
                for (auto* it = zones->m_ppkHashTable[i]; it; it = it->m_pkNext)
                    if (it->m_key->pGroup == group)
                        return;

    if (AILinearTaskThreadManager_ShouldQueue3DTask() && TaskQueueInterface::GetSingleton())
        TaskQueueInterface::GetSingleton()->QueueWaterObjectForRemove(record->water, ref, 0.f);
    else
        g_TES->pWaterSystem->UpdateWaterZone(record->water, ref, 0.f);
}
