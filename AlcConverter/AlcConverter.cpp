#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <cstdio>
#include <functional>

#include "assimp/scene.h"
#include "assimp/Importer.hpp"
#include "assimp/postprocess.h"

#include "system/FileSystem.h"
#include "animation/Animation.h"
#include "animation/Skeleton.h"

#include "FileHeaders.h"
#include "math.h"

#include <DirectXMath.h>

using namespace DirectX;

//XMMATRIX ConvertMatrix(aiMatrix4x4 inMat) {
//    return XMLoadFloat4x4(&XMFLOAT4X4(
//        inMat.a1, inMat.b1, inMat.c1, inMat.d1,
//        inMat.a2, inMat.b2, inMat.c2, inMat.d2,
//        inMat.a3, inMat.b3, inMat.c3, inMat.d3,
//        inMat.a4, inMat.b4, inMat.c4, inMat.d4));
//}

alc::mat4 ConvertMatrixAlc(aiMatrix4x4 inMat) {
    return alc::mat4::from_rows(
        alc::vec4(inMat.a1, inMat.b1, inMat.c1, inMat.d1),
        alc::vec4(inMat.a2, inMat.b2, inMat.c2, inMat.d2),
        alc::vec4(inMat.a3, inMat.b3, inMat.c3, inMat.d3),
        alc::vec4(inMat.a4, inMat.b4, inMat.c4, inMat.d4)
    );
}


//void ConvertTexture(std::string infile, std::string outfile)
//{
//    FILE* file = fopen(infile.c_str(), "rb");
//
//    BMPFileHeader bmpHeader;
//    fread(&bmpHeader.file_type, sizeof(uint16_t), 1, file);
//    fread(&bmpHeader.file_size, sizeof(uint32_t), 1, file);
//    fread(&bmpHeader.reserved1, sizeof(uint16_t), 1, file);
//    fread(&bmpHeader.reserved2, sizeof(uint16_t), 1, file);
//    fread(&bmpHeader.offset_data, sizeof(uint32_t), 1, file);
//
//    BMPInfoHeader bmpInfo;
//    fread(&bmpInfo.size, sizeof(uint32_t), 1, file);
//    fread(&bmpInfo.width, sizeof(int32_t), 1, file);
//    fread(&bmpInfo.height, sizeof(int32_t), 1, file);
//
//    fread(&bmpInfo.planes, sizeof(uint16_t), 1, file);
//    fread(&bmpInfo.bit_count, sizeof(uint16_t), 1, file);
//    fread(&bmpInfo.compression, sizeof(uint32_t), 1, file);
//    fread(&bmpInfo.size_image, sizeof(uint32_t), 1, file);
//    fread(&bmpInfo.x_pixels_per_meter, sizeof(int32_t), 1, file);
//    fread(&bmpInfo.y_pixels_per_meter, sizeof(int32_t), 1, file);
//    fread(&bmpInfo.colors_used, sizeof(uint32_t), 1, file);
//    fread(&bmpInfo.colors_important, sizeof(uint32_t), 1, file);
//
//    fseek(file, bmpHeader.offset_data, SEEK_SET);
//
//    std::vector<uint8_t> bmpdata, data;
//    bmpdata.resize(bmpInfo.width * bmpInfo.height * (bmpInfo.bit_count / 8));
//
//    fread(bmpdata.data(), bmpdata.size(), 1, file);
//    fclose(file);
//
//    uint16_t bit_count = ALC_FORMAT_UNKNOWN;
//    ALC_FORMAT format = ALC_FORMAT_UNKNOWN;
//
//    switch (bmpInfo.bit_count)
//    {
//    case 8:
//        bit_count = 8;
//        format = ALC_FORMAT_R8_UNORM;
//        data.resize(bmpInfo.width * bmpInfo.height * 1);
//
//        for (uint32_t i = 0; i < bmpInfo.height; i++)
//        {
//            for (uint32_t j = 0; j < bmpInfo.width; j++)
//            {
//                uint32_t pixelSrc = ((bmpInfo.height - i - 1) * bmpInfo.width + j) * (bmpInfo.bit_count / 8);
//                uint32_t pixelDest = (i * bmpInfo.width + j) * (bit_count / 8);
//                data[pixelDest] = bmpdata[pixelSrc];
//            }
//        }
//        break;
//    case 24:
//        bit_count = 32;
//        format = ALC_FORMAT_R8G8B8A8_UNORM;
//        data.resize(bmpInfo.width * bmpInfo.height * 4);
//
//        for (uint32_t i = 0; i < bmpInfo.height; i++)
//        {
//            for (uint32_t j = 0; j < bmpInfo.width; j++)
//            {
//                uint32_t pixelSrc = ((bmpInfo.height - i - 1) * bmpInfo.width + j) * (bmpInfo.bit_count / 8);
//                uint32_t pixelDest = (i * bmpInfo.width + j) * (bit_count / 8);
//
//                data[pixelDest + 0] = bmpdata[pixelSrc + 2];
//                data[pixelDest + 1] = bmpdata[pixelSrc + 1];
//                data[pixelDest + 2] = bmpdata[pixelSrc + 0];
//                data[pixelDest + 3] = 0xFF;
//            }
//        }
//        break;
//    case 32:
//        bit_count = 32;
//        format = ALC_FORMAT_R8G8B8A8_UNORM;
//        data.resize(bmpInfo.width * bmpInfo.height * 4);
//
//        for (uint32_t i = 0; i < bmpInfo.height; i++)
//        {
//            for (uint32_t j = 0; j < bmpInfo.width; j++)
//            {
//                uint32_t pixelSrc = ((bmpInfo.height - i - 1) * bmpInfo.width + j) * (bmpInfo.bit_count / 8);
//                uint32_t pixelDest = (i * bmpInfo.width + j) * (bit_count / 8);
//
//                data[pixelDest + 0] = bmpdata[pixelSrc + 2];
//                data[pixelDest + 1] = bmpdata[pixelSrc + 1];
//                data[pixelDest + 2] = bmpdata[pixelSrc + 0];
//                data[pixelDest + 3] = bmpdata[pixelSrc + 3];
//            }
//        }
//        break;
//    default:
//        break;
//    }
//
//    FILE* newfile = fopen(outfile.c_str(), "wb");
//
//    AlcFileHeader header;
//    header.uuid = AlcUUID();
//    header.type = AlcFileType::TEXTURE;
//    fwrite(&header, sizeof(AlcFileHeader), 1, file);
//
//    AlcFileTextureHeader textureHeader;
//    textureHeader.width = bmpInfo.width;
//    textureHeader.height = bmpInfo.height;
//    textureHeader.bit_count = bit_count;
//    textureHeader.format = format;
//
//    fwrite(&textureHeader, sizeof(AlcFileTextureHeader), 1, file);
//    fwrite(data.data(), 1, data.size(), file);
//
//    fclose(newfile);
//}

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

void ProcessBone(aiNode* node, uint32_t parentIndex, std::vector<AlcBone>& bonelist)
{
    uint32_t currentIndex = (uint32_t)(bonelist.size());

    AlcBone bone;
    bone.m_Name = node->mName.C_Str();
    bone.m_Parent = parentIndex;
    bone.m_OffsetMatrix = ConvertMatrixAlc(node->mTransformation) * bonelist[parentIndex].m_OffsetMatrix;
    bone.m_OffsetMatrixLocal = ConvertMatrixAlc(node->mTransformation);
    //bone.m_Transformation = XMMatrixIdentity();

    bonelist.push_back(bone);

    for (uint32_t i = 0; i < node->mNumChildren; i++)
    {
        ProcessBone(node->mChildren[i], currentIndex, bonelist);
    }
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

void ProcessBoneHierarchy(const aiNode* RootBone, std::vector<AlcBone>& bonelist, alc::mat4 transform)
{
    uint32_t currentIndex = (uint32_t)(bonelist.size());

    AlcBone bone;
    bone.m_Name = RootBone->mName.C_Str();
    bone.m_Parent = -1;
    bone.m_OffsetMatrix = ConvertMatrixAlc(RootBone->mTransformation) * transform;
    bone.m_OffsetMatrixLocal = ConvertMatrixAlc(RootBone->mTransformation);
    bonelist.push_back(bone);

    for (uint32_t i = 0; i < RootBone->mNumChildren; i++)
    {
        ProcessBone(RootBone->mChildren[i], currentIndex, bonelist);
    }
}

void SetVertexSkinData(aiMesh* mesh, std::vector<AlcVertexSkinned>& vertexlist, std::vector<AlcBone>& bonelist)
{
    for (uint32_t boneID = 0; boneID < bonelist.size(); boneID++)
    {
        // Find the corresponding bone in aiMesh
        for (uint32_t iMeshBone = 0; iMeshBone < mesh->mNumBones; iMeshBone++)
        {
            // If the name is the same, this must be it
            if (!strcmp(mesh->mBones[iMeshBone]->mName.C_Str(), bonelist[boneID].m_Name.c_str()))
            {
                for (uint32_t iWeight = 0; iWeight < mesh->mBones[iMeshBone]->mNumWeights; iWeight++)
                {
                    uint32_t iVertex = mesh->mBones[iMeshBone]->mWeights[iWeight].mVertexId;
                    SetVertexBoneData(vertexlist[iVertex], boneID, mesh->mBones[iMeshBone]->mWeights[iWeight].mWeight);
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
            vert.texcoords.y = mesh->mTextureCoords[0][i].y;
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
    // Import file
    Assimp::Importer importer;
    const aiScene* pScene = importer.ReadFile(infile.c_str(), aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_LimitBoneWeights | aiProcess_CalcTangentSpace | aiProcess_PreTransformVertices);
    if (!pScene)
        return false;

    // Exported file handle
    FILE* file = fopen(outfile.c_str(), "wb");

    AlcFileHeader header;
    header.uuid = AlcUUID();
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
        preserver = preserver * ConvertMatrixAlc(currentNode->mTransformation);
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
    header.uuid = AlcUUID();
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
            preserver2 = preserver2 * ConvertMatrixAlc(currentNode2->mTransformation);
            currentNode2 = currentNode2->mParent;

            s++;
        }

        LoadSkinnedSubset(mesh, vertecies, indecies, skeleton, alc::rotateX(-alc::kPi * 0.5f));
        //LoadSkinnedSubset(mesh, vertecies, indecies, skeleton, alc::mat4::identity());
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
        alc::mat4 test = alc::to_mat4(rotKey.quat);

        rotKey.quat = alc::from_mat4(alc::inverse(test));

        rotKey.quat = alc::multiply_quat_by_mat4(rotKey.quat, inverse);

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
    header.uuid = AlcUUID();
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


    ConvertSkinnedModel("C:\\Users\\danie\\Desktop\\Astronaut_AnimIdle.FBX", "C:\\Users\\danie\\source\\repos\\DandingB\\AlcGfx\\Game\\assets\\Astronaut.AlcAsset");

    std::vector<AlcBone> skeleton;
    bool result = LoadSkeleton("C:\\Users\\danie\\source\\repos\\DandingB\\AlcGfx\\Game\\assets\\Astronaut.AlcAsset", skeleton);

    ConvertAnimation("C:\\Users\\danie\\Desktop\\Astronaut_AnimIdle.FBX", "C:\\Users\\danie\\source\\repos\\DandingB\\AlcGfx\\Game\\assets\\Astronaut_AnimIdle.AlcAsset", skeleton);

    //vector<AlcArchive_TOCItem> items;
    //AlcFileSystem::ReadArchiveTOC("C:\\Users\\Daniel\\source\\repos\\Alchemist\\Alchemist\\assets\\asset_pack.alc", items);

    //AlcFileSystem::ReadFileFromArchive(items[1], "C:\\Users\\Daniel\\Desktop\\level1.alc", "C:\\Users\\Daniel\\Desktop\\test2.png");


    //ConvertTexture("C:\\Users\\Daniel\\Desktop\\amber\\textures\\Std_Skin_Arm_Diffuse.bmp", "C:\\Users\\Daniel\\Desktop\\Std_Skin_Arm_Diffuse.AlcAsset");
    //ConvertTexture("C:\\Users\\Daniel\\Desktop\\amber\\textures\\Std_Skin_Arm_Normal.bmp", "C:\\Users\\Daniel\\Desktop\\Std_Skin_Arm_Normal.AlcAsset");

    //ConvertTexture("C:\\Users\\Daniel\\Desktop\\amber\\textures\\Std_Skin_Leg_Diffuse.bmp", "C:\\Users\\Daniel\\Desktop\\Std_Skin_Leg_Diffuse.AlcAsset");
    //ConvertTexture("C:\\Users\\Daniel\\Desktop\\amber\\textures\\Std_Skin_Leg_Normal.bmp", "C:\\Users\\Daniel\\Desktop\\Std_Skin_Leg_Normal.AlcAsset");



    //bool result = ConvertModel("C:\\Users\\Daniel\\Desktop\\teest.fbx", "C:\\Users\\Daniel\\Desktop\\Amber.AlcAsset");
    //bool result = ConvertModel("C:\\Users\\Daniel\\Desktop\\City block2.obj", "C:\\Users\\Daniel\\Desktop\\City_block.AlcAsset");


    std::cout << "Hello World!\n";
}
