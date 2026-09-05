#include "Camera.h"
#include "platform/Platform.h"

#include <functional>

inline alc::vec3 forward_from_rotation(const alc::vec2& rotation)
{
    float pitch = rotation.x;
    float yaw   = rotation.y;

    alc::vec3 F;
    F.x = cosf(pitch) * sinf(yaw);
    F.y = sinf(pitch);
    F.z = -cosf(pitch) * cosf(yaw);

    return normalize(F);
}

inline alc::vec3 right_from_rotation(const alc::vec2& rotation)
{
    alc::vec3 F = forward_from_rotation(rotation);
    alc::vec3 worldUp = alc::vec3({0.0f, 1.0f, 0.0f});

    // Right = Forward × Up (right-handed, -Z forward)
    alc::vec3 R = cross(F, worldUp);
    return normalize(R);
}

CCamera::CCamera()
{
    
}

CCamera::~CCamera()
{

}

void CCamera::SetupInput()
{
    inputComponent.BindAction("Jump", KeyState::KEY_PRESSED, std::bind(&CCamera::Jump, this));
    inputComponent.BindAction("GrabCamera", KeyState::KEY_PRESSED, std::bind(&CCamera::GrabCamera, this));
    inputComponent.BindAction("GrabCamera", KeyState::KEY_RELEASED, std::bind(&CCamera::FreeCamera, this));

    inputComponent.BindAxis("MoveForward", std::bind(&CCamera::MoveForward, this, std::placeholders::_1));
    inputComponent.BindAxis("MoveLeftRight", std::bind(&CCamera::MoveLeftRight, this, std::placeholders::_1));
    inputComponent.BindAxis("LookX", std::bind(&CCamera::LookLeftRight, this, std::placeholders::_1));
	inputComponent.BindAxis("LookY", std::bind(&CCamera::LookUpDown, this, std::placeholders::_1));

}

void CCamera::GrabCamera()
{
	grabCamera = true;
	Platform::ShowCursor(false);
}

void CCamera::FreeCamera()
{
	grabCamera = false;
    Platform::ShowCursor(true);
}

void CCamera::LookUpDown(float value)
{  
    if (grabCamera)
        rotation.y -= value * 0.008f;
}

void CCamera::LookLeftRight(float value)
{   
    if (grabCamera)
        rotation.x -= value * 0.008f;
}


void CCamera::MoveForward(float value)
{
    position.x -= cosf(rotation.y) * sinf(rotation.x) * value * speed;
    position.y += sinf(rotation.y) * value * speed;
    position.z -= cosf(rotation.y) * cosf(rotation.x) * value * speed;
}

void CCamera::MoveLeftRight(float value)
{
    position.x += cosf(rotation.x) * value * speed;
    position.z -= sinf(rotation.x) * value * speed;
}

void CCamera::Jump()
{
	position.y += 1.0f;
}

alc::mat4 CCamera::GetViewMatrix()
{
    float pitch = rotation.y;
    float yaw   = -rotation.x;

    // Forward from pitch/yaw (right-handed, -Z forward at zero rotation)
    alc::vec3 F;
    F.x = cosf(pitch) * sinf(yaw);
    F.y = sinf(pitch);
    F.z = -cosf(pitch) * cosf(yaw);
    F = normalize(F);

    // World up
    alc::vec3 worldUp = alc::vec3({0.0f, 1.0f, 0.0f});

    // Right and Up from Forward
    alc::vec3 R = normalize(cross(F, worldUp));  // camera right
    alc::vec3 U = cross(R, F);                   // camera up (already normalized)

    // Camera position
    alc::vec3 P = position;

    // Same view matrix construction as before
    alc::mat4 viewMatrix = alc::mat4::from_rows(
        { R.x,  R.y,  R.z,  dot(-R, P)},
        { U.x,  U.y,  U.z,  dot(-U, P)},
        {-F.x, -F.y, -F.z,  dot( F, P)},
        { 0.0f, 0.0f, 0.0f, 1.0f }
    );

    return viewMatrix;
}

alc::vec3& CCamera::GetPosition()
{
    return position;
}
