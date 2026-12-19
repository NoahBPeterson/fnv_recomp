#pragma once

#include "BSCacheDriveSystemUtility.h"
#include "BSDiscBootSystemUtility.h"
#include "BSGameDataSystemUtility.h"
#include "BSSaveDataSystemUtility.h"
#include "BSSysInfoSystemUtility.h"
#include "BSSystemUtilitiesStrings.h"

// The PC save-dialog paths and BSSystemUtility use the same save-data owner.
extern "C" BSSaveDataSystemUtility* BSSaveDataSystemUtility_GetSingleton();

namespace FnvStartup {
BSSysInfoSystemUtility& SystemInfo();
BSDiscBootSystemUtility& DiscBoot();
BSSystemUtilitiesStrings& SystemStrings();
BSGameDataSystemUtility& GameData();
BSCacheDriveSystemUtility& CacheDrive();
void InitializeAwardsUtility();
void UpdateAwardsUtility();
void DestroyAwardsUtility();
void EnsureDownloadableContentUtility();
void DestroyDownloadableContentUtility();
void TickDownloadableContentUtility();
void EnsureNetworkUtility();
void UpdateNetworkUtility();
}
