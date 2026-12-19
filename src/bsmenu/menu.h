// bsmenu/menu.h: declares MenuValueDescriptor
#ifndef FNV_BSMENU_MENU_H
#define FNV_BSMENU_MENU_H
#include "menu_decls.h"
#include "menu_storage.h"
// @fnv 0x00a0be70
// pdb: XMLStorage::~XMLStorage | Tile.obj | debug, object-file run extension, low
MenuValueDescriptor::~MenuValueDescriptor()
{
    delete[] data;
}
#endif
