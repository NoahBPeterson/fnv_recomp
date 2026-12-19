
#include "menu.h"
#include <cctype>
#include <unordered_map>
#include "../bscore/bs_string_map.inl"

// Instantiate here: the object that owns these maps also owns their pool
// dependency. Core's unrelated maps do not pull in Menu or its allocator.
template class BSStringMap<int>;
template class BSStringMap<MenuValueDescriptor*>;
template class BSStringMap<TileBuildStorage*>;

// PC 011f32f4, 011f34e0 and 011f34f4. The maps own their keys, not
// the XML or template pointers stored in them.
MenuTraitMap& MenuTraits()
{
    static MenuTraitMap traits;
    return traits;
}

// PC 011f3308: integer trait ID -> signed suffix. The contents are not
// exposed as a game object. Callers hold the same lock as for MenuTraits.
static std::unordered_map<int, int>& TraitIndices()
{
    static std::unordered_map<int, int> indices;
    return indices;
}

void SetMenuTraitIndex(int id, int index)
{
    TraitIndices()[id] = index;
}

int MenuTraitIndex(int id)
{
    const auto& indices = TraitIndices();
    auto found = indices.find(id);
    return found == indices.end() ? 0 : found->second;
}

void ClearMenuTraits()
{
    MenuTraits().RemoveAll();
    TraitIndices().clear();
}

BSStringMap<MenuValueDescriptor*>& MenuFiles()
{
    static BSStringMap<MenuValueDescriptor*> files(37);
    return files;
}

BSStringMap<TileBuildStorage*>& ParsedMenus()
{
    static BSStringMap<TileBuildStorage*> parsed(37);
    return parsed;
}

unsigned MenuTraitMap::KeyToHashIndex(const char* key) const
{
    unsigned hash = 0;
    while (*key) {
        const int c = std::tolower(static_cast<unsigned char>(*key++));
        hash = 33 * hash + static_cast<signed char>(c);
    }
    return hash % bucketCount;
}

MenuValueDescriptor* CompressMenuXML(const char* pfileData, unsigned ifileSize)
{
    // One terminator and at most one extra newline per 100001 input bytes.
    const size_t extra = 1 + ifileSize / 100001;
    if (ifileSize > static_cast<size_t>(-1) - extra) {
        return nullptr;
    }
    char* pbuf = new char[ifileSize + extra];
    unsigned int ilinelen = 0;
    bool bnewline = false;
    bool bnewline_now = false;
    bool bcomment = false;
    size_t ipos = 0;
    char c1 = 0;
    char c2 = 0;
    char c3 = 0;
    for (unsigned int a = 0; a < ifileSize && pfileData[a]; a++)
    {
        if (pfileData[a] == '\t' || pfileData[a] == '\n' || pfileData[a] == '\r')
            continue;
        if (bcomment)
        {
            if (c2 == '-' && c1 == '-' && pfileData[a] == '>')
                bcomment = false;
            c3 = c2;
            c2 = c1;
            c1 = pfileData[a];
            continue;
        }
        if (pfileData[a] == ' ')
        {
            if (c1 == ' ' || c1 == '>')
                continue;
        }
        else if (ipos && c1 == ' ' && (pfileData[a] == '<' || pfileData[a] == '>'))
        {
            ipos--;
        }
        else if (ipos >= 2 && c2 == ' ' && c1 == '/' && pfileData[a] == '>')
        {
            ipos--;
            pbuf[ipos - 1] = '/';
        }
        else if (c3 == '<' && c2 == '!' && c1 == '-' && pfileData[a] == '-')
        {
            c3 = c2 = c1 = 0;
            ipos -= 3;
            bcomment = true;
            continue;
        }
        if (ilinelen > 100000)
        {
            if (bnewline && pfileData[a] == '>')
                bnewline_now = true;
            else if (c1 == '<' && pfileData[a] == '/')
                bnewline = true;
        }
        pbuf[ipos] = pfileData[a];
        ipos++;
        c3 = c2;
        c2 = c1;
        c1 = pfileData[a];
        ilinelen++;
        if (bnewline_now)
        {
            bnewline = false;
            bnewline_now = false;
            pbuf[ipos] = '\n';
            ipos++;
            ilinelen = 0;
        }
    }
    pbuf[ipos] = 0;
    return new MenuValueDescriptor(static_cast<unsigned int>(ipos), pbuf);
}
