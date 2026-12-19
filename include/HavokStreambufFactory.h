#pragma once

class hkFileSystem;

namespace FnvHavok {
// The caller transfers the factory's initial reference to the base system.
hkFileSystem* CreateGameFileSystem();
void ReplaceFileSystem(hkFileSystem* replacement);
}
