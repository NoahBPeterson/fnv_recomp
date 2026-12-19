#pragma once

class NiObject;

// Each symbol has the NiObject* (*)() ABI accepted by the native registry.
NiObject* NiExtraData_CreateObject();
NiObject* NiBooleanExtraData_CreateObject();
NiObject* NiFloatExtraData_CreateObject();
NiObject* NiIntegerExtraData_CreateObject();
NiObject* NiStringExtraData_CreateObject();
NiObject* NiBinaryExtraData_CreateObject();
NiObject* NiColorExtraData_CreateObject();
NiObject* NiFloatsExtraData_CreateObject();
NiObject* NiIntegersExtraData_CreateObject();
NiObject* NiStringsExtraData_CreateObject();
NiObject* NiSwitchStringExtraData_CreateObject();
NiObject* NiVectorExtraData_CreateObject();
NiObject* NiVertWeightsExtraData_CreateObject();
NiObject* BSXFlags_CreateObject();
