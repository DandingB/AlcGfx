#pragma once
#include "math/math.h"
#include <vector>
#include <string>

struct AlcBone
{
    /* Name of the bone */
    std::string m_Name;

    /* Index of parent bone. -1 is no parent */
    int m_Parent;

    /* Offset matrix in root bone space */
    alc::mat4 m_OffsetMatrix;

    /* Offset matrix in local bone space */
    alc::mat4 m_OffsetMatrixLocal;
};

struct AlcBoneTransform
{
    /* Local transformation applied to the bone. No transformation is bind pose */
    alc::vec3 m_Translation;
    alc::quat m_Rotation;
    alc::vec3 m_Scale;

    AlcBoneTransform() :
        m_Translation(alc::vec3(0,0,0)),
        m_Rotation(alc::quat(0,0,0,0)),
        m_Scale(alc::vec3(1,1,1))
    {
    }
};

typedef std::vector<AlcBone>           AlcSkeleton;
typedef std::vector<AlcBoneTransform>  AlcSkeletonPose;

/* Calculate the bone transform matricies based on a skeleton pose */
void CalculateGlobalBoneTransforms(AlcSkeleton& skeleton, AlcSkeletonPose& pose, std::vector<alc::mat4>& global_transforms);