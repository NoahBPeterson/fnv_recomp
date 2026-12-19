#pragma once

#include <cstddef>
#include <cstdint>

namespace FnvSteam {
enum class InitStatus { NotStarted, RuntimeMissing, RuntimeIncompatible, InitFailed, WrongApp, Ready };
constexpr std::uint32_t NewVegasAppId = 22380;

// Valve Steamworks flat API (User023 / Utils010 / UserStats012). Pointers
// are opaque native interfaces from their corresponding versioned accessors.
struct User;
struct Utils;
struct UserStats;

// The two 32-bit fields precede the native payload pointer on both targets.
struct Callback {
    int user;
    int id;
    const unsigned char* payload;
    int bytes;
};
static_assert(sizeof(Callback) == (sizeof(void*) == 4 ? 16 : 24) && offsetof(Callback, payload) == 8);

struct Api {
    bool (*init)() = nullptr;
    void (*shutdown)() = nullptr;
    bool (*isSteamRunning)() = nullptr;
    User* (*user)() = nullptr;
    bool (*loggedOn)(User*) = nullptr;
    std::uint64_t (*steamId)(User*) = nullptr;
    Utils* (*utils)() = nullptr;
    std::uint32_t (*appId)(Utils*) = nullptr;
    int (*pipe)() = nullptr;
    void (*initDispatch)() = nullptr;
    void (*dispatchFrame)(int) = nullptr;
    bool (*nextCallback)(int, Callback*) = nullptr;
    void (*freeCallback)(int) = nullptr;
    UserStats* (*stats)() = nullptr;
    bool (*requestStats)(UserStats*) = nullptr;
    bool (*award)(UserStats*, const char*) = nullptr;
    bool (*storeStats)(UserStats*) = nullptr;
};

// Owner of one Steamworks client session. It is used on the main game thread.
class Session {
public:
    Session() = default;
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;
    InitStatus Start(const Api& api);
    void Stop();
    void Pump();
    bool LoggedOn() const;
    bool StatsReady() const { return statsReady_; }
    bool Award(const char* name);
    bool StoreStats();
    void SetCloudAllowed(bool enabled) { cloudAllowed_ = enabled; }
    bool CloudAllowed() const { return cloudAllowed_; }

private:
    Api api_{};
    int pipe_ = 0;
    bool initialized_ = false;
    bool statsReady_ = false;
    bool cloudAllowed_ = true;
};

// A normal Steamworks initialization. The port neither sets the App ID
// environment nor substitutes success if an appropriate SDK DLL is missing.
InitStatus Initialize();
void Shutdown();
void PumpCallbacks();
bool IsUserLoggedOn();
void SetCloudAllowed(bool enabled);
bool IsCloudAllowed();
bool SetAchievement(const char* name);
bool StoreStats();
}
