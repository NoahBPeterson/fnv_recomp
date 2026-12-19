#include "fnv_native_steam.h"

#include <array>
#include <cstdio>
#include <cstring>

namespace FnvSteam {
struct User { std::uint64_t id; };
struct Utils { std::uint32_t app; };
struct UserStats { bool present; };
}

namespace {
using namespace FnvSteam;

struct Payload {
    std::uint64_t gameId;
    int result;
    std::uint64_t userId;
};
static_assert(sizeof(Payload) == 24);

struct Fake {
    User user{0x110000100000001ull};
    Utils utils{NewVegasAppId};
    UserStats stats{true};
    bool running = true, init = true, loggedOn = true;
    int initCalls = 0, stops = 0, manual = 0, requests = 0, frames = 0, freed = 0, awards = 0, stores = 0;
    std::array<Callback, 4> events;
    std::size_t count = 0, current = 0;
} f;

Api Exports()
{
    return {
        [] { ++f.initCalls; return f.init; },
        [] { ++f.stops; },
        [] { return f.running; },
        [] { return &f.user; },
        [](User* u) { return u == &f.user && f.loggedOn; },
        [](User* u) { return u->id; },
        [] { return &f.utils; },
        [](Utils* u) { return u->app; },
        [] { return 8; },
        [] { ++f.manual; },
        [](int p) { if (p == 8) ++f.frames; },
        [](int p, Callback* e) {
            if (p != 8 || f.current >= f.count)
                return false;
            *e = f.events[f.current];
            return true;
        },
        [](int p) { if (p == 8) { ++f.current; ++f.freed; } },
        [] { return &f.stats; },
        [](UserStats* s) { ++f.requests; return s->present; },
        [](UserStats* s, const char* id) { ++f.awards; return s->present && std::strcmp(id, "A10") == 0; },
        [](UserStats* s) { ++f.stores; return s->present; },
    };
}

#define CHECK(c) if (!(c)) { std::fprintf(stderr, "Steam lifecycle: %s failed at line %d\n", #c, __LINE__); return 1; }
}

int main()
{
    Session steam;
    const auto api = Exports();
    CHECK(steam.Start({}) == InitStatus::RuntimeIncompatible && f.initCalls == 0);
    f.init = false;
    CHECK(steam.Start(api) == InitStatus::InitFailed && f.initCalls == 1 && f.stops == 0);
    f.init = true;
    f.utils.app = 99999;
    CHECK(steam.Start(api) == InitStatus::WrongApp && f.stops == 1 && f.frames == 0 && f.manual == 0);
    f.utils.app = NewVegasAppId;
    CHECK(steam.Start(api) == InitStatus::Ready && f.initCalls == 3);
    CHECK(steam.Start(api) == InitStatus::Ready && f.initCalls == 3);
    CHECK(steam.LoggedOn() && f.manual == 1 && f.requests == 1);
    CHECK(!steam.Award("A10") && !steam.StoreStats());
    f.running = false;
    CHECK(!steam.LoggedOn());
    f.running = true;
    steam.SetCloudAllowed(false);
    CHECK(!steam.CloudAllowed());
    Payload wrongUser{NewVegasAppId, 1, f.user.id + (1ull << 32)};
    Payload wrongGame{NewVegasAppId + 1, 1, f.user.id};
    Payload good{NewVegasAppId, 1, f.user.id};
    f.events = {{
        {0, 1101, reinterpret_cast<const unsigned char*>(&wrongUser), sizeof wrongUser},
        {0, 1101, reinterpret_cast<const unsigned char*>(&wrongGame), sizeof wrongGame},
        {0, 1101, reinterpret_cast<const unsigned char*>(&good), 8},
        {0, 1101, reinterpret_cast<const unsigned char*>(&good), sizeof good},
    }};
    f.count = 3;
    steam.Pump();
    CHECK(!steam.StatsReady() && f.freed == 3);
    f.count = 4;
    steam.Pump();
    CHECK(steam.StatsReady() && f.frames == 2 && f.freed == 4);
    CHECK(steam.Award("A10") && steam.StoreStats() && f.awards == 1 && f.stores == 1);
    steam.Stop();
    steam.Stop();
    steam.Pump();
    CHECK(!steam.LoggedOn() && !steam.StatsReady() && steam.CloudAllowed() && f.stops == 2 && f.frames == 2);
    CHECK(steam.Start(api) == InitStatus::Ready && f.manual == 2 && f.initCalls == 4);
    steam.Stop();
    CHECK(f.stops == 3);
    // This binary is built in an isolated output directory without a DLL.
    // Exercise the production loader's missing-file return without Steam I/O.
    CHECK(Initialize() == InitStatus::RuntimeMissing);
    CHECK(!IsUserLoggedOn() && !SetAchievement("A10") && !StoreStats());
    Shutdown();
    std::puts("Steam lifecycle: export validation, wrong-app rejection, 64-bit callback identity, drain, and restart passed.");
}
