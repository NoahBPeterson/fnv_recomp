#pragma once

class NiShader;

// The PC table in BSShaderManager::GetShader calls zero-argument factories.
// Each returns a borrowed pointer. The cache takes the owning reference.
namespace BSShaderFactories {
NiShader* CreateShadowLight();
NiShader* CreateTallGrass();
NiShader* CreateDistantLOD();
NiShader* CreateSpeedTreeBranch();
NiShader* CreateSpeedTreeFrond();
NiShader* CreateSpeedTreeLeaf();
NiShader* CreateBloodSplatter();
NiShader* CreateDistantTree();
NiShader* CreateDebug();
NiShader* CreateSky();
NiShader* CreateHair();
NiShader* CreateSkin();
NiShader* CreateParallax();
NiShader* CreateGeometryDecal();
NiShader* CreateWater();
NiShader* CreateParticle();
NiShader* CreateBolt();
NiShader* CreateBeam();
NiShader* CreateLighting30();
NiShader* CreatePrecipitation();
NiShader* CreateTile();
NiShader* CreateNoLighting();
NiShader* CreateVolumetricFog();

void DrawDebugSlots(NiShader* shader, void* destination);
}
