#pragma once
#include "input/InputComponent.h"
#include "math/math.h"

class CCamera
{
    alc::vec3 position = {0.0, 1.0, 3.0};
    alc::vec2 rotation;

    float speed = 1.0;
    float fov = 70.0;
	float exposure = 0.0;

	bool grabCamera = false;

public:
    CCamera();
    ~CCamera();

    void SetupInput();

	void GrabCamera();
	void FreeCamera();

    void LookUpDown(float value);
    void LookLeftRight(float value);
    void MoveForward(float value);
    void MoveLeftRight(float value);

	void Jump();

    alc::mat4 GetViewMatrix();
    alc::vec3& GetPosition();
	float& GetSpeed() { return speed; }
	float& GetFov() { return fov; }
	float& GetExposure() { return exposure; }

public:                         
    InputComponent inputComponent;
};