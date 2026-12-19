// Native ownership and execution of the PC plan (00993d60..00994a78).
#include "CombatAction.h"
#include "CombatGoal.h"
#include "CombatPlan.h"
#include "CombatController.h"
#include "BGSLoadFormBuffer.h"
#include "BGSSaveFormBuffer.h"
#include <cstddef>
#include <utility>

static_assert(sizeof(CombatPlanStep) == (sizeof(void*) == 4 ? 16 : 24), "native plan step");
static_assert(sizeof(CombatPlan) == (sizeof(void*) == 4 ? 24 : 40), "native plan");
static_assert(offsetof(CombatPlan, pGoal) == sizeof(void*) + 8, "native goal");

extern CombatAction* DAT_011f1420[];
CombatAction* CombatPlan_GetCombatAction(int index)
{
    return unsigned(index) < CombatAction::COMBAT_ACTION_COUNT ? DAT_011f1420[index] : nullptr;
}

CombatPlan::CombatPlan(CombatController* controller)
    : pPlanSteps(nullptr), iLength(0), iCurrentAction(0), pGoal(nullptr),
      iCombatLocation(-1), pCombatController(controller) {}

CombatPlan::~CombatPlan()
{
    for (unsigned i = 0; i < iLength; ++i)
        delete pPlanSteps[i];
    delete[] pPlanSteps;
}

void CombatPlan::AllocateSteps(unsigned count)
{
    CombatPlan temp(pCombatController);
    if (count) {
        temp.pPlanSteps = new CombatPlanStep*[count]{};
        while (temp.iLength < count) {
            temp.pPlanSteps[temp.iLength] = new CombatPlanStep{};
            ++temp.iLength;
        }
    }
    std::swap(pPlanSteps, temp.pPlanSteps);
    std::swap(iLength, temp.iLength);
    iCurrentAction = 0;
}

bool CombatPlan::ContainsAction(int type) const
{
    for (unsigned i = 0; i < iLength; ++i)
        if (pPlanSteps[i]->action && pPlanSteps[i]->action->eType == type)
            return true;
    return false;
}

bool CombatController::CombatController_CombatPlanContainsAction(int type)
{
    return m_pCombatPlan && m_pCombatPlan->ContainsAction(type);
}

bool CombatPlan::CombatPlan_IsFinished() { return iCurrentAction >= iLength; }

bool CombatPlan::AdvanceActions(CombatController* controller)
{
    while (!CombatPlan_IsFinished()) {
        const auto& step = *pPlanSteps[iCurrentAction];
        CombatAction* action = step.action;
        if (action->iFlags & 2) {
            action->ExecuteAction(controller, step.value);
            ++iCurrentAction;
            continue;
        }
        if (controller->currentAction != action || controller->ib0 != step.value ||
            !action->IsActionValid(controller, step.value) || controller->GetProcedureFailed() ||
            controller->GetProcedureFinished()) {
            controller->ClearProcedures();
            action->ExecuteAction(controller, step.value);
            controller->currentAction = action;
            controller->ib0 = step.value;
        }
        ++iCurrentAction;
        break;
    }
    return CombatPlan_IsFinished();
}

// PC 009948f0 and 009949a0: each individual buffer operation includes
// one '|' spacer. The file never contains a pointer, parent link or hash.
void CombatPlan::SaveToBuffer(BGSSaveFormBuffer* buffer)
{
    auto write = [buffer](void* value, unsigned size) {
        buffer->BGSSaveGameBuffer::SaveData(value, size, 0u);
    };
    write(&iLength, 4);
    for (unsigned i = 0; i < iLength; ++i) {
        auto& step = *pPlanSteps[i];
        auto action = static_cast<unsigned char>(step.action->eType);
        write(&action, 1);
        write(&step.value, 4);
    }
    write(&iCurrentAction, 4);
    auto goal = static_cast<unsigned char>(pGoal ? int(pGoal->eType) : -1);
    write(&goal, 1);
}

bool CombatPlan::ReadFromStream(BGSLoadFormBuffer* buffer)
{
    const unsigned start = buffer->iBufferPosition;
    if (!buffer->pBuffer || start > buffer->iBufferSize || buffer->iBufferSize - start < 12)
        return false;
    const unsigned available = buffer->iBufferSize - start;
    auto read = [buffer](void* value, unsigned size) {
        if (buffer->pBuffer[buffer->iBufferPosition + size] != '|')
            return false;
        buffer->BGSLoadGameBuffer::LoadData(value, size);
        return true;
    };
    auto fail = [buffer, start] { buffer->iBufferPosition = start; return false; };
    unsigned count;
    if (!read(&count, 4) || count > (available - 12) / 7)
        return fail();

    CombatPlan temp(pCombatController);
    temp.AllocateSteps(count);
    for (unsigned i = 0; i < count; ++i) {
        unsigned char id;
        auto& step = *temp.pPlanSteps[i];
        if (!read(&id, 1) || !read(&step.value, 4))
            return fail();
        step.action = CombatPlan_GetCombatAction(id);
        if (!step.action)
            return fail();
    }
    unsigned char goal;
    if (!read(&temp.iCurrentAction, 4) || temp.iCurrentAction > count || !read(&goal, 1))
        return fail();
    auto* loadedGoal = CombatGoal_GetGoal(goal);
    if (!loadedGoal && goal != 0xff)
        return fail();
    std::swap(pPlanSteps, temp.pPlanSteps);
    std::swap(iLength, temp.iLength);
    iCurrentAction = temp.iCurrentAction;
    pGoal = loadedGoal;
    iCombatLocation = -1;
    return true;
}
