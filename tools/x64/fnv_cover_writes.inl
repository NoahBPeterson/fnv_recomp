// PC 009611e0 reads +18 on the combat manager. Other receivers at
// that folded address (including NiAVObject) are not combat maps.
CombatCoverMap* CombatManager::GetCoverMap()
{
    return pCoverMap;
}

// 00825c00 reads the adjacent threat map at +14 on this same manager.
CombatThreatMap* CombatManager::GetThreatMap()
{
    return pThreatMap;
}

// 00995830 checks ownership again after every release. Do not drop
// another thread's recursion or combine the releases into a bulk reset.
void ReleaseOwnedCoverWrites()
{
    while (g_011f1958->GetCoverMap()->IsCurrentThreadWriting())
        g_011f1958->GetCoverMap()->UnlockForWrite();
}
