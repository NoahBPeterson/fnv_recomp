#pragma once

#include <cstdio>
#include <cstdint>

namespace FnvOei {
// The PC Gamebryo stream layer sends file transfers to one serialized worker.
// Calls before system startup or after it has shut down are synchronous.
bool Start() noexcept;
void Stop() noexcept;
bool Running() noexcept;
unsigned long WorkerId() noexcept;
int Seek(std::FILE* file, std::int64_t offset, int origin) noexcept;
size_t Read(void* out, size_t bytes, std::FILE* file) noexcept;
size_t Write(const void* data, size_t bytes, std::FILE* file) noexcept;
}
