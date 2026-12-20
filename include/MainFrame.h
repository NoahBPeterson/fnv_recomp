#pragma once

template <class T> class NiPointer;
class SceneGraph;

// pdb: class Main, size 0xac (here 0x1), 25 members
class Main
{
  public:
    static NiPointer<SceneGraph> spMenuSceneGraph;

    static void CreateMenuRootNode3D();
    void OnIdle_UpdateImageSpace(bool advanceTime);
};
