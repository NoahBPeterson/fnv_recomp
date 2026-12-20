#pragma once

// PC NiObjectNET holds the chain head at +0C. Each controller owns its
// successor at +30. Keep the outgoing link alive while splicing a chain.
#ifndef FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NIPOINTER_INLINE_BODIES
#endif
#include "NiObjectNET.h"
#include "NiTimeController.h"
#include "NiLayoutCheck.h"

FNV_NI_LAYOUT_CHECK(ControllerChain_head, offsetof(NiObjectNET, m_spControllers), 0x0c, 0x18);
FNV_NI_LAYOUT_CHECK(ControllerChain_next, offsetof(NiTimeController, m_spNext), 0x30, 0x40);

// @fnv 0x00a5c000
void NiObjectNET::SetControllers(NiTimeController* controller)
{
    if (m_spControllers == controller)
        return;
    if (m_spControllers)
        m_spControllers->DecRefCount();
    m_spControllers = controller;
    if (controller)
        controller->IncRefCount();
}

// @fnv 0x00a5c050
void NiObjectNET::RemoveAllControllers()
{
    SetControllers(nullptr);
}

// @fnv 0x00a5c400
void NiObjectNET::PrependController(NiTimeController* controller)
{
    if (controller)
    {
        controller->m_spNext = m_spControllers;
        SetControllers(controller);
    }
}

// @fnv 0x00a5c480
void NiObjectNET::RemoveController(NiTimeController* controller)
{
    if (!controller)
        return;

    NiTimeController* previous = nullptr;
    auto* current = m_spControllers;
    while (current && current != controller)
    {
        previous = current;
        current = current->m_spNext.m_pObject;
    }
    if (!current)
        return;

    NiPointer<NiTimeController> retained(current);
    auto* next = current->m_spNext.m_pObject;
    if (previous)
        previous->m_spNext = next;
    else
        SetControllers(next);
    current->m_spNext = static_cast<NiTimeController*>(nullptr);
}
