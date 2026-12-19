// PC 008c94e0, 008ca070, 008ca300. The manager is embedded in ProcessLists;
// DAT_011e0fe0 and DAT_011f1220 are not independent global variables.
#include "ProcessLists.h"
#include "fnv_setting_globals.h"
#include "fnv_native_ai.h"
#include <stdexcept>

extern ProcessLists g_processLists;
void __cdecl FUN_007034c0(int);
void __cdecl FUN_00703490();
struct IntSettingView { int* Int(); };
extern IntSettingView DAT_011d10d4;

namespace FnvAI {
namespace {
using Job = MobileObjectTaskletData;
struct Group {
    Job* jobs[6]{};
    unsigned count = 0;

    void Add(Job& job) { jobs[count++] = &job; }
    void Send(const MobileObjectTaskletContext& message) const {
        for (unsigned i = 0; i < count; ++i)
            if (!jobs[i]->msgqueue.Push(message))
                throw std::runtime_error("Full actor message pool");
    }
    void Post(const MobileObjectProcessArray& array, unsigned actors) const {
        Send(MobileObjectTaskletContext(actors));
        for (unsigned i = 0; i < actors; ++i)
            Send(MobileObjectTaskletContext(array.m_kMobileObjectArray.m_pBase[i]));
        Send(MobileObjectTaskletContext());
    }
    void Run(bool threaded, bool rendering) const {
        if (threaded)
            DispatchActors(jobs, count, rendering);
        else
            for (unsigned i = 0; i < count; ++i)
                jobs[i]->ProcessMessages(0);
    }
};
}

void ProcessActorJob(Job* job, unsigned id) { job->ProcessMessages(static_cast<int>(id)); }

void UpdateActors() {
    const bool threaded = *g_011dfb68.Bool();
    const bool single = *g_011c3ea4.Int() == 1;
    if (threaded)
        CreateActorWorkers();
    auto& list = g_processLists;
    auto& m = list.m_kTaskManager;
    const auto& array = list.m_kMobileObjectProcessList;
    const auto actors = array.m_auiProcessTailIndices[0];
    if (list.m_bFirstOfThreeFlags && actors) {
        const bool detection = !*g_011dfc70.Bool();
        const bool movement = !*g_011dfb88.Bool();
        Group messages;
        if (detection) messages.Add(m.kDetectionTaskData);
        messages.Add(m.kPackageUpdateTaskData);
        if (single) {
            messages.Add(m.kActorUpdateTaskData);
            messages.Add(m.kAnimationTaskData);
        }
        messages.Add(m.kActorsScriptTaskData);
        if (movement) messages.Add(m.kMovementTaskData);
        messages.Post(array, actors);

        // The PC submission order differs from message order and differs
        // between synchronous and threaded dispatch.
        Group work;
        if (threaded && single) work.Add(m.kActorUpdateTaskData);
        if (!threaded && detection) work.Add(m.kDetectionTaskData);
        work.Add(m.kPackageUpdateTaskData);
        work.Add(m.kActorsScriptTaskData);
        if (threaded && detection) work.Add(m.kDetectionTaskData);
        if (!threaded && single) {
            work.Add(m.kAnimationTaskData);
            work.Add(m.kActorUpdateTaskData);
        }
        if (movement) {
            work.Add(m.kMovementTaskData);
            if (threaded) work.Add(m.kAnimationTaskData);
        }
        work.Run(threaded, false);
    }
    if (single) {
        FUN_007034c0(*DAT_011d10d4.Int());
        FUN_00703490();
    }
}

void StartRenderActors() {
    auto& list = g_processLists;
    if (*g_011c3ea4.Int() != 1 || !list.m_bFirstOfThreeFlags)
        return;
    auto& m = list.m_kTaskManager;
    const auto& array = list.m_kMobileObjectProcessList;
    const auto actors = array.m_auiProcessTailIndices[0];
    if (!actors)
        return;
    Group render;
    if (*g_011dfc70.Bool()) render.Add(m.kDetectionTaskData);
    if (*g_011dfb88.Bool()) render.Add(m.kMovementTaskData);
    if (!render.count)
        return;
    if (m.m_bTrailingManagerFlag)
        throw std::logic_error("Previous render task batch still pending");
    render.Post(array, actors);
    const bool threaded = *g_011dfb68.Bool();
    render.Run(threaded, true);
    m.m_bTrailingManagerFlag = threaded;
}

void WaitRenderActors() {
    auto& pending = g_processLists.m_kTaskManager.m_bTrailingManagerFlag;
    if (pending) {
        WaitForActors();
        pending = false;
    }
}
}
