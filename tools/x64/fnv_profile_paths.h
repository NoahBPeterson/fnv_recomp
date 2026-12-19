#pragma once

namespace FnvStartup {

struct ProfilePaths {
    char personal[260]{};
    char localAppData[260]{};
    char mainIni[260]{};
};

// Directories and INI selection from 0x00876ad0. Never replaces an existing INI.
bool PrepareProfilePaths(const char* installDirectory, const char* documents,
                         const char* localAppData, ProfilePaths& result) noexcept;
bool InitializeProfilePaths(char (&mainIni)[260]) noexcept;

}

char* BSUtilities_GetPersonalPath();
