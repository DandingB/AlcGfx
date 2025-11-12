#pragma once
#include <mutex>
#include <vector>
#include <queue>

#include "InputComponent.h"
#include "InputMapping.h"

#define AXIS_CONTROLLER_L_X		0x30
#define AXIS_CONTROLLER_L_Y		0x31
#define AXIS_CONTROLLER_R_X		0x32
#define AXIS_CONTROLLER_R_Y		0x33
#define AXIS_MOUSE_X			0x34
#define AXIS_MOUSE_Y			0x35
//#define KEY_6			  0x36
//#define KEY_7			  0x37
//#define KEY_8			  0x38
//#define KEY_9			  0x39

struct KeyEvent 
{
    KeyState state;
    int32_t key;
};

class InputManager
{
	std::mutex		m_MouseMutex;
	float			m_MouseX;
	float			m_MouseY;

    std::queue<KeyEvent> m_EventQueue;


	//bool			m_Xconnected;
	//XINPUT_STATE	m_Xstate;

	std::vector<InputComponent*> m_InputComponents;

public:
	ActionMappings	m_ActionMappings;
	AxisMappings	m_AxisMappings;

public:
	InputManager();

    void QueueEvent(KeyEvent event);

	void KeyCallback(KeyState state, InputCode key);
	void MouseCallback(int x, int y);

	void DispatchActionInput(KeyState state, InputCode key);
	void DispatchAxisInputs(float delta);


	/** Register the InputComponent, to make it receive input.*/
	void RegisterInputComponent(InputComponent* component);

	void Update(float delta);

	static InputManager s_InputManager;
	static InputManager& Get() { return s_InputManager; }
};