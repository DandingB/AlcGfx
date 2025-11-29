#include "GfxApiBase.h"
#include <vector>
#include "math/math.h"


struct AlcVertex
{
	alc::vec3 position;
	alc::vec2 texcoords;
	alc::vec3 normal;
	alc::vec3 tangent;
};

struct AlcVertexSkinned
{
	alc::vec3 position;
	alc::vec2 texcoords;
	alc::vec3 normal;
	alc::vec3 tangent;
	int		  bones[4];
	float	  weights[4];	
};


class AlcMeshSubset
{
public:
	AlcMeshSubset(AlcBuffer* vertexBuffer, AlcBuffer* indexBuffer, uint32_t numIndicies);
	~AlcMeshSubset();

	inline AlcBuffer* GetVertexBuffer() { return m_VertexBuffer; }
	inline AlcBuffer* GetIndexBuffer() { return m_IndexBuffer; }
	inline uint32_t   GetNumIndicies() { return m_NumIndicies; }

private:
	AlcBuffer* m_VertexBuffer;
	AlcBuffer* m_IndexBuffer;
	uint32_t m_NumIndicies;
};


class AlcMesh
{
public:
	AlcMesh(std::vector<AlcMeshSubset> subsets);
	~AlcMesh();

	void DrawMesh(AlcCommandBuffer* commandBuffer);

private:
	std::vector<AlcMeshSubset> m_MeshSubsets;
};


class AlcMeshSkinned : public AlcMesh
{

};