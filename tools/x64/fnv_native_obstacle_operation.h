#pragma once

#include "NiPointer.h"
#include "NavMeshPtr.h"
#include "OBSTACLE_TASK_TYPE.h"

class ObstacleData;
class NavMeshInfo;

// 006c7d70 / 006c7e00. Sorting moves two owning pointers, not four words.
class ObstacleTask {
public:
    NiPointer<ObstacleData> m_spRegisteredObstacle;
    OBSTACLE_TASK_TYPE eType;
    unsigned int m_kResult;
    NavMeshPtr apSearchNavMesh;
    ObstacleTask(const NiPointer<ObstacleData>&, OBSTACLE_TASK_TYPE, const NavMeshPtr&);
};

static_assert(sizeof(ObstacleTask) == 2 * sizeof(void*) + 8, "obstacle operation layout");

class NavMeshEdgeReference {
public:
    NavMeshInfo* pInfo;
    unsigned int triangle;
    unsigned int edge;
};
