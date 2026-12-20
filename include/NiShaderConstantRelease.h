#pragma once

class NiFixedString;
bool __cdecl NiShaderFactory_RegisterGlobalShaderConstant(const NiFixedString& key, unsigned int type,
                                                         unsigned int size, const void* data);
bool __cdecl NiShaderFactory_ReleaseGlobalShaderConstant(const NiFixedString* key);
