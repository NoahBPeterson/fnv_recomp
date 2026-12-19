#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct IDirect3DDevice9;

namespace FnvMovie {
struct Frame {
    unsigned width = 0;
    unsigned height = 0;
    std::int64_t ptsMicroseconds = 0;
    std::vector<unsigned char> bgra;
};
struct Audio {
    unsigned rate = 0;
    unsigned channels = 0;
    std::vector<std::int16_t> pcm;
};

// A file-only Bink 1 decoder. Read() may return either stream, EOF, or
// a checked error; no whole-movie allocation or 32-bit DLL dependency.
class Decoder {
public:
    enum class Result { Video, Sound, End, Error };
    Decoder();
    ~Decoder();
    Decoder(const Decoder&) = delete;
    Decoder& operator=(const Decoder&) = delete;
    bool Open(const wchar_t* path, std::string& error);
    Result Read(Frame&, Audio&, std::string& error);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

struct Rect { long left, top, right, bottom; };
Rect Layout(unsigned width, unsigned height, unsigned movieWidth, unsigned movieHeight, bool letterbox);
std::vector<std::string> SplitSequence(const char* names);

class Presenter {
public:
    Presenter();
    ~Presenter();
    Presenter(const Presenter&) = delete;
    Presenter& operator=(const Presenter&) = delete;
    // Upload to the implicit D3D9 back buffer, optionally present it.
    long Draw(IDirect3DDevice9*, const Frame&, bool letterbox, bool present = true);
    void Reset() noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

struct Environment {
    IDirect3DDevice9* device = nullptr; // borrowed until Start()
    void* context = nullptr;
    bool (*tryRenderLock)(void*) noexcept = nullptr;
    void (*unlockRender)(void*) noexcept = nullptr;
    void (*beginAudio)(void*, bool muteWorld, bool pauseMusic) = nullptr;
    void (*endAudio)(void*, bool muteWorld, bool pauseMusic) = nullptr;
    bool (*skipRequested)(void*) noexcept = nullptr;
    // For synchronous playback or the fallback on a non-multithreaded
    // device only. Dispatches the owning window's messages.
    bool (*pumpWindow)(void*) noexcept = nullptr;
};

struct Options {
    bool letterbox = false;
    bool skippable = true;
    bool muteWorld = false;
    bool pauseMusic = false;
    bool loop = false;
    bool audioOutput = true;
    bool allowOwnerThread = true;
    float skipAfterSeconds = 0.0f;
    int priority = 0;
};
enum class Outcome { Idle, Running, Completed, Skipped, Interrupted, Failed };

struct Statistics {
    Outcome outcome = Outcome::Idle;
    unsigned frames = 0;
    std::uint64_t audioSamples = 0;
    std::string error;
};

// Each job owns the file, decoder, audio buffers, and D3D references. On a
// multithreaded device Start() waits only for the first file to open, and
// Wait() joins. Otherwise Wait() runs the queued job on the owning thread.
class Player {
public:
    Player();
    ~Player();
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;
    bool Start(std::vector<std::wstring> paths, const Environment&, const Options&, bool preferWorker);
    bool IsPlaying() const noexcept;
    void RequestInterruption() noexcept;
    void Stop();
    Statistics Wait();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}

void BGSMoviePlayer_Create();
void BGSMoviePlayer_Destroy();

namespace FnvStartup {
void StartIntroMovie();
void WaitForIntroMovie();
void StopMoviesForDeviceReset();
bool IsGameMoviePlaying() noexcept;
void InterruptGameMovie() noexcept;
bool StartLoadingMovie(const char*);
}
