#include "Mesh.h"

AlcMeshSubset::AlcMeshSubset(AlcBuffer* vertexBuffer, AlcBuffer* indexBuffer, uint32_t numIndicies) 
	: m_VertexBuffer(vertexBuffer), m_IndexBuffer(indexBuffer), m_NumIndicies(numIndicies)
{
}

AlcMeshSubset::~AlcMeshSubset()
{
	delete m_VertexBuffer;
	delete m_IndexBuffer;
}

AlcMesh::AlcMesh(std::vector<AlcMeshSubset> subsets)
	: m_MeshSubsets(std::move(subsets))
{
}

AlcMesh::~AlcMesh()
{
}

void AlcMesh::DrawMesh(AlcCommandBuffer* commandBuffer)
{
	for (AlcMeshSubset& subset : m_MeshSubsets)
	{
		commandBuffer->BindVertexBuffer(subset.GetVertexBuffer());
		commandBuffer->BindIndexBuffer(subset.GetIndexBuffer());
		commandBuffer->DrawIndexed(subset.GetNumIndicies());
	}
}

AlcMeshSkinned::AlcMeshSkinned(std::vector<AlcMeshSubset> subsets, AlcSkeleton skeleton)
	: AlcMesh(std::move(subsets)), m_Skeleton(std::move(skeleton))
{
}

AlcMeshSkinned::~AlcMeshSkinned()
{
}