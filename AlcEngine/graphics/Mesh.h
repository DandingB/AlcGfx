#pragma once
#include "GfxApiBase.h"
#include "math/math.h"
#include "animation/Skeleton.h"
#include "resources/ResourceManager.h"

#include <vector>

enum class AlcVertexType
{
	Mesh_Static,
	Mesh_Skinned,
	Mesh_Custom,
};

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
	int32_t	  bones[4];
	float	  weights[4];	
};


class AlcMeshSubset
{
public:
	AlcMeshSubset(AlcBuffer* vertexBuffer, AlcBuffer* indexBuffer, uint32_t numIndicies);
	~AlcMeshSubset();

	inline AlcBuffer* GetVertexBuffer() { return m_VertexBuffer; }
	inline AlcBuffer* GetIndexBuffer()  { return m_IndexBuffer; }
	inline uint32_t   GetNumIndicies()  { return m_NumIndicies; }

	inline void       SetBoundingBox(alc::AABB& box)  { m_BoundingBox = box; }
	inline alc::AABB  GetBoundingBox()  { return m_BoundingBox; }

private:
	AlcBuffer* m_VertexBuffer;
	AlcBuffer* m_IndexBuffer;
	uint32_t   m_NumIndicies;

	alc::AABB  m_BoundingBox;
};


class AlcMesh : public AlcResource
{
public:
	AlcMesh(std::vector<AlcMeshSubset> subsets, AlcVertexType type = AlcVertexType::Mesh_Static);
	~AlcMesh();

	void DrawMesh(AlcCommandBuffer* commandBuffer);

	inline AlcVertexType GetVertexType() { return m_VertexType; }
	inline std::vector<AlcMeshSubset>& GetSubsets() { return m_MeshSubsets; }

private:
	std::vector<AlcMeshSubset> m_MeshSubsets;
	AlcVertexType m_VertexType;
};


class AlcMeshSkinned : public AlcMesh
{
public:
	AlcMeshSkinned(std::vector<AlcMeshSubset> subsets, AlcSkeleton skeleton);
	~AlcMeshSkinned();

	inline AlcSkeleton& GetSkeleton() { return m_Skeleton; }

private:
	AlcSkeleton m_Skeleton;
};