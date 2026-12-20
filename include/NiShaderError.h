#pragma once

// One variadic PC reporter; the format arguments include both HRESULTs and pointers.
int __cdecl NiShaderFactory_ReportError(int error, int recoverable, const char* format, ...);
