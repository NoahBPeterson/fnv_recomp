"""Reconnect retail startup and teardown calls to their native owners."""

import re

from x64_startup_objects import drop_functions


MAIN = 'src/fallout/misc/main.cpp'
SYSTEM_HEADER = 'include/BSSystemUtility.h'
SYSTEM_UNIT = 'src/bssystemutilities/bssystemutility.cpp'
SYSTEM_LOADING = 'src/bssystemutilities/console/bssystemutility_console.cpp'
SYSTEM_CLASSES = {
    'bscachedrivesystemutility.cpp': ('BSCacheDriveSystemUtility', 'CacheDrive', 'af3920'),
    'bsgamedatasystemutility.cpp': ('BSGameDataSystemUtility', 'GameData', 'af39e0'),
}


def port_lifecycle(source, path):
    if path == 'src/staging/blk_00ae0000_od.cpp':
        begin = source.index('char __cdecl Runtime_EvaluateValue_00af2750()')
        end = source.index('\n}', begin) + 2
        source = ('#include "fnv_native_system_utility.h"\n' + source[:begin] + '''char __cdecl Runtime_EvaluateValue_00af2750()
{
    FnvStartup::EnsureDownloadableContentUtility();
    return 1;
}''' + source[end:])
    if path == 'src/fallout/interface/menus/loadingmenu_h_unit.cpp':
        return '#define FNV_LOADING_MENU_BODIES\n' + source
    if path == 'src/fallout/interface/menus/loadingmenu.h':
        # Keep a single external provider, even with /Od and no uses in
        # the header unit. Other units must not emit a second copy.
        start = source.index('// @fnv 0x00788730')
        end = source.index('#endif', start)
        return source[:start] + '#ifdef FNV_LOADING_MENU_BODIES\n' + source[start:end] + '#endif\n' + source[end:]
    if path == SYSTEM_HEADER:
        # Retail's slot zero is the deleting destructor at 0x00af33c0.
        # These state fields are not the similarly named loading-menu globals.
        return source.replace('    virtual int ResetSystemUtility(int);', '    virtual ~BSSystemUtility() = default;').replace(
            '    unsigned char cTitle[0x94]; // src: XBOX_RETAIL_PDB +0x4 (old: storage)', '''
    using EventCallback = void (*)(int);
    using ModeCallback = void (*)(unsigned char);
    static BSSystemUtility& QInstance();
    void SetEventCallback(EventCallback callback) noexcept { m_event = callback; }
    void SetModeCallback(ModeCallback callback) noexcept { m_modeChanged = callback; }
    void NotifyEvent(int event) const { if (m_event) m_event(event); }

private:
    char m_title[128]{};
    EventCallback m_event = nullptr;        // PC 0x004fb090 on this receiver
    ModeCallback m_modeChanged = nullptr;   // PC 0x00af3370
    bool m_visible = false;
    int m_value = 0;
    unsigned char m_mode = 0;
    unsigned char m_flags = 0;

public:''').replace('    void Update();\n', '').replace('    void* DestroyIfFlagged(unsigned int);\n', '').replace(
            '    static int s_iUpdateEnabled;\n    static BSSystemUtility* ms_pSystemUtility;', '')
    # 0x011da0c0/c4 are the loading menu and its worker, not BSSystemUtility.
    # Move all users of the names so writes cannot split the native owners.
    loading_users = {
        SYSTEM_LOADING,
        'src/fallout/interface/menus/loadingmenu.cpp',
        'src/fallout/interface/menus/startmenu.cpp',
        'src/fallout/interface/interfacemanager.cpp',
        'src/fallout/interface/interface.cpp',
        'src/staging/blk_00440000_od.cpp',
        'src/staging/blk_00780000_od.cpp',
        MAIN,
    }
    if path in loading_users:
        source = port_loading_menu_calls(source, path)
    if path.startswith('src/bssystemutilities/'):
        source = port_system_services(source, path.rsplit('/', 1)[1])
    if path == 'src/staging/blk_00840000_od.cpp':
        source = source.replace('extern "C" void* __cdecl BSSaveDataSystemUtility_GetSingleton(void);',
                                'extern "C" BSSaveDataSystemUtility* BSSaveDataSystemUtility_GetSingleton();')
        source = source.replace('static_cast<B8527D0FileSystem*>(BSSaveDataSystemUtility_GetSingleton())',
                                'reinterpret_cast<B8527D0FileSystem*>(BSSaveDataSystemUtility_GetSingleton())')
    if path == SYSTEM_UNIT:
        # Use each concrete type. In particular the string table owns eight
        # *pointers*, while the six x86 thunks were cast to tiny vtable shells.
        source = source[:source.index('struct FUN_00af2ed0_T')]
        source = source.replace('#include "bssystemutility_private.h"', '''#include "fnv_native_system_utility.h"
using namespace FnvStartup;
''')
        for call, native in {
            'BSSysInfoSystemUtility_GetSingleton()->vfn_08();': 'SystemInfo().Destroy();',
            'GetStaticSlot()->vfn_08();': 'DiscBoot().Destroy();',
            'BSSaveDataSystemUtility_GetSingleton()->vfn_08();': 'BSSaveDataSystemUtility_GetSingleton()->Destroy();',
            'GetVTableSlot8()->vfn_08();': 'SystemStrings().Destroy();',
            'BSGameDataSystemUtility_GetSingleton()->vfn_08();': 'GameData().Destroy();',
            'GetInitObj()->vfn_08();': 'CacheDrive().Destroy();',
            'BSSysInfoSystemUtility_GetSingleton()->vfn_04();': 'SystemInfo().Initialize();',
            'GetStaticSlot()->vfn_04(apcDefaultTitleID, auiDefaultParentalLevel);':
                'DiscBoot().Initialize(apcDefaultTitleID, auiDefaultParentalLevel);',
            'BSSaveDataSystemUtility_GetSingleton()->vfn_04();': 'BSSaveDataSystemUtility_GetSingleton()->vf04();',
            'GetVTableSlot8()->vfn_04();': 'SystemStrings().Initialize();',
            'BSGameDataSystemUtility_GetSingleton()->vfn_04();': 'GameData().vf04();',
            'GetInitObj()->vfn_04();': 'CacheDrive().vf04();',
            '    BSAwardsSystemUtility_Destroy();': '    DestroyAwardsUtility();',
            '    BSDLCSystemUtility_Destroy();': '    DestroyDownloadableContentUtility();',
            '    Runtime_DoNothing();\n': '', # Retail 0x00af2d30 returns immediately.
            '    IdleSystem::GetRandomGenerator();\n    FUN_00af2360();': '    InitializeAwardsUtility();',
            '    IdleSystem::Initialize();\n': '', # PC 0x00af2d20 returns immediately.
            '    Runtime_EvaluateValue_00af2750();\n': '', # Repeat QInstance with no other work.
            '    DownloadableContentManager::BSDLCSystemUtility_QInstance();': '    EnsureDownloadableContentUtility();',
            '    IdleSystem::GetRandomGenerator();\n    DestroyAwardsUtility();': '    DestroyAwardsUtility();',
            '    NetworkSystemUtility::GetRandomGenerator();': '    EnsureNetworkUtility();',
            '    IdleSystem::GetRandomGenerator().Idle();': '    UpdateAwardsUtility();',
            '    NetworkSystemUtility::GetRandomGenerator().UpdateSteamRunningFlag();': '    UpdateNetworkUtility();',
            '    DownloadableContentManager::BSDLCSystemUtility_QInstance().DoNothing_00af2c80();':
                '    TickDownloadableContentUtility();',
        }.items():
            source = source.replace(call, native)
        source = source.replace('    fnv_zlib_memset((char*)this + 4, 0, 0x80);\n'
                                '    *((unsigned char*)((char*)this + 0x94)) = 0;\n'
                                '    *((unsigned int*)((char*)this + 0x90)) = 0;\n'
                                '    *((unsigned int*)((char*)this + 0x84)) = 0;\n'
                                '    *((unsigned int*)((char*)this + 0x88)) = 0;',
                                '''    memset(m_title, 0, sizeof m_title);
    m_mode = 0;
    m_value = 0;
    m_event = nullptr;
    m_modeChanged = nullptr;''')
        source = source.replace('        fnv_CopyFilePath((char*)this + 4, length + 1, apcTitle, length);',
                                '        memcpy(m_title, apcTitle, length);\n        m_title[length] = 0;')
        begin = source.index('void BSSystemUtility::SetValue(')
        end = source.index('\n}', begin) + 2
        source = source[:begin] + '''void BSSystemUtility::SetValue(unsigned char mode)
{
    if (mode != m_mode && m_modeChanged)
        m_modeChanged(mode);
    m_mode = mode;
}''' + source[end:]
        source = drop_functions(source, r'(?m)^void BSSystemUtility::Update\(\)\s*\{')
        source = drop_functions(source, r'(?m)^void\* BSSystemUtility::DestroyIfFlagged\([^;\n]*\)\s*\{')
        return source + '''
BSSystemUtility& BSSystemUtility::QInstance()
{
    static BSSystemUtility utility;
    return utility;
}

// The actual fifth PC virtual slot (0x00b01350) always reports false.
bool BSSystemUtility::vf10(void*) { return false; }
'''
    if path == MAIN:
        source = '#include "fnv_native_steam.h"\n' + source
        source = source.replace('Receiver86* __cdecl FUN_00af2640();', '')
        source = source.replace('    void FUN_004fb090(void (*)(int));', '')
        source = source.replace('int __cdecl FUN_004fb090(...);', '')
        source = source.replace('FUN_00af2640()->FUN_004fb090(&RunModeSwitch);',
                                'BSSystemUtility::QInstance().SetEventCallback(&RunModeSwitch);')
        source = source.replace('Service* __cdecl FUN_00af2640();', '')
        source = source.replace('FUN_00af2640()->Update();', 'BSSystemUtility::QInstance().Update_00af3340();')
        source = source.replace('    void SteamAPI_SetNoCloud(int);', '')
        source = source.replace('Receiver86* __cdecl SteamAPICallbacks_GetSingleton();', '')
        source = source.replace('Service* __cdecl SteamAPICallbacks_GetSingleton();', '')
        source = source.replace('                GetDebugFlags();', '                FnvSteam::Initialize();')
        # The original 0x006ff880 writes the byte supplied by WinMain rather
        # than calling a public Steam Cloud settings API.
        source = source.replace('SteamAPICallbacks_GetSingleton()->SteamAPI_SetNoCloud(0);',
                                'FnvSteam::SetCloudAllowed(false);')
        source = source.replace('SteamAPICallbacks_GetSingleton()->SteamAPI_RunCallbacks_();',
                                'FnvSteam::PumpCallbacks();')
        source = source.replace('                Object_ClearGlobalObjectPointer_006ff620();',
                                '                FnvSteam::Shutdown();')
        # AppMemory's retail static initializer used to initialize this
        # singleton immediately after installing the allocator.
        source = source.replace('    return WinMain_0086a850(instance, previous, command_line, show);',
                                '    BSSystemUtility::QInstance().Initialize(nullptr, nullptr, 0);\n'
                                '    return WinMain_0086a850(instance, previous, command_line, show);')
    return source


def port_system_services(source, filename):
    common = '#include "fnv_native_system_utility.h"\n'
    if filename in SYSTEM_CLASSES:
        cls, accessor, addr = SYSTEM_CLASSES[filename]
        source = source[:source.index('struct FUN_00' + addr)]
        extra = '\n// The three PC game-data platform slots all return (0x00aa4a50).\n' + ''.join(
            f'void {cls}::{method}() {{}}\n' for method in ('vf0C', 'vf10', 'vf14')) if accessor == 'GameData' else ''
        return common + source + f'''
void* {cls}::vf00(unsigned flags)
{{
    if (flags & 1)
        delete this;
    return this;
}}
void {cls}::vf04() {{ Destroy(); }}
{cls}& FnvStartup::{accessor}() {{ static {cls} value{{}}; return value; }}
''' + extra
    if filename == 'bssysinfosystemutility.cpp':
        source = source[:source.index('// The shared header does not declare')]
        return common + source + '''
void* BSSysInfoSystemUtility::vf00(unsigned flags)
{
    if (flags & 1)
        delete this;
    return this;
}
BSSysInfoSystemUtility& FnvStartup::SystemInfo()
{
    static BSSysInfoSystemUtility value{};
    static const bool initialized = (value.eLanguage = BSSysInfoSystemUtility::LANGUAGE_UNKNOWN, true);
    (void)initialized;
    return value;
}
'''
    if filename == 'bsdiscbootsystemutility.cpp':
        source = source[:source.index('extern MemoryManager g_memoryManager;')]
        return common + source + '''
void* BSDiscBootSystemUtility::vf00(unsigned flags)
{
    if (flags & 1)
        delete this;
    return this;
}
BSDiscBootSystemUtility& FnvStartup::DiscBoot() { static BSDiscBootSystemUtility value{}; return value; }
'''
    if filename == 'bssystemutilitiesstrings.cpp':
        source = drop_functions(source, r'(?m)^void\* BSSystemUtilitiesStrings::DestroyIfFlagged\([^;\n]*\)\s*\{')
        return common + source + '''
BSSystemUtilitiesStrings::~BSSystemUtilitiesStrings() { Destroy(); }
void BSSystemUtilitiesStrings::Initialize() { Destroy(); }
BSSystemUtilitiesStrings& FnvStartup::SystemStrings() { static BSSystemUtilitiesStrings value{}; return value; }
'''
    if filename == 'bssavedatasystemutility.cpp':
        source = drop_functions(source, r'(?m)^void\* BSSaveDataSystemUtility::vf00\([^;\n]*\)\s*\{')
        return common + source + '''
void* BSSaveDataSystemUtility::vf00(unsigned flags)
{
    if (flags & 1)
        delete this;
    return this;
}

// These slots match the retail PC vtable at 0x010a4288.
unsigned BSSaveDataSystemUtility::vf0C(const char*, int, int) { return 0; } // 0x00aaa650
void BSSaveDataSystemUtility::vf14() {} // 0x00af3000
void BSSaveDataSystemUtility::vf18() {} // 0x00af3000
void BSSaveDataSystemUtility::vf1C(int) {} // 0x00aa4a50
void BSSaveDataSystemUtility::vf20() {} // 0x00af3000
void BSSaveDataSystemUtility::vf24() {} // 0x00af3000
void BSSaveDataSystemUtility::SetResultCallback(void (*callback)(RESULT)) { pDeleteCompleteCallback = callback; }

extern "C" BSSaveDataSystemUtility* BSSaveDataSystemUtility_GetSingleton()
{
    static BSSaveDataSystemUtility value{};
    return &value;
}
'''
    if filename == 'bsawardssystemutility_console.cpp':
        begin = source.index('namespace std {')
        end = source.index('\n}', source.index('template StandardLibrarySingletonObject&', begin)) + 2
        source = source[:begin] + source[end:]
        begin = source.index('void IdleSystem::Idle()')
        end = source.index('\n}', begin) + 2
        source = source[:begin] + 'void IdleSystem::Idle() { FnvStartup::UpdateAwardsUtility(); }' + source[end:]
        begin = source.index('bool FUN_00af2420_class::BSAwardsSystemUtility_Unlock(')
        end = source.index('\n}', begin) + 2
        source = source[:begin] + '''bool FUN_00af2420_class::BSAwardsSystemUtility_Unlock(int id)
{
    return EnqueueNativeAward(id);
}''' + source[end:]
        return ('#include "fnv_native_content.h"\n#include "fnv_native_system_utility.h"\n' + source.replace(
            '#include "bsawardssystemutility_console_decls.h"',
            '#include "bsawardssystemutility_console_decls.h"\nIdleSystem* DAT_011f7178 = nullptr;'))
    if filename == 'bsnetworksystemutility_console.cpp':
        return '#include "fnv_native_steam.h"\n' + source + '''
NetworkSystemUtility::NetworkSystemUtility() : m_bSteamRunning(false), m_callback(nullptr) {}
NetworkSystemUtility* DAT_011f7270 = nullptr;

namespace FnvStartup {
void EnsureNetworkUtility() { NetworkSystemUtility::GetRandomGenerator(); }
void UpdateNetworkUtility()
{
    auto& net = NetworkSystemUtility::GetRandomGenerator();
    const bool previous = net.m_bSteamRunning;
    net.m_bSteamRunning = FnvSteam::IsUserLoggedOn();
    if (previous != net.m_bSteamRunning && net.m_callback)
        net.m_callback(NetworkSystemUtility::NetworkStatusChanged, net.m_bSteamRunning);
}
}
'''
    return source


def port_loading_menu_calls(source, path):
    source = re.sub(r'(?m)^extern (?:LoadingMenu\* DAT_011da0c0|LoadingMenuThread\* DAT_011da0c4);\n', '', source)
    if path == SYSTEM_LOADING:
        return '''#include "BSSystemUtility.h"
#include "fnv_loading_menu_state.h"
#include "LoadingMenuThread.h"

LoadingMenu* DAT_011da0c0 = nullptr;
LoadingMenuThread* DAT_011da0c4 = nullptr;

// PC 0x0078d570: release the worker only when it is suspended.
void FnvStartup::ResumeLoadingWorker()
{
    if (DAT_011da0c4 && DAT_011da0c4->m_bSecondThreadFlag) {
        DAT_011da0c4->m_bFirstThreadFlag = false;
        DAT_011da0c4->m_kFirstSemaphore.Signal();
    }
}

void BSSystemUtility::GetRandomGenerator() // 0x0078d020
{
    if (DAT_011da0c0)
        FnvStartup::ResumeLoadingWorker();
}
'''
    if path == 'src/fallout/interface/interfacemanager.cpp':
        start = source.index('void __cdecl ResetSystemUtility()\n{')
        end = source.index('\n}', start) + 2
        source = source[:start] + '''void __cdecl ResetSystemUtility()
{
    delete DAT_011da0c4;
    DAT_011da0c4 = nullptr;
}''' + source[end:]
        source = '#include "LoadingMenuThread.h"\n' + source
    if path == 'src/staging/blk_00780000_od.cpp':
        start = source.index('void UpdateSystemUtility()\n{')
        end = source.index('\n}', start) + 2
        source = source[:start] + '''void UpdateSystemUtility()
{
    if (DAT_011da0c4) {
        DAT_011da0c4->m_bThirdThreadFlag = true;
        FnvStartup::ResumeLoadingWorker();
    }
}''' + source[end:]
        source = '#include "LoadingMenuThread.h"\n' + source
    if path == 'src/fallout/interface/menus/startmenu.cpp':
        source = source.replace('bool __fastcall UpdateLoadingScreen(int);', '')
        source = source.replace('UpdateLoadingScreen(BSSystemUtility::s_iUpdateEnabled)',
                                'DAT_011da0c0->UpdateLoadingScreen()')
        source = source.replace('extern FUN_007cfd00_cls* DAT_011da0c4;', '')
        source = source.replace('extern FUN_00789820_shell* DAT_011da0c0;', '')
        source = source.replace('DAT_011da0c4->FUN_007cfd00()', 'DAT_011da0c4->m_bSecondThreadFlag')
        source = '#include "LoadingMenu.h"\n#include "LoadingMenuThread.h"\n' + source
    source = source.replace('BSSystemUtility::s_iUpdateEnabled', 'DAT_011da0c0')
    source = source.replace('BSSystemUtility::ms_pSystemUtility', 'DAT_011da0c4')
    return '#include "fnv_loading_menu_state.h"\n' + source
