#include "GfxApiBase.h"
#include <vector>

class AlcMeshSubset
{
public:
	AlcMeshSubset();
	~AlcMeshSubset();

private:

};

class AlcMesh
{
public:
	AlcMesh();
	~AlcMesh();

private:
	std::vector<AlcMeshSubset> m_MeshSubsets;
};

class AlcMeshSkinned : public AlcMesh
{

};