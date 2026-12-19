#pragma once

#include "Setting.h"

#define FNV_SETTING(address, collection, key, value) extern Setting g_##address;
#include "fnv_settings_catalog.inl"
#undef FNV_SETTING
