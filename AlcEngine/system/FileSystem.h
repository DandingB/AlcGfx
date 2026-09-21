#include "FileTypes.h"
#include "graphics/Mesh.h"
#include "graphics/Texture2D.h"
#include "graphics/Material.h"
#include "animation/Animation.h"

AlcPixelFormat ToAlcPixelFormat(AlcTextureFormat format);

bool LoadMesh(std::string filename, AlcMesh** out_mesh, AlcUUID* out_uuid, AlcGraphicsDevice* device);
bool LoadSkinnedMesh(std::string filename, AlcMeshSkinned** out_mesh, AlcUUID* out_uuid, AlcGraphicsDevice* device);
bool LoadAnimation(std::string filename, AlcAnimation** out_anim, AlcUUID* out_uuid);
bool LoadSkeleton(std::string filename, AlcSkeleton* out_skeleton, AlcUUID* out_uuid);
bool LoadTexture(std::string filename, AlcTexture2D** out_tex, AlcUUID* out_uuid, AlcGraphicsDevice* device);
bool LoadMaterial(std::string infile, AlcMaterial** out_m, AlcUUID* out_uuid, AlcGraphicsDevice* device);
bool LoadMaterialInstance(std::string infile, AlcMaterialInstance** out_mi, AlcUUID* out_uuid);