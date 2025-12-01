#include "Skeleton.h"

void CalculateGlobalBoneTransforms(AlcSkeleton& skeleton, AlcSkeletonPose& pose, std::vector<alc::mat4>& global_transforms)
{
    global_transforms.resize(skeleton.size());

    for (uint32_t i = 0; i < skeleton.size(); i++)
    {
        AlcBone& bone = skeleton[i];
        alc::mat4 localTransform = alc::mat4::identity();
        alc::mat4 parentTransform = alc::mat4::identity();

        if (i < pose.size())
        {
            localTransform = localTransform * alc::scale(pose[i].m_Scale);
            localTransform = localTransform * alc::to_mat4(pose[i].m_Rotation);
            localTransform = localTransform * alc::translate(pose[i].m_Translation);

            //localTransform *= XMMatrixScalingFromVector(pose[i].m_Scale);
            //localTransform *= XMMatrixRotationQuaternion(pose[i].m_Rotation);
            //localTransform *= XMMatrixTranslationFromVector(pose[i].m_Translation);
        }

        // If the bone has parents, get the parents final transformation.
        if (bone.m_Parent != -1)
            parentTransform = global_transforms[bone.m_Parent];

        //global_transforms[i] = XMMatrixInverse(nullptr, bone.m_OffsetMatrix) * localTransform * bone.m_OffsetMatrix * parentTransform;
        global_transforms[i] = alc::inverse(bone.m_OffsetMatrix) * localTransform * bone.m_OffsetMatrix * parentTransform;
    }

    for (uint32_t i = 0; i < skeleton.size(); i++)
    {
        //global_transforms[i] = XMMatrixTranspose(global_transforms[i]);
        //global_transforms[i] = alc::transpose(global_transforms[i]);
    }
}