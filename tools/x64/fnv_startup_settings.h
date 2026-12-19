#pragma once

class INISettingCollection;
class Setting;

namespace FnvStartup {

// The PC has a second preferences collection for renderer-owned settings.
INISettingCollection& RendererSettings();
bool ReadRegistrySettings(const char* path) noexcept;
bool WritePreferences() noexcept;

}
