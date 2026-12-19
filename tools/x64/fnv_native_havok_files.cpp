// Game services installed after Havok's default stdio service (PC 0x00624bf0).
#include "HavokStreambufFactory.h"
#include "fnv_native_havok_ref.h"
#include "hkFileSystem.h"
#include "hkStreamReader.h"
#include "hkStreamWriter.h"
#include "BSFile.h"

#include <memory>

namespace {
constexpr unsigned StreamBufferSize = 0x4000;

class GameReader final : public hkStreamReader {
public:
    // PC 0x00626000 sets the ownership flag but leaves the file slot
    // uninitialized. Bind the supplied filename to a native read-only BSFile.
    explicit GameReader(const char* path)
        : file_(new BSFile(path, NiFile::READ_ONLY, StreamBufferSize, false)) {}

    hkBool isOk() const override { return file_->Good(); }
    int read(void* buffer, int bytes) override
    {
        if (!buffer || bytes <= 0 || !isOk())
            return 0;
        return static_cast<int>(file_->Read(buffer, static_cast<unsigned>(bytes)));
    }

    // The PC game reader inherits the unsupported base operations here.
    hkBool markSupported() const override { return false; }
    hkResult setMark(int) override { return HK_FAILURE; }
    hkResult rewindToMark() override { return HK_FAILURE; }
    hkBool seekTellSupported() const override { return false; }
    hkResult seek(int, int) override { return HK_FAILURE; }
    int tell() const override { return -1; }

private:
    std::unique_ptr<BSFile> file_;
};

class GameWriter final : public hkStreamWriter {
public:
    // PC 0x006261a0: mode 1, 16 KiB buffer, binary.
    explicit GameWriter(const char* path)
        : file_(new BSFile(path, NiFile::WRITE_ONLY, StreamBufferSize, false)) {}

    hkBool isOk() const override { return file_->Good(); }
    int write(const void* buffer, int bytes) override
    {
        if (!buffer || bytes <= 0 || !isOk())
            return 0;
        return static_cast<int>(file_->WriteFromBuffer(buffer, static_cast<unsigned>(bytes)));
    }
    void flush() override { if (isOk()) file_->Flush(); }

private:
    std::unique_ptr<BSFile> file_;
};

// PC 0x0104dea4 uses the base directory-list failure, not stdio enumeration.
class HavokStreambufFactory final : public hkFileSystem {
public:
    hkStreamReader* OpenReader(const char* path) override
    {
        return FnvHavok::Own(new GameReader(path));
    }
    hkStreamWriter* OpenWriter(const char* path) throw() override
    {
        try { return FnvHavok::Own(new GameWriter(path)); }
        catch (const std::bad_alloc&) { return nullptr; }
    }
};
}

hkFileSystem* FnvHavok::CreateGameFileSystem()
{
    return Own(new HavokStreambufFactory);
}
