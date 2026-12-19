#pragma once

#include "../bscore/bs_string_map.h"
#include "../../include/BSStringT.h"
#include "../../include/NiFixedString.h"
#include "../../include/TileTextTable.h"
#include "../bscore/bs_pooled_pointer_list.h"

class MenuValueDescriptor
{
public:
    unsigned int length;
    char* data;
    MenuValueDescriptor(unsigned int size, char* bytes) : length(size), data(bytes) {}
    MenuValueDescriptor(const MenuValueDescriptor&) = delete;
    ~MenuValueDescriptor();
};

class Tile__TileTemplateItem
{
public:
    int kind;
    float value;
    BSStringT<char> text;
    union { int integer; class Tile* tile; };
    unsigned int line;
};
class TileBuildStorage;
class Tile__TileTemplate
{
public:
    NiFixedString name;
    TileBuildStorage* owner;
    BSPooledPointerList<Tile__TileTemplateItem> items;
    Tile__TileTemplate(const char* name, TileBuildStorage* owner);
    Tile__TileTemplate(const Tile__TileTemplate&) = delete;
    ~Tile__TileTemplate();
    void Clear();
    void AddPair(int command, const char* text, unsigned line, bool preserve);
    void Append(Tile__TileTemplateItem* item);
    Tile__TileTemplateItem* PopTail();
};

class TileBuildStorage
{
public:
    struct Link { Tile__TileTemplate* item; Link* next; };
    Tile__TileTemplate* current;
    Link templates;
    Tile__TileTemplate* subTemplate;
    bool ownsTemplates;

    TileBuildStorage();
    TileBuildStorage(const TileBuildStorage&) = delete;
    ~TileBuildStorage();
    void SetTemplate(Tile__TileTemplate* value);
    Tile__TileTemplate* Active() const { return subTemplate ? subTemplate : current; }
    Tile__TileTemplate* FindTemplateByName(const char* name);
    Tile__TileTemplate* NewSubTemplate(const char* name);
};

class MenuTraitMap final : public BSStringMap<int>
{
public:
    MenuTraitMap() : BSStringMap(257) {}
    unsigned KeyToHashIndex(const char* key) const override;
};

MenuTraitMap& MenuTraits();
int __cdecl Tile_GetExtraDataFromTraitName(const char* name);
void SetMenuTraitIndex(int id, int index);
int MenuTraitIndex(int id);
void ClearMenuTraits();
BSStringMap<MenuValueDescriptor*>& MenuFiles();
BSStringMap<TileBuildStorage*>& ParsedMenus();
MenuValueDescriptor* Menu_GetXML(const char* filename, bool add);
MenuValueDescriptor* CompressMenuXML(const char* data, unsigned size);
bool Tile_InsertIncludedFiles(MenuValueDescriptor* file);
void Tile_DeleteGlobalItems();
namespace fnv_00a00c20 {
Tile* __cdecl Tile_CreateByID(int type);
}
namespace fnv_00a01e20 {
TileBuildStorage* Tile_ParseFile(const char* name, const char* data, unsigned size);
}

static_assert(sizeof(MenuValueDescriptor) == 2 * sizeof(void*), "XML buffer");
static_assert(sizeof(Tile__TileTemplate) == 5 * sizeof(void*), "template");
static_assert(sizeof(TileBuildStorage) == 5 * sizeof(void*), "template owner");
