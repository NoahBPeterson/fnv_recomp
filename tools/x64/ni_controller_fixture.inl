#pragma once
// Win32 test only. The scene stream provides the RTTI getter and all the
// dispatch methods under test. No animation assets or controller I/O here.
#include "NiTimeController.h"
#include <cstdlib>

NiTimeController::NiTimeController() = default;
NiTimeController::~NiTimeController() = default;
void NiTimeController::LoadBinary(NiStream&) { std::abort(); }
void NiTimeController::LinkObject(NiStream&) { std::abort(); }
bool NiTimeController::RegisterStreamables(NiStream&) { std::abort(); }
void NiTimeController::ProcessClone(CloningProcess&) { std::abort(); }
void NiTimeController::Start(float) { std::abort(); }
void NiTimeController::Stop() { std::abort(); }
void NiTimeController::Update(NiUpdateData&) { std::abort(); }
void NiTimeController::SetTarget(NiObjectNET*) { std::abort(); }
float NiTimeController::ComputeScaledTime(float) { std::abort(); }
void NiTimeController::SaveBinary(NiStream&) { std::abort(); }
bool NiTimeController::IsEqual(NiObject*) const { std::abort(); }
void NiTimeController::Unk_2C() { std::abort(); }
#ifndef FNV_TEST_CONTROLLER_VIEWERS
void NiTimeController::GetViewerStrings(NiViewerStringsArray*) { std::abort(); }
#endif
