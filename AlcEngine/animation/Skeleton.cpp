#include "Skeleton.h"

#ifdef _WIN32
#include <Windows.h>
#include <pix3.h>
#endif


void CalculateGlobalBoneTransforms(AlcSkeleton& skeleton, AlcSkeletonPose& pose, alc::mat4* global_transforms)
{
#ifdef _WIN32
    PIXBeginEvent(PIX_COLOR_DEFAULT, L"CalculateGlobalBoneTransforms");
#endif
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
        }

        // If the bone has parents, get the parents final transformation.
        if (bone.m_Parent != -1)
            parentTransform = global_transforms[bone.m_Parent];

        global_transforms[i] =  parentTransform * bone.m_OffsetMatrix * localTransform * alc::inverse(bone.m_OffsetMatrix);
    }

    //for (uint32_t i = 0; i < skeleton.size(); i++)
    //{
    //    global_transforms[i] = alc::transpose(global_transforms[i]);
    //}
#ifdef _WIN32
    PIXEndEvent();
#endif
}