#include "FileSystem.h"


AlcPixelFormat ToAlcPixelFormat(AlcTextureFormat format)
{
    switch (format)
    {
    case AlcTextureFormat::R8G8B8A8_UNORM:      return AlcPixelFormat::R8G8B8A8_UNORM;
    case AlcTextureFormat::R8G8B8A8_UNORM_SRGB: return AlcPixelFormat::R8G8B8A8_UNORM_SRGB;
    case AlcTextureFormat::R32G32B32A32_Float:  return AlcPixelFormat::R32G32B32A32_Float;
    case AlcTextureFormat::R16G16B16A16_Float:  return AlcPixelFormat::R16G16B16A16_Float;
    case AlcTextureFormat::BC1_UNORM:           return AlcPixelFormat::BC1_UNORM;
    case AlcTextureFormat::BC2_UNORM:           return AlcPixelFormat::BC2_UNORM;
    case AlcTextureFormat::BC3_UNORM:           return AlcPixelFormat::BC3_UNORM;
    case AlcTextureFormat::BC1_UNORM_SRGB:      return AlcPixelFormat::BC1_UNORM_SRGB;
    case AlcTextureFormat::BC2_UNORM_SRGB:      return AlcPixelFormat::BC2_UNORM_SRGB;
    case AlcTextureFormat::BC3_UNORM_SRGB:      return AlcPixelFormat::BC3_UNORM_SRGB;
    }
    return AlcPixelFormat::Unknown;
}


bool LoadMesh(std::string filename, AlcMesh** out_mesh, AlcUUID* out_uuid, AlcGraphicsDevice* device)
{
    FILE* file = fopen(filename.c_str(), "rb");

    AlcFileHeader header;
    fread(&header, sizeof(AlcFileHeader), 1, file);

    if (header.magic != 0x31434C41 || header.type != AlcFileType::MESH)
        return false;

    if (out_uuid)
        *out_uuid = header.uuid;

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
		vdesc.usage = AlcBufferUsage::ShaderRead;
        vdesc.cpu_access = AlcCpuAccess::Shared;
        vdesc.size = sizeof(AlcVertex) * fileheader.m_VertexCount;
        AlcBuffer* vertexBuffer = device->CreateBuffer(vdesc);

        AlcBufferDesc idesc = {};
        idesc.usage = AlcBufferUsage::ShaderRead;
        idesc.cpu_access = AlcCpuAccess::Shared;
        idesc.size = sizeof(uint32_t) * fileheader.m_IndexCount;
        AlcBuffer* indexBuffer = device->CreateBuffer(idesc);

        memcpy(vertexBuffer->Data(), vertecies.data(), sizeof(AlcVertex) * fileheader.m_VertexCount);
        memcpy(indexBuffer->Data(), indecies.data(), sizeof(uint32_t) * fileheader.m_IndexCount);

        // Calculate bounding box
        alc::vec3 minBound{ FLT_MAX, FLT_MAX, FLT_MAX };
        alc::vec3 maxBound{ -FLT_MAX, -FLT_MAX, -FLT_MAX };
        for (AlcVertex& vert : vertecies)
        {
            minBound.x = std::min(minBound.x, vert.position.x);
            minBound.y = std::min(minBound.y, vert.position.y);
            minBound.z = std::min(minBound.z, vert.position.z);
            maxBound.x = std::max(maxBound.x, vert.position.x);
            maxBound.y = std::max(maxBound.y, vert.position.y);
            maxBound.z = std::max(maxBound.z, vert.position.z);
        }
        alc::AABB boundingBox = alc::AABB::FromMinMax(minBound, maxBound);

        meshSubsets.emplace_back( vertexBuffer, indexBuffer, fileheader.m_IndexCount );

        meshSubsets.back().SetBoundingBox(boundingBox);
    }

    *out_mesh = new AlcMesh(std::move(meshSubsets));

    fclose(file);
    return true;
}

bool LoadSkinnedMesh(std::string filename, AlcMeshSkinned** out_mesh, AlcUUID* out_uuid, AlcGraphicsDevice* device)
{
    FILE* file = fopen(filename.c_str(), "rb");

    AlcFileHeader header;
    fread(&header, sizeof(AlcFileHeader), 1, file);

    if (header.magic != 0x31434C41 || header.type != AlcFileType::SKINNED_MESH)
        return false;

    if (out_uuid)
        *out_uuid = header.uuid;

    // Init header
    AlcFileMeshHeader meshHeader;
    fread(&meshHeader, sizeof(AlcFileMeshHeader), 1, file);

    std::vector<AlcMeshSubset> meshSubsets;
    meshSubsets.reserve(meshHeader.m_SubsetCount);

    for (uint32_t i = 0; i < meshHeader.m_SubsetCount; i++)
    {
        std::vector<AlcVertexSkinned> vertecies;
        std::vector<uint32_t> indecies;

        AlcFileMeshSubsetHeader fileheader;
        fread(&fileheader, sizeof(AlcFileMeshSubsetHeader), 1, file);

        vertecies.resize(fileheader.m_VertexCount);
        indecies.resize(fileheader.m_IndexCount);

        fread(vertecies.data(), sizeof(AlcVertexSkinned) * fileheader.m_VertexCount, 1, file);
        fread(indecies.data(), sizeof(uint32_t) * fileheader.m_IndexCount, 1, file);

        AlcBufferDesc vdesc = {};
        vdesc.usage = AlcBufferUsage::ShaderRead;
        vdesc.cpu_access = AlcCpuAccess::Shared;
        vdesc.size = sizeof(AlcVertexSkinned) * fileheader.m_VertexCount;
        AlcBuffer* vertexBuffer = device->CreateBuffer(vdesc);

        AlcBufferDesc idesc = {};
        idesc.usage = AlcBufferUsage::ShaderRead;
        idesc.cpu_access = AlcCpuAccess::Shared;
        idesc.size = sizeof(uint32_t) * fileheader.m_IndexCount;
        AlcBuffer* indexBuffer = device->CreateBuffer(idesc);

        memcpy(vertexBuffer->Data(), vertecies.data(), sizeof(AlcVertexSkinned) * fileheader.m_VertexCount);
        memcpy(indexBuffer->Data(), indecies.data(), sizeof(uint32_t) * fileheader.m_IndexCount);

        // Calculate bounding box
        alc::vec3 minBound{ FLT_MAX, FLT_MAX, FLT_MAX };
        alc::vec3 maxBound{ -FLT_MAX, -FLT_MAX, -FLT_MAX };
        for (AlcVertexSkinned& vert : vertecies)
        {
            minBound.x = std::min(minBound.x, vert.position.x);
            minBound.y = std::min(minBound.y, vert.position.y);
            minBound.z = std::min(minBound.z, vert.position.z);
            maxBound.x = std::max(maxBound.x, vert.position.x);
            maxBound.y = std::max(maxBound.y, vert.position.y);
            maxBound.z = std::max(maxBound.z, vert.position.z);
        }
        alc::AABB boundingBox = alc::AABB::FromMinMax(minBound, maxBound);

        meshSubsets.emplace_back(vertexBuffer, indexBuffer, fileheader.m_IndexCount);

        meshSubsets.back().SetBoundingBox(boundingBox);
    }

    uint32_t boneCount = 0;
    fread(&boneCount, sizeof(uint32_t), 1, file);

    AlcSkeleton skeleton;

    for (uint32_t i = 0; i < boneCount; i++)
    {
        AlcBone bone;
        uint32_t strSize = 0;
        fread(&strSize, sizeof(uint32_t), 1, file);
        bone.m_Name.resize(strSize);
        fread(&bone.m_Name[0], strSize, 1, file);
        fread(&bone.m_OffsetMatrix, sizeof(alc::mat4), 1, file);
        fread(&bone.m_OffsetMatrixLocal, sizeof(alc::mat4), 1, file);
        fread(&bone.m_Parent, sizeof(int), 1, file);

        //bone.mTransformation = XMMatrixIdentity();

        skeleton.push_back(bone);
    }


    *out_mesh = new AlcMeshSkinned(std::move(meshSubsets), std::move(skeleton));

    fclose(file);
    return true;

}

bool LoadAnimation(std::string filename, AlcAnimation** out_anim, AlcUUID* out_uuid)
{
    FILE* file = fopen(filename.c_str(), "rb");

    AlcFileHeader header;
    fread(&header, sizeof(AlcFileHeader), 1, file);

    if (header.magic != 0x31434C41 || header.type != AlcFileType::ANIMATION)
        return false;

    if (out_uuid)
        *out_uuid = header.uuid;

    AlcAnimation* anim = new AlcAnimation;

    AlcFileAnimation_Header animationHeader;
    fread(&animationHeader, sizeof(AlcFileAnimation_Header), 1, file);

    anim->m_Duration = animationHeader.duration;
    anim->m_Rate = animationHeader.rate;

    for (uint32_t i = 0; i < animationHeader.numChannels; i++)
    {
        AlcAnimChannel channel;
        AlcFileAnimationChannel_Header channelHeader;

        uint32_t strSize;
        fread(&strSize, sizeof(uint32_t), 1, file);
        channelHeader.name.resize(strSize);
        fread((void*)channelHeader.name.data(), strSize, 1, file);
        fread(&channelHeader.numPositionKeys, sizeof(uint32_t), 1, file);
        fread(&channelHeader.numRotationKeys, sizeof(uint32_t), 1, file);
        fread(&channelHeader.numScalingKeys, sizeof(uint32_t), 1, file);

        channel.m_Name = channelHeader.name;

        std::vector<AlcFileAnimKey> posKeys(channelHeader.numPositionKeys);
        fread(posKeys.data(), sizeof(AlcFileAnimKey), channelHeader.numPositionKeys, file);

        std::vector<AlcFileAnimKey> rotKeys(channelHeader.numRotationKeys);
        fread(rotKeys.data(), sizeof(AlcFileAnimKey), channelHeader.numRotationKeys, file);

        std::vector<AlcFileAnimKey> scaleKeys(channelHeader.numScalingKeys);
        fread(scaleKeys.data(), sizeof(AlcFileAnimKey), channelHeader.numScalingKeys, file);

        for (AlcFileAnimKey& key : posKeys)
            channel.m_PositionKeys.push_back({ key.time, {key.x, key.y, key.z} });

        for (AlcFileAnimKey& key : rotKeys)
            channel.m_RotationKeys.push_back({ key.time, {key.w, key.x, key.y, key.z} });

        for (AlcFileAnimKey& key : scaleKeys)
            channel.m_ScalingKeys.push_back({ key.time, {key.x, key.y, key.z} });

        anim->m_Channels.push_back(channel);
    }

    *out_anim = anim;

    fclose(file);
    return true;
}

bool LoadSkeleton(std::string filename, AlcSkeleton* out_skeleton, AlcUUID* out_uuid)
{
    FILE* file = fopen(filename.c_str(), "rb");

    AlcFileHeader header;
    fread(&header, sizeof(AlcFileHeader), 1, file);

    if (header.magic != 0x31434C41 || header.type != AlcFileType::SKINNED_MESH)
        return false;

    if (out_uuid)
        *out_uuid = header.uuid;

    // Init header
    AlcFileMeshHeader meshHeader;
    fread(&meshHeader, sizeof(AlcFileMeshHeader), 1, file);

    for (uint32_t i = 0; i < meshHeader.m_SubsetCount; i++)
    {
        std::vector<AlcVertexSkinned> vertecies;
        std::vector<uint32_t> indecies;

        AlcFileMeshSubsetHeader fileheader;
        fread(&fileheader, sizeof(AlcFileMeshSubsetHeader), 1, file);

        vertecies.resize(fileheader.m_VertexCount);
        indecies.resize(fileheader.m_IndexCount);

        fread(vertecies.data(), sizeof(AlcVertexSkinned) * fileheader.m_VertexCount, 1, file);
        fread(indecies.data(), sizeof(uint32_t) * fileheader.m_IndexCount, 1, file);
    }

    uint32_t boneCount = 0;
    fread(&boneCount, sizeof(uint32_t), 1, file);

    for (uint32_t i = 0; i < boneCount; i++)
    {
        AlcBone bone;
        uint32_t strSize = 0;
        fread(&strSize, sizeof(uint32_t), 1, file);
        bone.m_Name.resize(strSize);
        fread(&bone.m_Name[0], strSize, 1, file);
        fread(&bone.m_OffsetMatrix, sizeof(alc::mat4), 1, file);
        fread(&bone.m_OffsetMatrixLocal, sizeof(alc::mat4), 1, file);
        fread(&bone.m_Parent, sizeof(int), 1, file);

        (*out_skeleton).push_back(bone);
    }

    fclose(file);
    return true;
}

bool LoadTexture(std::string filename, AlcTexture2D** out_tex, AlcUUID* out_uuid, AlcGraphicsDevice* device)
{
    FILE* file = fopen(filename.c_str(), "rb");

    AlcFileHeader header;
    fread(&header, sizeof(AlcFileHeader), 1, file);

    if (header.magic != 0x31434C41 || header.type != AlcFileType::TEXTURE)
        return false;

    if (out_uuid)
        *out_uuid = header.uuid;

    // Init header
    AlcFileTextureHeader textureHeader;
    fread(&textureHeader, sizeof(AlcFileTextureHeader), 1, file);

    std::vector<uint8_t> data;
    data.resize(textureHeader.sizeinbytes);

    fread(data.data(), 1, textureHeader.sizeinbytes, file);
    fclose(file);

    AlcPixelFormat format = ToAlcPixelFormat((AlcTextureFormat)textureHeader.format);

    AlcTextureDesc desc;
    desc.type = AlcTextureDesc::TextureType2D;
    desc.pixelFormat = format;
    desc.width = textureHeader.width;
    desc.height = textureHeader.height;
    desc.depth = textureHeader.depth;
    desc.arraySize = textureHeader.arraysize;
    desc.sampleCount = 1;
    desc.mipmapLevelCount = textureHeader.mipcount;
    desc.usage = AlcTextureUsage::ShaderRead;
    desc.access = AlcCpuAccess::Private;
    AlcTexture* texture = device->CreateTexture(desc);

    uint8_t* ptr = data.data();
    uint32_t width = textureHeader.width;
    std::vector<AlcTextureData> subresources(textureHeader.mipcount);
    for (uint32_t i = 0; i < textureHeader.mipcount; i++)
    {
        subresources[i].pData = ptr;
        subresources[i].rowPitch = BytesPerRow(format, width);
        subresources[i].slicePitch = subresources[i].rowPitch * (width / 4);
        width = width / 2;
        ptr += subresources[i].slicePitch;
    }

    device->CopyToTexture(texture, subresources.data(), subresources.size());

    AlcTextureViewDesc viewDesc = {};
	viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
	viewDesc.pixelFormat = format;
	viewDesc.baseMipLevel = 0;
	viewDesc.mipCount = textureHeader.mipcount;
	viewDesc.baseArrayLayer = 0;
	viewDesc.arraySize = textureHeader.arraysize;

	AlcTextureView* view = device->CreateTextureView(viewDesc, texture);

	*out_tex = new AlcTexture2D(texture, view);

    return true;
}

bool LoadMaterial(std::string infile, AlcMaterial** out_m, AlcUUID* out_uuid, AlcGraphicsDevice* device)
{
    FILE* file = fopen(infile.c_str(), "rb");

    AlcFileHeader header;
    fread(&header, sizeof(AlcFileHeader), 1, file);

    if (header.magic != 0x31434C41 || header.type != AlcFileType::MATERIAL)
        return false;

    if (out_uuid)
        *out_uuid = header.uuid;

    AlcFileMaterial_Header matHeader;
    fread(&matHeader, sizeof(AlcFileMaterial_Header), 1, file);

    AlcMaterialDesc matDesc = {};
    matDesc.constantTextures.resize(matHeader.numConstantTextures);
    matDesc.parameters.resize(matHeader.numParameters);

    for (size_t i = 0; i < matHeader.numConstantTextures; i++)
    {
        fread(&matDesc.constantTextures[i], sizeof(AlcUUID), 1, file);
    }

    for (size_t i = 0; i < matHeader.numParameters; i++)
    {
        AlcFileMaterialParam_Header paramHeader;
        fread(&paramHeader, sizeof(AlcFileMaterialParam_Header), 1, file);
        matDesc.parameters[i].type = (ParamType)paramHeader.parameterType;
    }

    std::string psFile = "_BUILD/shaders/" + std::string(matHeader.pixelShader);
    AlcShader ps(psFile);
    matDesc.pixelShader = &ps;
    matDesc.twoSided = false;

    AlcMaterial* mat = new AlcMaterial(matDesc, device);

    *out_m = mat;

    fclose(file);
    return true;
}




bool LoadMaterialInstance(std::string infile, AlcMaterialInstance** out_mi, AlcUUID* out_uuid)
{
    FILE* file = fopen(infile.c_str(), "rb");

    AlcFileHeader header;
    fread(&header, sizeof(AlcFileHeader), 1, file);

    if (header.magic != 0x31434C41 || header.type != AlcFileType::MATERIALINST)
        return false;

    if (out_uuid)
        *out_uuid = header.uuid;

    AlcFileMaterialInstance_Header instanceHeader;
    fread(&instanceHeader, sizeof(AlcFileMaterialInstance_Header), 1, file);

    AlcMaterialInstance* mi = new AlcMaterialInstance(instanceHeader.parentMaterial);

    for (size_t i = 0; i < instanceHeader.numParameters; i++)
    {
        AlcFileMaterialInstanceParam_Header parameter;
        fread(&parameter, sizeof(AlcFileMaterialInstanceParam_Header), 1, file);

        if (parameter.parameterType == (uint16_t)ParamType::Texture)
        {
            AlcUUID textureId;
            fread(&textureId, sizeof(AlcUUID), 1, file);

            mi->AddTexture(textureId);
        }
        else if (parameter.parameterType == (uint16_t)ParamType::Buffer)
        {
            uint32_t size;
            fread(&size, sizeof(uint32_t), 1, file);

            void* ptr = malloc(size);
            fread(ptr, size, 1, file);

            mi->AddData(ptr, size);
        }
    }

    *out_mi = mi;

    fclose(file);
    return true;
}

