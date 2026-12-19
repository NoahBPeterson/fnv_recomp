#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d9.h>
#include <mmsystem.h>

#include "fnv_native_movie.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <mutex>
#include <thread>

namespace FnvMovie {
namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

struct WaveOutput {
    struct Block {
        WAVEHDR header{};
        std::vector<std::int16_t> samples;
        bool prepared = false;
    };
    HWAVEOUT device = nullptr;
    unsigned rate = 0;
    unsigned channels = 0;
    std::deque<std::unique_ptr<Block>> queued;

    ~WaveOutput()
    {
        if (!device)
            return;
        // Reset returns ownership of all pending headers before we free them.
        waveOutReset(device);
        for (const auto& block : queued) {
            if (block->prepared)
                waveOutUnprepareHeader(device, &block->header, sizeof(WAVEHDR));
        }
        waveOutClose(device);
    }

    void Reap()
    {
        while (!queued.empty() && waveOutUnprepareHeader(device, &queued.front()->header, sizeof(WAVEHDR)) == MMSYSERR_NOERROR)
            queued.pop_front();
    }

    MMRESULT Write(Audio& audio)
    {
        if (audio.pcm.empty())
            return MMSYSERR_NOERROR;
        if (!audio.rate || (audio.channels != 1 && audio.channels != 2) ||
            audio.pcm.size() % audio.channels || audio.pcm.size() > MAXDWORD / sizeof(std::int16_t))
            return MMSYSERR_INVALPARAM;
        if (!device) {
            WAVEFORMATEX format{};
            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = static_cast<WORD>(audio.channels);
            format.nSamplesPerSec = audio.rate;
            format.wBitsPerSample = 16;
            format.nBlockAlign = static_cast<WORD>(audio.channels * sizeof(std::int16_t));
            format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
            const MMRESULT status = waveOutOpen(&device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL);
            if (status != MMSYSERR_NOERROR) {
                device = nullptr;
                return status;
            }
            rate = audio.rate;
            channels = audio.channels;
        }
        if (audio.rate != rate || audio.channels != channels)
            return WAVERR_BADFORMAT;
        auto next = std::make_unique<Block>();
        next->samples.swap(audio.pcm);
        next->header.lpData = reinterpret_cast<char*>(next->samples.data());
        next->header.dwBufferLength = static_cast<DWORD>(next->samples.size() * sizeof(std::int16_t));
        queued.push_back(std::move(next));
        auto& block = *queued.back();
        MMRESULT status = waveOutPrepareHeader(device, &block.header, sizeof(WAVEHDR));
        if (status == MMSYSERR_NOERROR) {
            block.prepared = true;
            status = waveOutWrite(device, &block.header, sizeof(WAVEHDR));
        }
        return status;
    }
};

struct ScopedWorldAudio {
    const Environment& env;
    const Options& options;
    bool applied = false;
    void Start()
    {
        if (!applied && env.beginAudio && (options.muteWorld || options.pauseMusic)) {
            applied = true;
            env.beginAudio(env.context, options.muteWorld, options.pauseMusic);
        }
    }
    ~ScopedWorldAudio()
    {
        if (applied && env.endAudio) {
            try { env.endAudio(env.context, options.muteWorld, options.pauseMusic); }
            catch (...) { OutputDebugStringA("Movie: game audio restore failed\n"); }
        }
    }
};

struct ReleaseDevice {
    void operator()(IDirect3DDevice9* device) const noexcept { device->Release(); }
};
}

struct Player::Impl {
    std::mutex wakeMutex;
    std::condition_variable wake;
    std::atomic<Outcome> displayState{Outcome::Idle};
    std::atomic_bool cancelled{false};
    std::thread worker;
    bool pending = false;   // Start, Stop and Wait are owner-thread operations
    bool runningInline = false;
    bool startKnown = false;
    bool opened = false;
    std::unique_ptr<IDirect3DDevice9, ReleaseDevice> device;
    Environment environment;
    Options options;
    std::vector<std::wstring> paths;
    Statistics result;

    void SignalStart(bool value)
    {
        std::lock_guard<std::mutex> lock(wakeMutex);
        if (!startKnown) {
            startKnown = true;
            opened = value;
            wake.notify_all();
        }
    }

    void SleepBriefly()
    {
        std::unique_lock<std::mutex> lock(wakeMutex);
        wake.wait_for(lock, 4ms, [this] { return cancelled.load(); });
    }

    Outcome Tick(bool asynchronous, Clock::time_point started)
    {
        if (cancelled.load())
            return Outcome::Interrupted;
        if (!asynchronous && environment.pumpWindow && !environment.pumpWindow(environment.context))
            return Outcome::Interrupted;
        if (options.skippable && environment.skipRequested) {
            const bool requested = environment.skipRequested(environment.context);
            if (requested && std::chrono::duration<double>(Clock::now() - started).count() >= options.skipAfterSeconds)
                return Outcome::Skipped;
        }
        return Outcome::Running;
    }

    Outcome Clip(Decoder& decoder, Presenter& presenter, bool asynchronous, Clock::time_point started)
    {
        Frame video;
        Audio audio;
        WaveOutput wave;
        unsigned frames = 0;
        auto stopped = [&] { return Tick(asynchronous, started); };
        for (;;) {
            if (const auto state = stopped(); state != Outcome::Running)
                return state;
            const auto item = decoder.Read(video, audio, result.error);
            if (item == Decoder::Result::Error)
                return Outcome::Failed;
            if (item == Decoder::Result::End)
                break;
            if (item == Decoder::Result::Sound) {
                const auto samples = audio.pcm.size() / audio.channels;
                if (options.audioOutput) {
                    // The first retail audio packet yields 19 blocks before
                    // the next audio timestamp. Enqueue them without waiting
                    // for playback to consume each one or starving video.
                    wave.Reap();
                    while (wave.queued.size() >= 64) {
                        if (const auto state = stopped(); state != Outcome::Running)
                            return state;
                        SleepBriefly();
                        wave.Reap();
                    }
                    if (const auto status = wave.Write(audio); status != MMSYSERR_NOERROR) {
                        result.error = "WinMM movie output error " + std::to_string(status);
                        return Outcome::Failed;
                    }
                }
                result.audioSamples += samples;
                continue;
            }

            const auto due = started + std::chrono::microseconds(video.ptsMicroseconds);
            while (Clock::now() < due) {
                if (const auto state = stopped(); state != Outcome::Running)
                    return state;
                SleepBriefly();
            }
            while (environment.tryRenderLock && !environment.tryRenderLock(environment.context)) {
                if (const auto state = stopped(); state != Outcome::Running)
                    return state;
                SleepBriefly();
            }
            struct Unlock {
                Environment& env;
                ~Unlock() { if (env.unlockRender) env.unlockRender(env.context); }
            } unlock{environment};
            if (cancelled.load())
                return Outcome::Interrupted;
            const HRESULT status = presenter.Draw(device.get(), video, options.letterbox);
            if (status == D3DERR_DEVICELOST || status == D3DERR_DEVICENOTRESET)
                return Outcome::Interrupted;
            if (FAILED(status)) {
                char buffer[64];
                std::snprintf(buffer, sizeof buffer, "D3D9 movie presentation error 0x%08lx", static_cast<unsigned long>(status));
                result.error = buffer;
                return Outcome::Failed;
            }
            ++frames;
            ++result.frames;
        }
        wave.Reap();
        while (!wave.queued.empty()) {
            if (const auto state = stopped(); state != Outcome::Running)
                return state;
            SleepBriefly();
            wave.Reap();
        }
        if (!frames) {
            result.error = "Bink movie contains no decodable video frames";
            return Outcome::Failed;
        }
        return Outcome::Completed;
    }

    Outcome Play(bool asynchronous)
    {
        Presenter presenter;
        ScopedWorldAudio audio{environment, options};
        bool played = false;
        std::string openError;
        do {
            bool playedThisPass = false;
            for (const auto& path : paths) {
                if (cancelled.load())
                    return Outcome::Interrupted;
                Decoder decoder;
                if (!decoder.Open(path.c_str(), openError))
                    continue;
                result.error.clear();
                SignalStart(true);
                audio.Start();
                const auto state = Clip(decoder, presenter, asynchronous, Clock::now());
                if (state != Outcome::Completed)
                    return state;
                played = playedThisPass = true;
            }
            if (!playedThisPass)
                break;
        } while (options.loop);
        if (!played)
            result.error = openError.empty() ? "no Bink movies in playback sequence" : std::move(openError);
        return played ? Outcome::Completed : Outcome::Failed;
    }

    void Run(bool asynchronous) noexcept
    {
        if (asynchronous && options.priority) {
            const auto priority = std::clamp(options.priority, THREAD_PRIORITY_LOWEST, THREAD_PRIORITY_HIGHEST);
            SetThreadPriority(GetCurrentThread(), priority);
        }
        try {
            result.outcome = Play(asynchronous);
        } catch (const std::exception& error) {
            result.outcome = Outcome::Failed;
            try { result.error = error.what(); } catch (...) {}
        } catch (...) {
            result.outcome = Outcome::Failed;
        }
        // Play() released its surfaces. Leave the device reference for the
        // window/renderer owner to release after joining.
        displayState.store(result.outcome);
        SignalStart(false); // Also releases Start() when every file failed.
    }
};

Player::Player() : impl_(std::make_unique<Impl>()) {}
Player::~Player() { Stop(); }

bool Player::Start(std::vector<std::wstring> paths, const Environment& environment, const Options& options, bool preferWorker)
{
    auto& s = *impl_;
    if (s.runningInline) // Do not replace a job from a dispatched window message.
        return false;
    Stop();
    s.result = {};
    s.displayState.store(Outcome::Idle);
    if (paths.empty())
        return false;
    if (!environment.device || !!environment.tryRenderLock != !!environment.unlockRender ||
        !!environment.beginAudio != !!environment.endAudio) {
        s.result.outcome = Outcome::Failed;
        s.result.error = "movie playback environment is incomplete";
        s.displayState.store(Outcome::Failed);
        return false;
    }
    s.paths = std::move(paths);
    s.environment = environment;
    s.options = options;
    if (!std::isfinite(s.options.skipAfterSeconds) || s.options.skipAfterSeconds < 0.0f)
        s.options.skipAfterSeconds = 0.0f;
    s.startKnown = s.opened = false;
    s.cancelled.store(false);
    environment.device->AddRef();
    s.device.reset(environment.device);
    s.displayState.store(Outcome::Running);
    D3DDEVICE_CREATION_PARAMETERS created{};
    if (preferWorker && SUCCEEDED(s.device->GetCreationParameters(&created)) &&
        (created.BehaviorFlags & D3DCREATE_MULTITHREADED)) {
        try {
            s.worker = std::thread([&s] { s.Run(true); });
        } catch (const std::system_error&) {
            if (s.options.allowOwnerThread) {
                s.pending = true;
                return true;
            }
            s.device.reset();
            s.result = {Outcome::Failed, 0, 0, "could not start movie worker"};
            s.displayState.store(Outcome::Failed);
            return false;
        }
        std::unique_lock<std::mutex> lock(s.wakeMutex);
        s.wake.wait(lock, [&s] { return s.startKnown; });
        return s.opened;
    }
    if (s.options.allowOwnerThread) {
        s.pending = true;
        return true;
    }
    s.device.reset();
    s.result = {Outcome::Failed, 0, 0, "movie needs a multithreaded Direct3D device"};
    s.displayState.store(Outcome::Failed);
    return false;
}

bool Player::IsPlaying() const noexcept { return impl_->displayState.load() == Outcome::Running; }

void Player::RequestInterruption() noexcept
{
    impl_->cancelled.store(true);
    impl_->wake.notify_all();
}

void Player::Stop()
{
    auto& s = *impl_;
    RequestInterruption();
    if (s.pending) {
        s.pending = false;
        s.result.outcome = Outcome::Interrupted;
        s.displayState.store(s.result.outcome);
    }
    if (s.worker.joinable())
        s.worker.join();
    if (!s.runningInline)
        s.device.reset();
}

Statistics Player::Wait()
{
    auto& s = *impl_;
    if (s.runningInline)
        return {Outcome::Running, 0, 0, {}};
    if (s.pending) {
        s.pending = false;
        s.runningInline = true;
        s.Run(false);
        s.runningInline = false;
    }
    if (s.worker.joinable())
        s.worker.join();
    s.device.reset();
    return s.result;
}
}
