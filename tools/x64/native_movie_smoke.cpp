#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "fnv_d3d9_device.h"
#include "fnv_native_movie.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cwchar>
#include <cstring>
#include <thread>

namespace {
using namespace std::chrono_literals;
struct SurfaceRelease {
    void operator()(IDirect3DSurface9* surface) const noexcept { surface->Release(); }
};
using Surface = std::unique_ptr<IDirect3DSurface9, SurfaceRelease>;

bool Readback(IDirect3DDevice9* device, FnvMovie::Presenter& presenter, const FnvMovie::Frame& frame)
{
    auto status = presenter.Draw(device, frame, true, false);
    if (FAILED(status)) {
        std::printf("Movie back-buffer upload failed: 0x%08lx\n", static_cast<unsigned long>(status));
        return false;
    }
    IDirect3DSurface9* raw = nullptr;
    if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &raw)))
        return false;
    Surface back(raw);
    D3DSURFACE_DESC desc{};
    if (FAILED(back->GetDesc(&desc)) || (desc.Format != D3DFMT_X8R8G8B8 && desc.Format != D3DFMT_A8R8G8B8))
        return false;
    Surface resolved;
    if (desc.MultiSampleType != D3DMULTISAMPLE_NONE) {
        if (FAILED(device->CreateRenderTarget(desc.Width, desc.Height, desc.Format, D3DMULTISAMPLE_NONE, 0,
                                              FALSE, &raw, nullptr)))
            return false;
        resolved.reset(raw);
        if (FAILED(device->StretchRect(back.get(), nullptr, resolved.get(), nullptr, D3DTEXF_NONE)))
            return false;
    }
    if (FAILED(device->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &raw, nullptr)))
        return false;
    Surface copy(raw);
    D3DLOCKED_RECT lock{};
    if (FAILED(device->GetRenderTargetData(resolved ? resolved.get() : back.get(), copy.get())) ||
        FAILED(copy->LockRect(&lock, nullptr, D3DLOCK_READONLY)))
        return false;
    const auto area = FnvMovie::Layout(desc.Width, desc.Height, frame.width, frame.height, true);
    const auto* pixels = static_cast<const unsigned char*>(lock.pBits);
    unsigned inActivePicture = 0, inBlackBars = 0;
    std::uint64_t rgbHash = 14695981039346656037ull;
    for (unsigned y = 0; y < desc.Height; ++y) {
        const auto* row = pixels + static_cast<std::size_t>(lock.Pitch) * y;
        for (unsigned x = 0; x < desc.Width; ++x) {
            const auto* pixel = row + x * 4;
            const bool active = static_cast<long>(x) >= area.left && static_cast<long>(x) < area.right &&
                                static_cast<long>(y) >= area.top && static_cast<long>(y) < area.bottom;
            const unsigned rgb = pixel[0] | pixel[1] << 8 | pixel[2] << 16;
            if (rgb) {
                if (active)
                    ++inActivePicture;
                else
                    ++inBlackBars;
            }
            rgbHash = (rgbHash ^ rgb) * 1099511628211ull;
        }
    }
    copy->UnlockRect();
    std::printf("D3D9 readback: %u x %u, MSAA mode %u, %u nonblack picture pixels, %u nonblack border pixels, hash %016llx\n",
                desc.Width, desc.Height, static_cast<unsigned>(desc.MultiSampleType),
                inActivePicture, inBlackBars, static_cast<unsigned long long>(rgbHash));
    return inActivePicture > 32 && inBlackBars <= (desc.MultiSampleType ? desc.Width * 2 : 0) && area.top > 0;
}

struct PlaybackChecks {
    DWORD owner = GetCurrentThreadId();
    DWORD decoderThread = 0;
    CRITICAL_SECTION lock;
    std::atomic_uint ticks{0};
    unsigned lockEntries = 0;
    unsigned unlocked = 0;
    unsigned muteCalls = 0;
    unsigned restoreCalls = 0;
    unsigned pumped = 0;
    unsigned skipAt = 0;
    bool audioOptions = false;
    PlaybackChecks() { InitializeCriticalSection(&lock); }
    ~PlaybackChecks() { DeleteCriticalSection(&lock); }
};

bool TryLock(void* opaque) noexcept
{
    auto& context = *static_cast<PlaybackChecks*>(opaque);
    if (!TryEnterCriticalSection(&context.lock))
        return false;
    ++context.lockEntries;
    return true;
}

void Unlock(void* opaque) noexcept
{
    auto& context = *static_cast<PlaybackChecks*>(opaque);
    ++context.unlocked;
    LeaveCriticalSection(&context.lock);
}

void Mute(void* opaque, bool world, bool music)
{
    auto& context = *static_cast<PlaybackChecks*>(opaque);
    context.decoderThread = GetCurrentThreadId();
    ++context.muteCalls;
    context.audioOptions = world && music;
}

void Restore(void* opaque, bool world, bool music)
{
    auto& context = *static_cast<PlaybackChecks*>(opaque);
    ++context.restoreCalls;
    context.audioOptions = context.audioOptions && world && music;
}

bool Skip(void* opaque) noexcept
{
    auto& context = *static_cast<PlaybackChecks*>(opaque);
    const auto tick = ++context.ticks;
    return context.skipAt && tick >= context.skipAt;
}

bool Pump(void* opaque) noexcept
{
    ++static_cast<PlaybackChecks*>(opaque)->pumped;
    return true;
}

bool Playback(IDirect3DDevice9* device, const wchar_t* path, bool worker)
{
    PlaybackChecks checks;
    FnvMovie::Player player;
    FnvMovie::Options options;
    options.letterbox = true;
    options.audioOutput = false; // Verify samples without playing sound on the desktop.
    options.muteWorld = options.pauseMusic = true;
    FnvMovie::Environment env{ device, &checks, TryLock, Unlock, Mute, Restore, Skip, Pump };
    if (worker)
        EnterCriticalSection(&checks.lock);
    if (!worker)
        checks.skipAt = 64;
    const bool started = player.Start({path}, env, options, true);
    if (worker) {
        // Stop while the renderer lock is still owned by the reset caller.
        for (unsigned spin = 0; checks.ticks.load() < 28 && spin != 100; ++spin)
            std::this_thread::sleep_for(3ms);
        player.Stop();
        LeaveCriticalSection(&checks.lock);
    }
    const auto first = player.Wait();
    if (!started || player.IsPlaying() || first.outcome != (worker ? FnvMovie::Outcome::Interrupted : FnvMovie::Outcome::Skipped) ||
        ((checks.decoderThread != checks.owner) != worker) || checks.muteCalls != 1 || checks.restoreCalls != 1 ||
        !checks.audioOptions || ((checks.pumped == 0) != worker) || checks.lockEntries != checks.unlocked ||
        (worker ? first.frames != 0 : first.frames == 0) || first.audioSamples == 0) {
        std::printf("Movie %s first job: outcome %d, %u frames, %llu samples, %s\n", worker ? "worker" : "inline",
                    static_cast<int>(first.outcome), first.frames, static_cast<unsigned long long>(first.audioSamples), first.error.c_str());
        return false;
    }
    checks.ticks = 0;
    checks.skipAt = 64;
    if (!player.Start({path}, env, options, true))
        return false;
    const auto retry = player.Wait();
    std::printf("Movie %s restart: %u presented frames, %llu PCM sample frames, skip and audio restoration\n",
                worker ? "worker" : "owner-thread", retry.frames, static_cast<unsigned long long>(retry.audioSamples));
    return retry.outcome == FnvMovie::Outcome::Skipped && retry.frames > 0 && retry.audioSamples > 0 &&
           checks.muteCalls == 2 && checks.restoreCalls == 2 && checks.lockEntries == checks.unlocked;
}

int CheckMovie(HWND window, const wchar_t* path)
{
    FnvMovie::Decoder decoder;
    std::string error;
    if (!decoder.Open(path, error)) {
        std::printf("Could not open local Bink: %s\n", error.c_str());
        return 3;
    }
    const auto sequence = FnvMovie::SplitSequence(" , A.bik, , B.BIK ,");
    if (sequence != std::vector<std::string>{"A.bik", "B.BIK"} || !FnvMovie::SplitSequence(nullptr).empty())
        return 4;
    const auto box = FnvMovie::Layout(64, 64, 1280, 720, true);
    if (box.left != 0 || box.top != 14 || box.right != 64 || box.bottom != 50)
        return 5;

    FnvMovie::Frame frame, visible;
    FnvMovie::Audio audio;
    unsigned frames = 0;
    std::int64_t lastPts = -1;
    std::uint64_t samples = 0;
    std::uint64_t audioLevel = 0;
    for (unsigned event = 0; event < 1500 && (visible.bgra.empty() || !audioLevel || frames < 45); ++event) {
        switch (decoder.Read(frame, audio, error)) {
        case FnvMovie::Decoder::Result::Sound:
            if (audio.rate != 48000 || audio.channels != 2 || audio.pcm.empty() || (audio.pcm.size() % 2))
                return 6;
            samples += audio.pcm.size() / audio.channels;
            for (auto sample : audio.pcm)
                audioLevel += static_cast<unsigned>(sample < 0 ? -sample : sample);
            break;
        case FnvMovie::Decoder::Result::Video: {
            if (frame.width != 1280 || frame.height != 720 || frame.bgra.size() != 1280 * 720 * 4 ||
                frame.ptsMicroseconds <= lastPts)
                return 7;
            lastPts = frame.ptsMicroseconds;
            ++frames;
            if (visible.bgra.empty()) {
                unsigned bright = 0;
                for (std::size_t i = 0; i < frame.bgra.size(); i += 4 * 32)
                    bright += frame.bgra[i] > 48 || frame.bgra[i + 1] > 48 || frame.bgra[i + 2] > 48;
                if (bright > 256)
                    visible = frame;
            }
            break;
        }
        default:
            std::printf("Decoder stopped at %u frames: %s\n", frames, error.c_str());
            return 8;
        }
    }
    std::printf("Retail Bink: %u frames at %u x %u, %llu 48 kHz stereo sample frames, audio magnitude %llu\n",
                frames, frame.width, frame.height, static_cast<unsigned long long>(samples),
                static_cast<unsigned long long>(audioLevel));
    if (frames < 45 || visible.bgra.empty() || !audioLevel)
        return 9;

    for (bool worker : {true, false}) {
        FnvStartup::NativeRenderDevice device;
        const FnvStartup::DeviceRequest request{64, 64, worker ? 0x28u : 8u, window, window, D3DADAPTER_DEFAULT,
            0, 3, D3DFMT_UNKNOWN, 3, 0, 0, 0, 60, false};
        const auto status = FnvStartup::CreateD3D9Device(request, device);
        if (FAILED(status)) {
            std::printf("Movie D3D9 device creation failed: 0x%08lx\n", static_cast<unsigned long>(status));
            return 10;
        }
        FnvMovie::Presenter presenter;
        if (worker && !Readback(device.device, presenter, visible))
            return 11;
        presenter.Reset();
        if (!Playback(device.device, path, worker))
            return 12;
        // No decoder or uploader may retain a default-pool surface on reset.
        if (FAILED(device.device->Reset(&device.presentation)))
            return 13;
    }
    FnvStartup::NativeRenderDevice multisampled;
    const FnvStartup::DeviceRequest request{64, 64, 0x28u, window, window, D3DADAPTER_DEFAULT,
        0, 3, D3DFMT_UNKNOWN, 3, 0, 4, 0, 60, false};
    if (SUCCEEDED(FnvStartup::CreateD3D9Device(request, multisampled)) && multisampled.presentation.MultiSampleType) {
        FnvMovie::Presenter presenter;
        if (!Readback(multisampled.device, presenter, visible))
            return 14;
    } else {
        std::puts("4x MSAA back buffer unsupported on this device; multisample check skipped");
    }
    return 0;
}
}

int wmain(int argc, wchar_t* argv[])
{
    if (argc != 2 || !std::wcslen(argv[1]))
        return 1;
    const HWND window = CreateWindowExW(0, L"STATIC", L"FNV native movie check", WS_OVERLAPPEDWINDOW,
                                       0, 0, 96, 96, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!window)
        return 2;
    const int status = CheckMovie(window, argv[1]);
    DestroyWindow(window);
    return status;
}
