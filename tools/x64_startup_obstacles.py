"""Connect the native obstacle batch to the frame and worker dispatchers."""

from x64_startup_tasks import replace_region

PATH = 'src/fallout_shared/pathfinding/'


def port_obstacles(source, path):
    if path == 'src/bsaudio/bsaudiomanager_ob1_variant.cpp':
        # These records carry a scene reference, not a multiply inherited NavMesh.
        source = replace_region(source, 'inline NavMeshPtr::NavMeshPtr(RefObject*', 'inline NP::NP(')
        start = source.index('namespace fnv_00adb1a0 {')
        end = source.index('}  // namespace fnv_00adb3e0', start)
        audio = source[start:end].replace('NavMeshPtr', 'NiPointer<NiRefObject>')
        audio = audio.replace('(::RefObject*)0', 'static_cast<NiRefObject*>(nullptr)')
        audio = audio.replace('struct Host\n{\n    bool BSAudioManager_IsPlaying(unsigned int);\n'
                              '    void BSAudioManager_ComposeMessage(int, int, int, int, NiPointer<NiRefObject>, NiPoint3);',
                              'struct Host : fnv_00adb1a0::Host\n{\n    bool BSAudioManager_IsPlaying(unsigned int);')
        return source[:start] + audio + source[end:]
    if path == 'src/staging/blk_00c40000_od_ob1_variant.cpp':
        # The matched portal helper only pads the caller's instruction count.
        source = replace_region(source, '__forceinline NavMeshPtr::NavMeshPtr(NavObject*', 'struct OwnerC5',
                                '#include "BSSimpleArray.h"\n#include <new>\n')
        source = source.replace('    S2f850 unk68;', '    BSSimpleArray<NiPointer<NiRefObject>> unk68;')
        return replace_region(source, '        NavMeshPtr local(reinterpret_cast<NavObject*>(apNode));',
                              '\n    }\n}', '''        auto& nodes = unk68;
        if (nodes.iSize == nodes.SimpleArrayStorage) {
            if (nodes.iSize > UINT_MAX - 1024) throw std::bad_alloc();
            unsigned capacity = nodes.iSize + 1024;
            auto* buffer = nodes._Allocate(capacity);
            if (!buffer) throw std::bad_alloc();
            for (unsigned i = 0; i < nodes.iSize; ++i) {
                new (buffer + i) NiPointer<NiRefObject>(nodes.pBuffer[i]);
                nodes.pBuffer[i].~NiPointer();
            }
            if (nodes.pBuffer) nodes._Deallocate(nodes.pBuffer);
            nodes.pBuffer = buffer;
            nodes.SimpleArrayStorage = capacity;
        }
        new (nodes.pBuffer + nodes.iSize) NiPointer<NiRefObject>(apNode);
        ++nodes.iSize;''')
    if path == 'include/hkpWorldObject.h':
        return '#include <stdint.h>\n' + source.replace('hkUlong m_userData;', 'uintptr_t m_userData;')
    if path == 'include/NavMeshObstacleManager.h':
        return source[:source.index('// pdb: class NavMeshObstacleManager,')] + '#include "fnv_native_obstacles.h"\n'
    if path == 'src/fallout/misc/main.cpp':
        for decl in ('Receiver86* __cdecl ', 'Service* __cdecl ', 'FUN_006c09f0_mgr* '):
            source = source.replace(decl + 'GetNavMeshObstacleManager();', '')
        source = source.replace('GetNavMeshObstacleManager()->NavMeshObstacleManager_',
                                '::NavMeshObstacleManager::GetSingleton()->')
        source = source.replace('GetSingleton()->CreateListeners();', 'GetSingleton()->Initialize();')
        source = source.replace('*DAT_011d73e4.FUN_00408d60()', '*::g_011d73e4.FUN_00408d60()')
        return '#include "fnv_native_obstacles.h"\n' + source
    if path == PATH + 'navmeshobstaclemanager_h_unit.cpp':
        return '#include "fnv_native_obstacles.inl"\n'
    if path == 'include/ObstacleTaskData.h':
        source = replace_region(source, 'class NavMeshEdgeReference;', 'class ParentChildLinks',
                                '#include "fnv_native_obstacle_operation.h"\n#include <vector>\n\n')
        source = source.replace('BSSimpleArray<NavMeshEdgeReference, 1024>', 'std::vector<NavMeshEdgeReference>')
        return source.replace('BSSimpleArray<ObstacleTask, 1024>', 'std::vector<ObstacleTask>')
    if path == PATH + 'navmeshrender_decls.h':
        return replace_region(source, 'enum OBSTACLE_TASK_RESULT', '#include "../../../include/NiTMap.h"',
                              '#include "fnv_native_obstacle_operation.h"\n')
    if path == PATH + 'navmeshobstacletask_decls.h':
        source = replace_region(source, 'class ObstacleSource\n', 'class BGSLoadGameBuffer;',
                                '#include "ReferenceObstacleArray.h"\n')
        return source[:source.index('#define OPERATION_AT')] + '#endif\n'
    if path == PATH + 'navmeshrender.cpp':
        source = replace_region(source, '// @fnv 0x006c49e0', '// Stores the obstacle pointer')
        return source.replace(': m_spRegisteredObstacle(0)', ': m_spRegisteredObstacle(0), m_kResult(1)')
    if path == PATH + 'navmeshobstacletask.cpp':
        return port_operations(source)
    if path != PATH + 'navmeshobstaclemanager.cpp':
        return source
    singleton = '::NavMeshObstacleManager::GetSingleton()->'
    source = replace_region(source, '            for (i = 0; i < ((NavmeshobstaclemanagerOffset08View*)((unsigned int)*(Flt*)&spArray',
                            '            ((MapH*)((char*)this + 0x110))', '''
            struct DoorRecords : ReferenceObstacleArray {
                BSSimpleArray<NiPointer<ObstacleData>, 1024> obstacles;
            };
            const auto& records = static_cast<DoorRecords*>(spArray.m_pObject)->obstacles;
            for (i = 0; i < records.iSize; ++i) {
                auto& item = records.pBuffer[i];
                auto& meshes = item->kNavMeshInfos;
                for (unsigned j = 0; j < meshes.count; ++j)
                    ::NavMeshObstacleManager::GetSingleton()->TaskForMesh(meshes.data[j])
                        ->AddOperation(item, OBSTACLE_TASK_TYPE_OBSTACLE_TASK_TYPE_REMOVE_DOOR);
            }
''')
    source = source.replace('                    NavMeshObstacleManager_AddTask(kMeshes.FUN_00877a30(j)->GetNavMeshInfo_0068efb0())->FUN_006c7a30(spObst, 0x10);',
                            '''                    auto* mesh = reinterpret_cast<NavMesh*>(kMeshes.FUN_00877a30(j).operator->());
                    ::NavMeshObstacleManager::GetSingleton()->TaskForMesh(mesh->pNavMeshInfo)
                        ->AddOperation(reinterpret_cast<NiPointer<ObstacleData>&>(spObst),
                                       OBSTACLE_TASK_TYPE_OBSTACLE_TASK_TYPE_ADD_OBSTACLE);''')
    source = source.replace('                NavMeshObstacleManager_AddTask(*reinterpret_cast<ObView*>(item.operator->())->arr.FUN_00877a30(j))->FUN_006c7a30(item, 0x20);',
                            '''                ::NavMeshObstacleManager::GetSingleton()->TaskForMesh(item->kNavMeshInfos.data[j])
                    ->AddOperation(item, OBSTACLE_TASK_TYPE_OBSTACLE_TASK_TYPE_REMOVE_OBSTACLE);''')
    source = source.replace('reinterpret_cast<ObView*>(item.operator->())->arr.FUN_0044ddc0()', 'item->kNavMeshInfos.count')
    source = replace_region(source, '                            NavMeshObstacleManager_AddTask(kArr.FUN_00877a30(j)',
                            '                            ((HolderX*)spScreenData.operator->())', '''
                            auto* mesh = reinterpret_cast<NavMesh*>(kArr.FUN_00877a30(j).operator->());
                            auto& item = ((HolderX*)spScreenData.operator->())->arr.FUN_00877a30(i);
                            ::NavMeshObstacleManager::GetSingleton()->TaskForMesh(mesh->pNavMeshInfo)
                                ->AddOperation(reinterpret_cast<NiPointer<ObstacleData>&>(item),
                                               OBSTACLE_TASK_TYPE_OBSTACLE_TASK_TYPE_ADD_DOOR);
''')
    for old, method in (
        ('((NMOM*)this)->GetProcessedTaskCount()', singleton + 'GetProcessedTaskCount()'),
        ('((NMOM*)this)->GetBackgroundTaskCount()', singleton + 'GetBackgroundTaskCount()'),
        ('NavMeshObstacleManager_DeleteCurrentTasks((char*)this);', singleton + 'ClearBackgroundTasks();'),
        ('((NMOM*)this)->NavMeshObstacleManager_QueueTasks();', singleton + 'QueueObstacleTasks();'),
        ('= FUN_006c3920();', '= ' + singleton + 'GetProcessedTaskCount();'),
        ('= FUN_006c3970();', '= ' + singleton + 'GetBackgroundTaskCount();'),
        ('            NavMeshObstacleManager_QueueTasks();', '            ' + singleton + 'QueueObstacleTasks();'),
        ('                NavMeshObstacleManager_DeleteCurrentTasks();', '                ' + singleton + 'ClearBackgroundTasks();'),
        ('            NavMeshObstacleManager_ProcessDeactivatedObstacles();', '            ' + singleton + 'ProcessDeactivatedObstacles();'),
        ('            FUN_006c49e0();', '            ' + singleton + 'ProcessActivatedObstacles();'),
        ('((ArrayShell*)((char*)this + 0x12c))->GetHavokWorldObjectCountInSceneGraph_0084e3a0() > 0',
         singleton + 'HasPendingTasks()'),
    ):
        source = source.replace(old, method)
    source = replace_region(source, '        ((ObsMap_c1190*)((char*)this + 0xe0))', '        if (spObst->m_spKind',
                            '        NavMeshObstacleManager::GetSingleton()->TrackObstacle('
                            'reinterpret_cast<ObstacleData*>(spObst.operator->()));\n')
    source = source.replace('            NavMeshObstacleManager_AddObstacleToUpdateList(spObst->m_spKind);',
                            '            NavMeshObstacleManager::GetSingleton()->BodyChanged('
                            'reinterpret_cast<bhkRigidBody*>(spObst->m_spKind.operator->()), true);')
    for first, stop in (
        ("// Locks the manager's lock, appends task", '// @fnv 0x006c47e0'),
        ('// Deletes every object stored in the array at this+0x14c', 'void __cdecl Deallocate(void*);'),
        ('struct FUN_006c07d0_shell', 'struct Actor;'),
        ('namespace fnv_006c5ec0 {', 'extern int DAT_0106c5e0;'),
        ('void* __cdecl bhkEntity_Getbhk(void const*);', 'struct FUN_006c0210_shell'),
        ('class TargetObj\n{', '// ReferenceObstacleArray lifetime migration'),
        ('// FUN_006c0190\n', 'struct ObstacleManagerBase'),
        ('namespace fnv_006c0720 {', 'namespace fnv_006c5ff0 {'),
        ('namespace fnv_006c5ce0 {', 'namespace fnv_006c39c0 {'),
    ):
        source = replace_region(source, first, stop)
    return source


def port_operations(source):
    # Both the worker and CommitObstacleTask consume this same owned array.
    source = source.replace('    NavMeshObstacleManager::GetSingleton()->GetCharPtrAtOffset()->Lock();\n', '')
    source = replace_region(source, 'struct FUN_006c7e00\n', '// @fnv 0x006c8150',
                            'int __cdecl CompareObstacleEntries(const void*, const void*);\n')
    source = replace_region(source, '    ((Helper_006c8980*', 'void __cdecl operator delete(void*);', '''
    std::sort(Operations.begin(), Operations.end(), [](const ObstacleTask& a, const ObstacleTask& b) {
        return CompareObstacleEntries(&a, &b) < 0;
    });
}

''')
    source = replace_region(source, 'struct FUN_006c85c0_shell', '// @fnv 0x006c7e60')
    source = replace_region(source, 'struct Element16\n', 'struct ObstacleCellChild')
    for name in ('Operations', 'm_kParentChildLinks.parents', 'm_kParentChildLinks.children'):
        source = source.replace(f'{name}.GetSize()', f'{name}.size()')
        for macro in ('EDGE_AT', 'OPERATION_AT'):
            source = source.replace(f'{macro}({name}, i)', f'{name}[i]')
    source = source.replace('Operations.GetAt(i)', 'Operations[i]')
    source = source.replace('Operations.Remove(i, true)', 'Operations.erase(Operations.begin() + i)')
    source = source.replace('Operations.AppendValue(ObstacleTask(apObstacle, aeType, navMesh))',
                            'Operations.emplace_back(apObstacle, aeType, navMesh)')
    source = source.replace('NAVMESH_FROM(m_spSourceNavMesh)', 'm_spSourceNavMesh.m_pObject')
    source = source.replace('NAVMESH_FROM(m_spWorkingNavMesh)', 'm_spWorkingNavMesh.m_pObject')
    source = source.replace('OBSTACLE_FROM(Operations[i].m_spRegisteredObstacle)',
                            'Operations[i].m_spRegisteredObstacle.operator->()')
    source = source.replace('->source->id', '->m_pReferenceObstacleArray->formID')
    source = source.replace('srcptr = 0x%08x', 'srcptr = %p')
    return '#include <algorithm>\n' + source
