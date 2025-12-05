#include "FileTypes.h"
#include "graphics/Mesh.h"
#include "graphics/Texture.h"
#include "animation/Animation.h"

bool LoadMesh(std::string filename, AlcMesh*& out_mesh, AlcGraphicsDevice* device);
bool LoadSkinnedMesh(std::string filename, AlcMeshSkinned*& out_mesh, AlcGraphicsDevice* device);
bool LoadAnimation(std::string filename, AlcAnimation& out_anim);
bool LoadSkeleton(std::string filename, AlcSkeleton& out_skeleton);
bool LoadTexture(std::string filename, AlcTexture*& out_tex, AlcGraphicsDevice* device);