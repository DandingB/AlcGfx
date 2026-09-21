

#include <iostream>
#include <cstdio>
#include <functional>
#include <sstream>

#include "assimp/scene.h"
#include "assimp/Importer.hpp"
#include "assimp/postprocess.h"

#include "system/FileSystem.h"
#include "animation/Animation.h"
#include "animation/Skeleton.h"
#include "graphics/Material.h"

#include "FileHeaders.h"
#include "math.h"

#include "bmp.h"
#include "dds.h"

//XMMATRIX ConvertMatrix(aiMatrix4x4 inMat) {
//    return XMLoadFloat4x4(&XMFLOAT4X4(
//        inMat.a1, inMat.b1, inMat.c1, inMat.d1,
//        inMat.a2, inMat.b2, inMat.c2, inMat.d2,
//        inMat.a3, inMat.b3, inMat.c3, inMat.d3,
//        inMat.a4, inMat.b4, inMat.c4, inMat.d4));
//}

alc::mat4 ConvertMatrixAlc(aiMatrix4x4 inMat) {
    return alc::transpose(alc::mat4::from_rows(
        alc::vec4(inMat.a1, inMat.b1, inMat.c1, inMat.d1),
        alc::vec4(inMat.a2, inMat.b2, inMat.c2, inMat.d2),
        alc::vec4(inMat.a3, inMat.b3, inMat.c3, inMat.d3),
        alc::vec4(inMat.a4, inMat.b4, inMat.c4, inMat.d4)
    ));
}

AlcTextureFormat ConvertToAlcPixelFormat(DDSImage::Format format, bool sRGB)
{
    if (!sRGB)
    {
        switch (format)
        {
        case DDSImage::Format::UNKNOWN: return AlcTextureFormat::Unknown;
        case DDSImage::Format::RGBA8_UNORM: return AlcTextureFormat::R8G8B8A8_UNORM;
        case DDSImage::Format::BC1: return AlcTextureFormat::BC1_UNORM;
        case DDSImage::Format::BC2: return AlcTextureFormat::BC2_UNORM;
        case DDSImage::Format::BC3: return AlcTextureFormat::BC3_UNORM;
            //case DDSImage::Format::BC4: return AlcPixelFormat::Unknown;
            //case DDSImage::Format::BC5: return AlcPixelFormat::Unknown;
        }
    }
    else
    {
        switch (format)
        {
        case DDSImage::Format::UNKNOWN: return AlcTextureFormat::Unknown;
        case DDSImage::Format::RGBA8_UNORM: return AlcTextureFormat::R8G8B8A8_UNORM_SRGB;
        case DDSImage::Format::BC1: return AlcTextureFormat::BC1_UNORM_SRGB;
        case DDSImage::Format::BC2: return AlcTextureFormat::BC2_UNORM_SRGB;
        case DDSImage::Format::BC3: return AlcTextureFormat::BC3_UNORM_SRGB;
        }
    }
    return AlcTextureFormat::Unknown;
}


AlcUUID GetAssetUUID(std::string infile)
{
    FILE* file = fopen(infile.c_str(), "rb");
    if (!file)
		return AlcUUID(0);

    AlcFileHeader header;
    fread(&header, sizeof(AlcFileHeader), 1, file);

    if (header.magic != 0x31434C41)
        return AlcUUID(0);

    fclose(file);

    return header.uuid;
}

void ConvertTextureBMP(std::string infile, std::string outfile)
{
    AlcUUID uuid = GetAssetUUID(outfile);
    if (!uuid.ValidUUID())
        uuid = AlcUUID();

    ImageRGBA8 image;
    load_bmp_rgba(infile.c_str(), &image);

    FILE* newfile = fopen(outfile.c_str(), "wb");

    size_t sizeInBytes = image.width * image.height * 4;

    AlcFileHeader header;
    header.uuid = uuid;
    header.type = AlcFileType::TEXTURE;
    fwrite(&header, sizeof(AlcFileHeader), 1, newfile);

    AlcFileTextureHeader textureHeader;
    textureHeader.width = image.width;
    textureHeader.height = image.height;
    textureHeader.depth = 1;
    textureHeader.arraysize = 1;
    textureHeader.mipcount = 1;
    textureHeader.format = (uint16_t)AlcPixelFormat::R8G8B8A8_UNORM;
    textureHeader.sizeinbytes = sizeInBytes;

    fwrite(&textureHeader, sizeof(AlcFileTextureHeader), 1, newfile);
    fwrite(image.pixels, 1, sizeInBytes, newfile);

    fclose(newfile);

    free_image(&image);
}

void ConvertTextureDDS(std::string infile, std::string outfile, bool sRGB)
{
	AlcUUID uuid = GetAssetUUID(outfile);
    if (!uuid.ValidUUID())
        uuid = AlcUUID();

    DDSImage img;
    std::string err;
    if (!LoadDDS(infile, img, &err))
    {
        std::cerr << "Load failed: " << err << "\n";
        return;
    }

    FILE* newfile = fopen(outfile.c_str(), "wb");

    AlcFileHeader header;
    header.uuid = uuid;
    header.type = AlcFileType::TEXTURE;
    fwrite(&header, sizeof(AlcFileHeader), 1, newfile);

    AlcFileTextureHeader textureHeader;
    textureHeader.width = img.width;
    textureHeader.height = img.height;
    textureHeader.depth = 1;
    textureHeader.arraysize = 1;
    textureHeader.mipcount = img.mipCount;
    textureHeader.format = (uint16_t)ConvertToAlcPixelFormat(img.format, sRGB);
    textureHeader.sizeinbytes = img.data.size();

    fwrite(&textureHeader, sizeof(AlcFileTextureHeader), 1, newfile);
    fwrite(img.data.data(), 1, img.data.size(), newfile);

    fclose(newfile);
}


aiNode* GetRootBone(const aiScene* pScene)
{
    aiNode* rootbone = nullptr;
    std::function<void(aiNode*)> findBoneNodes = [&](aiNode* node)
    {
        if (!strcmp(node->mName.C_Str(), "RootBone"))
        {
            rootbone = node;
        }
        for (unsigned int i = 0; i < node->mNumChildren; ++i)
        {
            findBoneNodes(node->mChildren[i]);
        }
    };
    findBoneNodes(pScene->mRootNode);
    return rootbone;
}

aiNode* GetNode(const aiScene* pScene, aiString name)
{
    aiNode* rootbone = nullptr;
    std::function<void(aiNode*)> findBoneNodes = [&](aiNode* node)
        {
            if (name == node->mName)
            {
                rootbone = node;
            }
            for (unsigned int i = 0; i < node->mNumChildren; ++i)
            {
                findBoneNodes(node->mChildren[i]);
            }
        };
    findBoneNodes(pScene->mRootNode);
    return rootbone;
}

void ProcessBone(aiNode* node, uint32_t parentIndex, std::vector<AlcBone>& bonelist)
{
    uint32_t currentIndex = (uint32_t)(bonelist.size());

    AlcBone bone;
    bone.m_Name = node->mName.C_Str();
    bone.m_Parent = parentIndex;
    bone.m_OffsetMatrix = bonelist[parentIndex].m_OffsetMatrix * ConvertMatrixAlc(node->mTransformation);
    bone.m_OffsetMatrixLocal = ConvertMatrixAlc(node->mTransformation);

    bonelist.push_back(bone);

    for (uint32_t i = 0; i < node->mNumChildren; i++)
    {
        ProcessBone(node->mChildren[i], currentIndex, bonelist);
    }
}

void ProcessBoneHierarchy(const aiNode* RootBone, std::vector<AlcBone>& bonelist, alc::mat4 transform)
{
    uint32_t currentIndex = (uint32_t)(bonelist.size());

    AlcBone bone;
    bone.m_Name = RootBone->mName.C_Str();
    bone.m_Parent = -1;
    bone.m_OffsetMatrix = transform * ConvertMatrixAlc(RootBone->mTransformation);
    bone.m_OffsetMatrixLocal = ConvertMatrixAlc(RootBone->mTransformation);
    bonelist.push_back(bone);

    for (uint32_t i = 0; i < RootBone->mNumChildren; i++)
    {
        ProcessBone(RootBone->mChildren[i], currentIndex, bonelist);
    }
}


void SetVertexBoneData(AlcVertexSkinned& vertex, int boneID, float weight)
{
    for (int i = 0; i < 4; ++i)
    {
        if (vertex.bones[i] < 0)
        {
            vertex.weights[i] = weight;
            vertex.bones[i] = boneID;
            break;
        }
    }
}

void SetVertexSkinData(aiMesh* mesh, std::vector<AlcVertexSkinned>& vertexlist, std::vector<AlcBone>& bonelist)
{
    for (uint32_t boneID = 0; boneID < bonelist.size(); boneID++)
    {
        // Find the corresponding bone in aiMesh
        for (uint32_t iMeshBone = 0; iMeshBone < mesh->mNumBones; iMeshBone++)
        {
            aiBone* bone = mesh->mBones[iMeshBone];

            // If the name is the same, this must be it
            if (!strcmp(bone->mName.C_Str(), bonelist[boneID].m_Name.c_str()))
            {
                for (uint32_t iWeight = 0; iWeight < bone->mNumWeights; iWeight++)
                {
                    aiVertexWeight& weight = bone->mWeights[iWeight];
                    SetVertexBoneData(vertexlist[weight.mVertexId], boneID, weight.mWeight);
                }
                break;
            }
        }
    }
}



void WriteSubset(FILE* file, std::vector<AlcVertex>& vertecies, std::vector<uint32_t>& indecies)
{
    AlcFileMeshSubsetHeader fileheader;
    fileheader.m_VertexCount = vertecies.size();
    fileheader.m_IndexCount = indecies.size();

    fwrite(&fileheader, sizeof(AlcFileMeshSubsetHeader), 1, file);

    for (uint32_t i = 0; i < fileheader.m_VertexCount; i++)
    {
        fwrite(&vertecies[i], sizeof(AlcVertex), 1, file);
    }

    for (uint32_t i = 0; i < fileheader.m_IndexCount; i++)
    {
        fwrite(&indecies[i], sizeof(uint32_t), 1, file);
    }

}

void LoadSubset(aiMesh* mesh, std::vector<AlcVertex>& vertecies, std::vector<uint32_t>& indecies)
{
    for (uint32_t i = 0; i < mesh->mNumVertices; i++)
    {
        AlcVertex vert;
        vert.position.x = mesh->mVertices[i].x;
        vert.position.y = mesh->mVertices[i].y;
        vert.position.z = mesh->mVertices[i].z;

        if (mesh->HasTextureCoords(0))
        {
            vert.texcoords.x = mesh->mTextureCoords[0][i].x;
            vert.texcoords.y = 1.0 - mesh->mTextureCoords[0][i].y;
        }

        if (mesh->HasNormals())
        {
            vert.normal.x = mesh->mNormals[i].x;
            vert.normal.y = mesh->mNormals[i].y;
            vert.normal.z = mesh->mNormals[i].z;
        }

        if (mesh->HasTangentsAndBitangents())
        {
            vert.tangent.x = mesh->mTangents[i].x;
            vert.tangent.y = mesh->mTangents[i].y;
            vert.tangent.z = mesh->mTangents[i].z;
        }

        vertecies.push_back(vert);
    }

    for (uint32_t i = 0; i < mesh->mNumFaces; i++)
    {
        indecies.push_back(mesh->mFaces[i].mIndices[0]);
        indecies.push_back(mesh->mFaces[i].mIndices[1]);
        indecies.push_back(mesh->mFaces[i].mIndices[2]);
    }

}

bool ConvertModel(std::string infile, std::string outfile)
{
    AlcUUID uuid = GetAssetUUID(outfile);
    if (!uuid.ValidUUID())
        uuid = AlcUUID();

    // Import file
    Assimp::Importer importer;
    const aiScene* pScene = importer.ReadFile(infile.c_str(), aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_LimitBoneWeights | aiProcess_CalcTangentSpace | aiProcess_PreTransformVertices);
    if (!pScene)
        return false;

    // Exported file handle
    FILE* file = fopen(outfile.c_str(), "wb");

    AlcFileHeader header;
    header.uuid = uuid;
    header.type = AlcFileType::MESH;
    fwrite(&header, sizeof(AlcFileHeader), 1, file);

    // Init header
    AlcFileMeshHeader meshHeader;
    meshHeader.m_SubsetCount = pScene->mNumMeshes;

    // Write header
    fwrite(&meshHeader, sizeof(AlcFileMeshHeader), 1, file);

    for (uint32_t i = 0; i < pScene->mNumMeshes; i++)
    {
        std::vector<AlcVertex> vertecies;
        std::vector<uint32_t> indecies;
        aiMesh* mesh = pScene->mMeshes[i];

        LoadSubset(mesh, vertecies, indecies);
        WriteSubset(file, vertecies, indecies);
    }

    fclose(file);

    std::stringstream ss;
    ss << outfile << " saved with UUID: " << std::hex << uuid << "\n";
    printf(ss.str().c_str());

    return true;
}


void WriteSkinnedSubset(FILE* file, std::vector<AlcVertexSkinned>& vertecies, std::vector<uint32_t>& indecies)
{
    AlcFileMeshSubsetHeader fileheader;
    fileheader.m_VertexCount = vertecies.size();
    fileheader.m_IndexCount = indecies.size();

    fwrite(&fileheader, sizeof(AlcFileMeshSubsetHeader), 1, file);

    for (uint32_t i = 0; i < fileheader.m_VertexCount; i++)
    {
        fwrite(&vertecies[i], sizeof(AlcVertexSkinned), 1, file);
    }

    for (uint32_t i = 0; i < fileheader.m_IndexCount; i++)
    {
        fwrite(&indecies[i], sizeof(uint32_t), 1, file);
    }
}

void WriteSkeleton(FILE* file, std::vector<AlcBone>& bones)
{
    uint32_t count = bones.size();
    fwrite(&count, sizeof(uint32_t), 1, file);

    for (uint32_t i = 0; i < count; i++)
    {
        uint32_t strSize = bones[i].m_Name.size();
        fwrite(&strSize, sizeof(uint32_t), 1, file);
        fwrite(&bones[i].m_Name[0], strSize, 1, file);
        fwrite(&bones[i].m_OffsetMatrix, sizeof(alc::mat4), 1, file);
        fwrite(&bones[i].m_OffsetMatrixLocal, sizeof(alc::mat4), 1, file);
        fwrite(&bones[i].m_Parent, sizeof(int), 1, file);
    }
}

void LoadSkinnedSubset(aiMesh* mesh, std::vector<AlcVertexSkinned>& vertecies, std::vector<uint32_t>& indecies, std::vector<AlcBone>& bones, alc::mat4 transform)
{
    bool has = mesh->HasTangentsAndBitangents();

    for (uint32_t i = 0; i < mesh->mNumVertices; i++)
    {
        AlcVertexSkinned vert;
        alc::vec3 position = { mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z };
        vert.position = alc::transform_point(transform, position);

        if (mesh->HasTextureCoords(0))
        {
            vert.texcoords.x = mesh->mTextureCoords[0][i].x;
            vert.texcoords.y = 1.0 - mesh->mTextureCoords[0][i].y;
        }

        if (mesh->HasNormals())
        {
            alc::vec3 normal = { mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z };
            vert.normal = alc::transform_dir(transform, normal);
        }

        if (mesh->HasTangentsAndBitangents())
        {
            alc::vec3 tangent = { mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z };
            vert.tangent = alc::transform_dir(transform, tangent);
        }

        vertecies.push_back(vert);
    }

    for (uint32_t i = 0; i < mesh->mNumFaces; i++)
    {
        indecies.push_back(mesh->mFaces[i].mIndices[0]);
        indecies.push_back(mesh->mFaces[i].mIndices[1]);
        indecies.push_back(mesh->mFaces[i].mIndices[2]);
    }

    SetVertexSkinData(mesh, vertecies, bones);
}



void PrintSkeleton(const aiScene* pScene)
{
    aiNode* rootbone = nullptr;
    std::function<void(aiNode*, std::string)> findBoneNodes = [&](aiNode* node, std::string leading)
        {
            printf("%s%s \n", leading.c_str(), node->mName.C_Str());

            for (unsigned int i = 0; i < node->mNumChildren; ++i)
            {
                findBoneNodes(node->mChildren[i], leading + "  ");
            }
        };
    findBoneNodes(pScene->mRootNode, "");
}



bool ConvertSkinnedModel(std::string infile, std::string outfile)
{
    AlcUUID uuid = GetAssetUUID(outfile);
    if (!uuid.ValidUUID())
        uuid = AlcUUID();

    // Import file
    Assimp::Importer importer;
    const aiScene* pScene = importer.ReadFile(infile.c_str(), aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_LimitBoneWeights | aiProcess_CalcTangentSpace);
    if (!pScene)
        return false;


    PrintSkeleton(pScene);

    aiNode* RootBone = GetRootBone(pScene);
    if (!RootBone)
    {
        printf("No RootBone found! \n");
        return false;
    }

    int s = 0;

    alc::mat4 preserver = alc::mat4::identity();
    aiNode* currentNode = RootBone->mParent;
    while (currentNode != pScene->mRootNode)
    {
        preserver =  ConvertMatrixAlc(currentNode->mTransformation) * preserver;
        currentNode = currentNode->mParent;

        s++;
    }

    // Build skeleton
    std::vector<AlcBone> skeleton;
    ProcessBoneHierarchy(RootBone, skeleton, preserver);

    aiBone* bone1 = pScene->mMeshes[0]->mBones[0];
    aiBone* bone2 = pScene->mMeshes[0]->mBones[1];

    // Exported file handle
    FILE* file = fopen(outfile.c_str(), "wb");

    AlcFileHeader header;
    header.uuid = uuid;
    header.type = AlcFileType::SKINNED_MESH;
    fwrite(&header, sizeof(AlcFileHeader), 1, file);

    // Init header
    AlcFileMeshHeader meshHeader;
    meshHeader.m_SubsetCount = pScene->mNumMeshes;

    // Write header
    fwrite(&meshHeader, sizeof(AlcFileMeshHeader), 1, file);

    for (uint32_t i = 0; i < pScene->mNumMeshes; i++)
    {
        std::vector<AlcVertexSkinned> vertecies;
        std::vector<uint32_t> indecies;
        aiMesh* mesh = pScene->mMeshes[i];
        aiNode* node = GetNode(pScene, mesh->mName);

        alc::mat4 preserver2 = alc::mat4::identity();
        aiNode* currentNode2 = node;
        while (currentNode2 != pScene->mRootNode)
        {
            preserver2 = ConvertMatrixAlc(currentNode2->mTransformation) * preserver2;
            currentNode2 = currentNode2->mParent;

            s++;
        }

        //LoadSkinnedSubset(mesh, vertecies, indecies, skeleton, alc::rotateX(-alc::kPi * 0.5f));
        LoadSkinnedSubset(mesh, vertecies, indecies, skeleton, preserver2);
        WriteSkinnedSubset(file, vertecies, indecies);
    }

    WriteSkeleton(file, skeleton);

    fclose(file);

    return true;
}

void ParseChannel(aiNodeAnim* channel, AlcAnimChannel& output, alc::mat4 offsetLocal)
{
    output.m_Name = channel->mNodeName.C_Str();

    // The animation data is relative to its parents local space, and we want it in local space
    // We calculate the inverse of the local offset to shift the transformation values to local space
    alc::mat4 inverse = alc::inverse(offsetLocal);

    //alc::mat4 axisFix = alc::rotateX(alc::kPi * 0.5f); // +90 degrees (matches y=-z,z=y transform)
    //alc::mat4 correctedOffsetLocal = axisFix * offsetLocal * alc::inverse(axisFix);
    //alc::mat4 inverse = alc::inverse(correctedOffsetLocal);

    for (uint32_t i = 0; i < channel->mNumPositionKeys; i++)
    {
        aiVectorKey key = channel->mPositionKeys[i];

        AlcAnimVectorKey posKey;
        posKey.time = key.mTime;
        posKey.vector = { key.mValue.x, key.mValue.y, key.mValue.z };

        // Calculate the local translation
        posKey.vector = alc::transform_point(inverse, posKey.vector);
        output.m_PositionKeys.push_back(posKey);
    }

    for (uint32_t i = 0; i < channel->mNumRotationKeys; i++)
    {
        aiQuatKey key = channel->mRotationKeys[i];

        AlcAnimQuatKey rotKey;
        rotKey.time = key.mTime;
        rotKey.quat = { key.mValue.w, key.mValue.x, key.mValue.y, key.mValue.z };

        // Calculate the local rotation
        rotKey.quat = alc::normalize(alc::from_mat4(inverse) * rotKey.quat);
        output.m_RotationKeys.push_back(rotKey);
    }

    for (uint32_t i = 0; i < channel->mNumScalingKeys; i++)
    {
        aiVectorKey key = channel->mScalingKeys[i];

        AlcAnimVectorKey scaleKey;
        scaleKey.time = key.mTime;
        scaleKey.vector = { key.mValue.x, key.mValue.y, key.mValue.z };

        // Calculate the local scaling
        //scaleKey.vector = alc::transform_point(inverse, scaleKey.vector);
        output.m_ScalingKeys.push_back(scaleKey);
    }
}

bool ConvertAnimation(std::string infile, std::string outfile, std::vector<AlcBone>& skeleton)
{
    AlcUUID uuid = GetAssetUUID(outfile);
    if (!uuid.ValidUUID())
        uuid = AlcUUID();

    Assimp::Importer importer;
    //importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);
    const aiScene* pScene = importer.ReadFile(infile.c_str(), aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_LimitBoneWeights);
    if (!pScene)
        return false;


    aiAnimation* anim = pScene->mAnimations[0];
    //aiNodeAnim* node = anim->mChannels[0];

    AlcAnimation output;
    output.m_Duration = anim->mDuration;
    output.m_Rate = anim->mTicksPerSecond;

    for (uint32_t i = 0; i < skeleton.size(); i++)
    {
        AlcAnimChannel channel;

        for (uint32_t j = 0; j < anim->mNumChannels; j++)
        {
            if (!strcmp(anim->mChannels[j]->mNodeName.C_Str(), skeleton[i].m_Name.c_str()))
            {
                aiNodeAnim* aniNode = anim->mChannels[j];
                ParseChannel(aniNode, channel, skeleton[i].m_OffsetMatrixLocal);

                output.m_Channels.push_back(channel);

                goto done;
            }
        }

        // If bone can't be found, add it anyway without animation data;
        output.m_Channels.push_back(channel);

    done:
        continue;
    }

    // Export file
    FILE* file = fopen(outfile.c_str(), "wb");

    AlcFileHeader header;
    header.uuid = uuid;
    header.type = AlcFileType::ANIMATION;
    fwrite(&header, sizeof(AlcFileHeader), 1, file);

    AlcFileAnimation_Header animationHeader;
    animationHeader.duration = output.m_Duration;
    animationHeader.rate = output.m_Rate;
    animationHeader.numChannels = output.m_Channels.size();
    fwrite(&animationHeader, sizeof(AlcFileAnimation_Header), 1, file);

    for (uint32_t i = 0; i < animationHeader.numChannels; i++)
    {
        AlcFileAnimationChannel_Header channelHeader;
        channelHeader.numPositionKeys = output.m_Channels[i].m_PositionKeys.size();
        channelHeader.numRotationKeys = output.m_Channels[i].m_RotationKeys.size();
        channelHeader.numScalingKeys = output.m_Channels[i].m_ScalingKeys.size();

        uint32_t strSize = output.m_Channels[i].m_Name.size();
        fwrite(&strSize, sizeof(uint32_t), 1, file);
        fwrite(output.m_Channels[i].m_Name.data(), strSize, 1, file);
        fwrite(&channelHeader.numPositionKeys, sizeof(uint32_t), 1, file);
        fwrite(&channelHeader.numRotationKeys, sizeof(uint32_t), 1, file);
        fwrite(&channelHeader.numScalingKeys, sizeof(uint32_t), 1, file);

        std::vector<AlcFileAnimKey> posKeys(channelHeader.numPositionKeys);
        std::vector<AlcFileAnimKey> rotKeys(channelHeader.numRotationKeys);
        std::vector<AlcFileAnimKey> scaleKeys(channelHeader.numScalingKeys);

        for (uint32_t j = 0; j < channelHeader.numPositionKeys; j++)
        {
            AlcFileAnimKey key;
            alc::vec3& vector = output.m_Channels[i].m_PositionKeys[j].vector;
            key.time = output.m_Channels[i].m_PositionKeys[j].time;
            key.x = vector.x;
            key.y = vector.y;
            key.z = vector.z;
            key.w = 0.f;
            posKeys[j] = key;
        }

        for (uint32_t j = 0; j < channelHeader.numRotationKeys; j++)
        {     
            AlcFileAnimKey key;
            alc::quat& quaternion = output.m_Channels[i].m_RotationKeys[j].quat;
            key.time = output.m_Channels[i].m_RotationKeys[j].time;
            key.x = quaternion.x;
            key.y = quaternion.y;
            key.z = quaternion.z;
            key.w = quaternion.w;
            rotKeys[j] = key;
        }

        for (uint32_t j = 0; j < channelHeader.numScalingKeys; j++)
        {
            AlcFileAnimKey key;
            alc::vec3& vector = output.m_Channels[i].m_ScalingKeys[j].vector;
            key.time = output.m_Channels[i].m_ScalingKeys[j].time;
            key.x = vector.x;
            key.y = vector.y;
            key.z = vector.z;
            key.w = 0.f;
            scaleKeys[j] = key;
        }

        fwrite(posKeys.data(), sizeof(AlcFileAnimKey), channelHeader.numPositionKeys, file);
        fwrite(rotKeys.data(), sizeof(AlcFileAnimKey), channelHeader.numRotationKeys, file);
        fwrite(scaleKeys.data(), sizeof(AlcFileAnimKey), channelHeader.numScalingKeys, file);
    }

    fclose(file);
    return true;
}

bool CreateMaterial(std::string outfile, std::string pixelShader, std::vector<AlcUUID>& constantTextures, std::vector<ParamDesc>& desc)
{
    AlcUUID uuid = GetAssetUUID(outfile);
    if (!uuid.ValidUUID())
        uuid = AlcUUID();

    FILE* file = fopen(outfile.c_str(), "wb");

    AlcFileHeader header;
    header.uuid = uuid;
    header.type = AlcFileType::MATERIAL;
    fwrite(&header, sizeof(AlcFileHeader), 1, file);

    AlcFileMaterial_Header materialHeader = {};
    materialHeader.numConstantTextures = constantTextures.size();
    materialHeader.numParameters = desc.size();
    strcpy(materialHeader.pixelShader, pixelShader.c_str());
    fwrite(&materialHeader, sizeof(AlcFileMaterial_Header), 1, file);

    for (size_t i = 0; i < materialHeader.numConstantTextures; i++)
    {
        AlcUUID textureId = constantTextures[i];
        fwrite(&textureId, sizeof(AlcUUID), 1, file);
    }

    for (size_t i = 0; i < materialHeader.numParameters; i++)
    {
        ParamDesc& paramDesc = desc[i];

        AlcFileMaterialParam_Header paramHeader;
        paramHeader.parameterType = (uint16_t)paramDesc.type;
        fwrite(&paramHeader, sizeof(AlcFileMaterialParam_Header), 1, file);
    }

    fclose(file);
    return true;
}

bool CreateMaterialInstance(std::string outfile, AlcUUID parentMaterial, std::vector<ParamDesc>& desc, std::vector<ParamValue>& values)
{
    AlcUUID uuid = GetAssetUUID(outfile);
    if (!uuid.ValidUUID())
        uuid = AlcUUID();

    FILE* file = fopen(outfile.c_str(), "wb");

    AlcFileHeader header;
    header.uuid = uuid;
    header.type = AlcFileType::MATERIALINST;
    fwrite(&header, sizeof(AlcFileHeader), 1, file);

    AlcFileMaterialInstance_Header instanceHeader;
    instanceHeader.parentMaterial = parentMaterial;
    instanceHeader.numParameters = values.size();
    fwrite(&instanceHeader, sizeof(AlcFileMaterialInstance_Header), 1, file);

    for (size_t i = 0; i < values.size(); i++)
    {
        ParamDesc& parameterDesc = desc[i];
        ParamValue& parameterValue = values[i];

        AlcFileMaterialInstanceParam_Header parameter;
        parameter.parameterType = (uint16_t)parameterDesc.type;

        fwrite(&parameter, sizeof(AlcFileMaterialInstanceParam_Header), 1, file);

        if (parameterDesc.type == ParamType::Texture)
        {
            fwrite(&parameterValue.textureId, sizeof(AlcUUID), 1, file);
        }
        else if (parameterDesc.type == ParamType::Buffer)
        {
            uint32_t size = parameterValue.dataPtr.size;
            fwrite(&size, sizeof(uint32_t), 1, file);
            fwrite(parameterValue.dataPtr.ptr, parameterValue.dataPtr.size, 1, file);
        }
    }

    fclose(file);
    return true;
}


struct HejM
{
    int a;
    float b;
};

int main()
{
    //vector<string> files_to_archive;
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\Alchemist\\assets\\Eric.AlcAsset");
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\Alchemist\\assets\\plane.AlcAsset");
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\Alchemist\\assets\\rp_nathan_dif.AlcAsset");
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\Alchemist\\assets\\rp_nathan_norm.AlcAsset");
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\Alchemist\\assets\\tiles_0082_color.AlcAsset");
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\Alchemist\\assets\\tiles_0082_normal.AlcAsset");

    //AlcFileSystem::WriteArchive("C:\\Users\\Daniel\\source\\repos\\Alchemist\\Alchemist\\assets\\asset_pack.alc", files_to_archive);


    //vector<string> files_to_archive;
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\PlaneGame\\assets\\globe.AlcAsset");
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\PlaneGame\\assets\\globe_heightmap.AlcAsset");
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\PlaneGame\\assets\\plane.AlcAsset");
    //files_to_archive.push_back("C:\\Users\\Daniel\\source\\repos\\Alchemist\\PlaneGame\\assets\\Teapot.AlcAsset");


    //AlcFileSystem::WriteArchive("C:\\Users\\Daniel\\source\\repos\\Alchemist\\PlaneGame\\assets\\data.alc", files_to_archive);


    //ConvertSkinnedModel("C:\\Users\\danie\\Desktop\\ApolloAstronaut_Anim.FBX", "C:\\Users\\danie\\source\\repos\\DandingB\\AlcGfx\\Game\\assets\\Astronaut.AlcAsset");

    //std::vector<AlcBone> skeleton;
    //bool result = LoadSkeleton("C:\\Users\\danie\\source\\repos\\DandingB\\AlcGfx\\Game\\assets\\Astronaut.AlcAsset", &skeleton, nullptr);

    //ConvertAnimation("C:\\Users\\danie\\Desktop\\ApolloAstronaut_Anim.FBX", "C:\\Users\\danie\\source\\repos\\DandingB\\AlcGfx\\Game\\assets\\Astronaut_AnimIdle.AlcAsset", skeleton);

    //vector<AlcArchive_TOCItem> items;
    //AlcFileSystem::ReadArchiveTOC("C:\\Users\\Daniel\\source\\repos\\Alchemist\\Alchemist\\assets\\asset_pack.alc", items);

    //AlcFileSystem::ReadFileFromArchive(items[1], "C:\\Users\\Daniel\\Desktop\\level1.alc", "C:\\Users\\Daniel\\Desktop\\test2.png");

    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\fern1_albedo.dds", "./Game/assets/fern1_albedo.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\fern1_normal.dds", "./Game/assets/fern1_normal.AlcAsset");

    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\GroundDirtWeedsPatchy004_COL_2K kopier.dds", "./Game/assets/leaf-fall1-albedo.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\soil_normal.dds", "./Game/assets/leaf-fall3-normal.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\soil_maps.dds", "./Game/assets/leaf-fall1-maps.AlcAsset");

    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\forestfloor\\Forest_Floor_BaseColor.dds", "./Game/assets/Forest_Floor_BaseColor.AlcAsset", true);
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\forestfloor\\Forest_Floor_Normal.dds", "./Game/assets/Forest_Floor_Normal.AlcAsset", false);
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\forestfloor\\Forest_Floor_Maps.dds", "./Game/assets/Forest_Floor_Maps.AlcAsset", false);



    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\Forest_Tree_Starter_Kit\\Textures\\Bark_GreenVariant.dds", "./Game/assets/Bark_GreenVariant.AlcAsset", true);
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\Forest_Tree_Starter_Kit\\Textures\\Bark_Normal.dds", "./Game/assets/Bark_Normal.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\Forest_Tree_Starter_Kit\\Textures\\Bark_Maps.dds", "./Game/assets/Bark_Maps.AlcAsset");

    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\Forest_Tree_Starter_Kit\\Textures\\Leave\\Tree_Leaves_SummerVariant.dds", "./Game/assets/Tree_Leaves_SummerVariant.AlcAsset", true);
    ConvertTextureDDS("C:\\Users\\danie\\Desktop\\Forest_Tree_Starter_Kit\\Textures\\Leave\\Leave_Normal.dds", "./Game/assets/Leave_Normal.AlcAsset", false);



    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\rock1-albedo.dds", "./Game/assets/rock1-albedo.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\rock1-normal.dds", "./Game/assets/rock1-normal.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\rock1-maps.dds", "./Game/assets/rock1-maps.AlcAsset");


    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\lunar_rock2_albedo.dds", "./Game/assets/lunar_rock2_albedo.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\lunar_rock2_maps.dds", "./Game/assets/lunar_rock2_maps.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Desktop\\lunar_rock2_normal.dds", "./Game/assets/lunar_rock2_normal.AlcAsset");

    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\BaseColor.1001.dds", "./Game/assets/BaseColor.1001.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\BaseColor.1002.dds", "./Game/assets/BaseColor.1002.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\BaseColor.1003.dds", "./Game/assets/BaseColor.1003.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\BaseColor.1004.dds", "./Game/assets/BaseColor.1004.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\BaseColor.1005.dds", "./Game/assets/BaseColor.1005.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\BaseColor.1006.dds", "./Game/assets/BaseColor.1006.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\BaseColor.1007.dds", "./Game/assets/BaseColor.1007.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\BaseColor.1008.dds", "./Game/assets/BaseColor.1008.AlcAsset");

    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Normal.1001.dds", "./Game/assets/Normal.1001.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Normal.1002.dds", "./Game/assets/Normal.1002.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Normal.1003.dds", "./Game/assets/Normal.1003.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Normal.1004.dds", "./Game/assets/Normal.1004.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Normal.1005.dds", "./Game/assets/Normal.1005.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Normal.1006.dds", "./Game/assets/Normal.1006.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Normal.1007.dds", "./Game/assets/Normal.1007.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Normal.1008.dds", "./Game/assets/Normal.1008.AlcAsset");

    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Maps.1001.dds", "./Game/assets/Maps.1001.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Maps.1002.dds", "./Game/assets/Maps.1002.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Maps.1003.dds", "./Game/assets/Maps.1003.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Maps.1004.dds", "./Game/assets/Maps.1004.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Maps.1005.dds", "./Game/assets/Maps.1005.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Maps.1006.dds", "./Game/assets/Maps.1006.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Maps.1007.dds", "./Game/assets/Maps.1007.AlcAsset");
    //ConvertTextureDDS("C:\\Users\\danie\\Downloads\\TexturesDDS\\Maps.1008.dds", "./Game/assets/Maps.1008.AlcAsset");


    //ConvertTextureBMP("C:\\Users\\danie\\Desktop\\ibl_brdf_lut.bmp", "./Game/assets/ibl_bdrf_lut.AlcAsset");

    //std::vector<AlcUUID> constantTextures;
    //std::vector<ParamDesc> desc;
    //desc.push_back({ "diffuse", ParamType::Texture });
    //desc.push_back({ "normal", ParamType::Texture });
    //desc.push_back({ "maps", ParamType::Texture });

    //CreateMaterial("./Game/assets/M_Standard.AlcAsset", "M_Standard_PS.shaderbin", constantTextures, desc);


    //AlcUUID parentMaterial = AlcUUID(69);

    //std::vector<ParamDesc> paramDesc;
    //paramDesc.push_back({ "diffuse", ParamType::Texture });
    //paramDesc.push_back({ "sdasd", ParamType::Texture });

    //std::vector<ParamValue> paramValues;
    //paramValues.push_back({ GetAssetUUID("./Game/assets/BaseColor.1001.AlcAsset") });
    //paramValues.push_back({ AlcUUID(9) });

    //CreateMaterialInstance("./Game/assets/MI_BaseColor.1001.AlcAsset", parentMaterial, paramDesc, paramValues);


    //bool result = ConvertModel("C:\\Users\\danie\\Desktop\\DA_Forest_Tree_16018_Tris.FBX", "./Game/assets/DA_Forest_Tree_16018_Tris.AlcAsset");
    //bool result = ConvertModel("C:\\Users\\danie\\Desktop\\rock2.obj", "./Game/assets/rock1.AlcAsset");
    //bool result = ConvertModel("C:\\Users\\danie\\Desktop\\batch_fern.fbx", "./Game/assets/fern1.AlcAsset");
    //bool result = ConvertModel("C:\\Users\\danie\\Desktop\\sphere.FBX", "./Game/assets/Sphere.AlcAsset");


    std::cout << "Done\n";
}
