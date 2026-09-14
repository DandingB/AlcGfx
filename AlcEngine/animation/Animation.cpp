#include "Animation.h"

#ifdef _WIN32
#include <Windows.h>
#include <pix3.h>
#endif

int AlcAnimChannel::GetPositionIndex(float animationTime)
{
    if (m_PositionKeys.size() == 0)
        return -1;
    for (int index = 0; index < m_PositionKeys.size() - 1; ++index)
    {
        uint32_t index1 = index + 1;
        if (animationTime < m_PositionKeys[index1].time)
            return index;
    }
    return (int)m_PositionKeys.size() - 1;
}

int AlcAnimChannel::GetRotationIndex(float animationTime)
{
    if (m_RotationKeys.size() == 0)
        return -1;
    for (int index = 0; index < m_RotationKeys.size() - 1; ++index)
    {
        uint32_t index1 = index + 1;
        if (animationTime < m_RotationKeys[index1].time)
            return index;
    }
    return (int)m_RotationKeys.size() - 1;
}

int AlcAnimChannel::GetScaleIndex(float animationTime)
{
    if (m_ScalingKeys.size() == 0)
        return -1;
    for (int index = 0; index < m_ScalingKeys.size() - 1; ++index)
    {
        uint32_t index1 = index + 1;
        if (animationTime < m_ScalingKeys[index1].time)
            return index;
    }
    return (int)m_ScalingKeys.size() - 1;
}

AlcAnimation::AlcAnimation()
{
    m_Type = AlcResourceType::Animation;
}

AlcAnimation::~AlcAnimation()
{
}

inline float GetScaleFactor(float lastTimeStamp, float nextTimeStamp, float animationTime)
{
    float midWayLength = animationTime - lastTimeStamp;
    float framesDiff = nextTimeStamp - lastTimeStamp;
    return midWayLength / framesDiff;
}

// Interpolates the animation
void SetAnimation(float time, AlcAnimation* animation, AlcSkeletonPose& pose)
{
#ifdef _WIN32
    PIXBeginEvent(PIX_COLOR_DEFAULT, L"SetAnimation");
#endif
    float timeInTicks = time * animation->m_Rate;

    for (uint32_t i = 0; i < animation->m_Channels.size(); i++)
    {
        AlcAnimChannel& channel = animation->m_Channels[i];

        alc::vec3& translation = pose[i].m_Translation;
        alc::quat& rotation = pose[i].m_Rotation;
        alc::vec3& scale = pose[i].m_Scale;

        scale = alc::vec3(1,1,1);

        if (channel.m_ScalingKeys.size() != 0)
        {
            int p0Index = channel.GetScaleIndex(timeInTicks);
            int p1Index = p0Index + 1;

            // If p1Index is larger than the largest index, we must be beyond the last keyframe.
            if (p1Index > (int)(channel.m_ScalingKeys.size() - 1))
                scale = channel.m_ScalingKeys[p0Index].vector; // If time is beyond last keyframe, show the last keyframe
            else
            {
                // Otherwise, lerp between the keyframes as normal
                float scaleFactor = GetScaleFactor(channel.m_ScalingKeys[p0Index].time, channel.m_ScalingKeys[p1Index].time, timeInTicks);
                //scale = alc::lerp(channel.m_ScalingKeys[p0Index].vector, channel.m_ScalingKeys[p1Index].vector, scaleFactor);
            }
        }

        if (channel.m_RotationKeys.size() != 0)
        {
            int p0Index = channel.GetRotationIndex(timeInTicks);
            int p1Index = p0Index + 1;

            if (p1Index > (int)(channel.m_RotationKeys.size() - 1))
                rotation = channel.m_RotationKeys[p0Index].quat;
            else
            {
                float scaleFactor = GetScaleFactor(channel.m_RotationKeys[p0Index].time, channel.m_RotationKeys[p1Index].time, timeInTicks);
                rotation = alc::slerp(channel.m_RotationKeys[p0Index].quat, channel.m_RotationKeys[p1Index].quat, scaleFactor);
            }
        }

        if (channel.m_PositionKeys.size() != 0)
        {
            int p0Index = channel.GetPositionIndex(timeInTicks);
            int p1Index = p0Index + 1;

            if (p1Index > (int)(channel.m_PositionKeys.size() - 1))
                translation = channel.m_PositionKeys[p0Index].vector;
            else
            {
                float scaleFactor = GetScaleFactor(channel.m_PositionKeys[p0Index].time, channel.m_PositionKeys[p1Index].time, timeInTicks);
                translation = alc::lerp(channel.m_PositionKeys[p0Index].vector, channel.m_PositionKeys[p1Index].vector, scaleFactor);
            }
        }
    }
#ifdef _WIN32
    PIXEndEvent();
#endif
}
