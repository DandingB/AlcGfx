#pragma once
#include "Skeleton.h"
#include "resources/ResourceManager.h" 

struct AlcAnimQuatKey
{
    /* Timestamp of the key in ticks */
    float time;

    /* Parent offset rotation */
    alc::quat quat;
};

struct AlcAnimVectorKey
{
    /* Timestamp of the key in ticks */
    float time;

    /* Parent offset vector */
    alc::vec3 vector;
};

struct AlcAnimChannel
{
    /* Name of the bone that this channel corresponds to */
    std::string m_Name;

    /* Array of keyframes */
    std::vector<AlcAnimVectorKey> m_PositionKeys;
    std::vector<AlcAnimQuatKey>   m_RotationKeys;
    std::vector<AlcAnimVectorKey> m_ScalingKeys;

    int GetPositionIndex(float animationTime);
    int GetRotationIndex(float animationTime);
    int GetScaleIndex(float animationTime);
};

class AlcAnimation : public AlcResource
{
public:
    AlcAnimation();
    ~AlcAnimation();

    inline float DurationInSeconds() { return m_Duration / m_Rate; }

    /* The duration of the animation in ticks */
    float m_Duration = 0.f;

    /* Ticks per second */
    float m_Rate = 0.f;

    /* Array of channels of this animation. Each channel corresponds to a bone in a skeleton. */
    std::vector<AlcAnimChannel> m_Channels;
};

void SetAnimation(float time, AlcAnimation* animation, AlcSkeletonPose& pose);