// 0x005f38d0, PC prefix tables 0x01197794 and 0x011977a4.
// Do not parse the directory name or match a prefix inside a filename.
void TESAnimGroup::ParseAnimationGroupFilename(const char* path, ANIM_GROUP_MOVE_ENUM& move,
                                               ANIM_GROUP_WEAPON_ENUM& group, bool& armor)
{
    move = ANIM_GROUP_MOVE_ENUM_AGM_NONE;
    group = ANIM_GROUP_WEAPON_ENUM_AGW_NONE;
    armor = false;
    const char* name = nullptr;
    for (auto p = path; p && *p; ++p)
        if (*p == '\\' || *p == '/')
            name = p + 1;
    if (!name)
        return;

    const auto consume = [&name](const char* prefix) {
        auto p = name;
        for (; *prefix; ++prefix, ++p)
        {
            const auto c = *p >= 'a' && *p <= 'z' ? *p - 'a' + 'A' : *p;
            if (c != *prefix)
                return false;
        }
        name = p;
        return true;
    };
    armor = consume("PA");
    static constexpr const char* movement[] = {"", "SNEAK", "SWIM", "FLY"};
    static constexpr const char* groups[] = {"", "H2H", "1HM", "2HM", "1HP", "2HR", "2HA",
                                             "2HH", "2HL", "1GT", "1MD", "1LM"};
    for (unsigned i = 1; i < 4; ++i)
        if (consume(movement[i]))
        {
            move = static_cast<ANIM_GROUP_MOVE_ENUM>(i);
            break;
        }
    for (unsigned i = 1; i < 12; ++i)
        if (consume(groups[i]))
        {
            group = static_cast<ANIM_GROUP_WEAPON_ENUM>(i);
            break;
        }
}

void __cdecl TESAnimGroup_ParseAnimGroupFilename(const char* path, unsigned* move, unsigned* group, bool* armor)
{
    ANIM_GROUP_MOVE_ENUM motion;
    ANIM_GROUP_WEAPON_ENUM bucket;
    TESAnimGroup::ParseAnimationGroupFilename(path, motion, bucket, *armor);
    *move = motion;
    *group = bucket;
}
