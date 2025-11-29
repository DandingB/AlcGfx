#include "FileSystem.h"

bool LoadMesh(std::string filename, AlcMesh*& out_mesh, AlcGraphicsDevice* device)
{
    FILE* file = fopen(filename.c_str(), "rb");

    AlcFileHeader header;
    fread(&header, sizeof(AlcFileHeader), 1, file);

    if (header.magic != 0x31434C41 || header.type != AlcFileType::MESH)
        return false;

    AlcFileMeshHeader meshHeader;
    fread(&meshHeader, sizeof(AlcFileMeshHeader), 1, file);

    std::vector<AlcMeshSubset> meshSubsets;
    meshSubsets.reserve(meshHeader.m_SubsetCount);

    for (uint32_t i = 0; i < meshHeader.m_SubsetCount; i++)
    {

        std::vector<AlcVertex> vertecies;
        std::vector<uint32_t> indecies;

        AlcFileMeshSubsetHeader fileheader;
        fread(&fileheader, sizeof(AlcFileMeshSubsetHeader), 1, file);

        vertecies.resize(fileheader.m_VertexCount);
        indecies.resize(fileheader.m_IndexCount);

        fread(vertecies.data(), sizeof(AlcVertex) * fileheader.m_VertexCount, 1, file);
        fread(indecies.data(), sizeof(uint32_t) * fileheader.m_IndexCount, 1, file);

        AlcBufferDesc vdesc = {};
        vdesc.access = Shared;
        vdesc.size = sizeof(AlcVertex) * fileheader.m_VertexCount;
        AlcBuffer* vertexBuffer = device->CreateBuffer(vdesc);

        AlcBufferDesc idesc = {};
        idesc.access = Shared;
        idesc.size = sizeof(uint32_t) * fileheader.m_IndexCount;
        AlcBuffer* indexBuffer = device->CreateBuffer(idesc);

        memcpy(vertexBuffer->Data(), vertecies.data(), sizeof(AlcVertex) * fileheader.m_VertexCount);
        memcpy(indexBuffer->Data(), indecies.data(), sizeof(uint32_t) * fileheader.m_IndexCount);

        meshSubsets.emplace_back( AlcMeshSubset(vertexBuffer, indexBuffer, fileheader.m_IndexCount) );
    }

    out_mesh = new AlcMesh(std::move(meshSubsets));

    fclose(file);
    return true;
}
