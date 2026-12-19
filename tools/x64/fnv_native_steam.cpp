// PC 0x006ff580/610/620/690/820/860/880 and 0x00af2db0.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "fnv_native_steam.h"

#include <cstring>
#include <string>

namespace FnvSteam {
namespace {
constexpr int StatsReceivedId = 1101;
constexpr int ResultOk = 1;

struct StatsReceived {
    std::uint64_t gameId;
    int result;
    std::uint64_t userId;
};
static_assert(sizeof(StatsReceived) == 24 && offsetof(StatsReceived, userId) == 16);

bool Complete(const Api& api)
{
    return api.init && api.shutdown && api.isSteamRunning && api.user &&
        api.loggedOn && api.steamId && api.utils && api.appId && api.pipe &&
        api.initDispatch && api.dispatchFrame && api.nextCallback && api.freeCallback;
}

template<class T>
T Resolve(HMODULE library, const char* name)
{
    // GetProcAddress returns FARPROC rather than the particular flat ABI type.
    // Use a same-size copy to avoid accidentally making a call through FARPROC.
    auto raw = GetProcAddress(library, name);
    static_assert(sizeof(T) == sizeof(raw));
    T result = nullptr;
    std::memcpy(&result, &raw, sizeof result);
    return result;
}

Api Bind(HMODULE library)
{
    Api api;
#define FNV_STEAM_EXPORT(field, exportName) api.field = Resolve<decltype(api.field)>(library, #exportName)
    FNV_STEAM_EXPORT(init, SteamAPI_Init);
    FNV_STEAM_EXPORT(shutdown, SteamAPI_Shutdown);
    FNV_STEAM_EXPORT(isSteamRunning, SteamAPI_IsSteamRunning);
    FNV_STEAM_EXPORT(user, SteamAPI_SteamUser_v023);
    FNV_STEAM_EXPORT(loggedOn, SteamAPI_ISteamUser_BLoggedOn);
    FNV_STEAM_EXPORT(steamId, SteamAPI_ISteamUser_GetSteamID);
    FNV_STEAM_EXPORT(utils, SteamAPI_SteamUtils_v010);
    FNV_STEAM_EXPORT(appId, SteamAPI_ISteamUtils_GetAppID);
    FNV_STEAM_EXPORT(pipe, SteamAPI_GetHSteamPipe);
    FNV_STEAM_EXPORT(initDispatch, SteamAPI_ManualDispatch_Init);
    FNV_STEAM_EXPORT(dispatchFrame, SteamAPI_ManualDispatch_RunFrame);
    FNV_STEAM_EXPORT(nextCallback, SteamAPI_ManualDispatch_GetNextCallback);
    FNV_STEAM_EXPORT(freeCallback, SteamAPI_ManualDispatch_FreeLastCallback);
    FNV_STEAM_EXPORT(stats, SteamAPI_SteamUserStats_v012);
    FNV_STEAM_EXPORT(requestStats, SteamAPI_ISteamUserStats_RequestCurrentStats);
    FNV_STEAM_EXPORT(award, SteamAPI_ISteamUserStats_SetAchievement);
    FNV_STEAM_EXPORT(storeStats, SteamAPI_ISteamUserStats_StoreStats);
#undef FNV_STEAM_EXPORT
    return api;
}

std::wstring SdkDllPath()
{
    std::wstring path(32768, L'\0');
    const auto size = GetModuleFileNameW(nullptr, &path[0], static_cast<DWORD>(path.size()));
    if (!size || size >= path.size())
        return {};
    path.resize(size);
    auto directory = path.find_last_of(L"\\/");
    if (directory == std::wstring::npos)
        return {};
    path.resize(directory + 1);
    path += sizeof(void*) == 4 ? L"steam_api.dll" : L"steam_api64.dll";
    return path;
}

struct Runtime {
    HMODULE module = nullptr;
    InitStatus status = InitStatus::NotStarted;
    Session session;
    ~Runtime()
    {
        session.Stop();
        if (module)
            FreeLibrary(module);
    }
};

Runtime& GetRuntime()
{
    static Runtime runtime;
    return runtime;
}
}

Session::~Session() { Stop(); }

InitStatus Session::Start(const Api& api)
{
    if (initialized_)
        return InitStatus::Ready;
    if (!Complete(api))
        return InitStatus::RuntimeIncompatible;
    if (!api.init())
        return InitStatus::InitFailed;
    auto* utils = api.utils();
    if (!utils || api.appId(utils) != NewVegasAppId) {
        api.shutdown();
        return InitStatus::WrongApp;
    }
    const int pipe = api.pipe();
    if (!pipe) {
        api.shutdown();
        return InitStatus::InitFailed;
    }
    api_ = api;
    pipe_ = pipe;
    initialized_ = true;
    api_.initDispatch();
    if (LoggedOn() && api_.stats && api_.requestStats)
        if (auto* stats = api_.stats())
            api_.requestStats(stats);
    return InitStatus::Ready;
}

void Session::Stop()
{
    if (initialized_)
        api_.shutdown();
    api_ = {};
    pipe_ = 0;
    statsReady_ = false;
    initialized_ = false;
    cloudAllowed_ = true;
}

void Session::Pump()
{
    if (!initialized_)
        return;
    api_.dispatchFrame(pipe_);
    Callback event{};
    while (api_.nextCallback(pipe_, &event)) {
        if (event.id == StatsReceivedId && event.payload && event.bytes >= static_cast<int>(sizeof(StatsReceived))) {
            StatsReceived decoded{};
            std::memcpy(&decoded, event.payload, sizeof decoded);
            auto* user = api_.user();
            if (user && (decoded.gameId & 0xffffffu) == NewVegasAppId && decoded.userId == api_.steamId(user))
                statsReady_ = decoded.result == ResultOk;
        }
        api_.freeCallback(pipe_);
    }
}

bool Session::LoggedOn() const
{
    if (!initialized_ || !api_.isSteamRunning())
        return false;
    auto* user = api_.user();
    return user && api_.loggedOn(user);
}

bool Session::Award(const char* name)
{
    if (!statsReady_ || !name || !*name || !api_.stats || !api_.award)
        return false;
    auto* stats = api_.stats();
    return stats && api_.award(stats, name);
}

bool Session::StoreStats()
{
    if (!statsReady_ || !api_.stats || !api_.storeStats)
        return false;
    auto* stats = api_.stats();
    return stats && api_.storeStats(stats);
}

InitStatus Initialize()
{
    auto& runtime = GetRuntime();
    if (runtime.status != InitStatus::NotStarted)
        return runtime.status;
    const auto path = SdkDllPath();
    if (path.empty() || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        return runtime.status = InitStatus::RuntimeMissing;
    runtime.module = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!runtime.module)
        return runtime.status = InitStatus::RuntimeIncompatible;
    runtime.status = runtime.session.Start(Bind(runtime.module));
    if (runtime.status != InitStatus::Ready) {
        FreeLibrary(runtime.module);
        runtime.module = nullptr;
    }
    return runtime.status;
}

void Shutdown()
{
    auto& runtime = GetRuntime();
    runtime.session.Stop();
    if (runtime.module)
        FreeLibrary(runtime.module);
    runtime.module = nullptr;
    runtime.status = InitStatus::NotStarted;
}

void PumpCallbacks() { GetRuntime().session.Pump(); }
bool IsUserLoggedOn() { return GetRuntime().session.LoggedOn(); }
void SetCloudAllowed(bool enabled) { GetRuntime().session.SetCloudAllowed(enabled); }
bool IsCloudAllowed() { return GetRuntime().session.CloudAllowed(); }
bool SetAchievement(const char* name) { return GetRuntime().session.Award(name); }
bool StoreStats() { return GetRuntime().session.StoreStats(); }
}
