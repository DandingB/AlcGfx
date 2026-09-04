#include "InputManager.h"
#include "../platform/Platform.h"

InputManager InputManager::s_InputManager;

float XInputScale(float value)
{
	float deadzone = 0.05f;

	float norm = fmaxf(-1, value / 32767);
	float output = (abs(norm) < deadzone ? 0 : norm);

	output = (abs(norm) < deadzone ? 0 : (abs(norm) - deadzone) * (norm / abs(norm)));
	if (deadzone > 0) output /= 1 - deadzone;

	return output;
}

float MouseInputScale(float value)
{
	return value;
}

InputManager::InputManager()
	:m_MouseX(0.f), m_MouseY(0.f)//, m_Xconnected(false)
{
	Platform::SetKeyCallback(std::bind(&InputManager::KeyCallback, 
		this, std::placeholders::_1, std::placeholders::_2));

	// XInputGetState(0, &m_Xstate);
}

void InputManager::QueueEvent(KeyEvent event)
{
    m_EventQueue.push(event);
}

void InputManager::KeyCallback(KeyState state, InputCode key)
{	
	DispatchActionInput(state, key);	
}

void InputManager::MouseCallback(int x, int y)
{
	std::lock_guard<std::mutex> guard(m_MouseMutex);
	m_MouseX = (float)x;
	m_MouseY = (float)y;
}

void InputManager::DispatchActionInput(KeyState state, InputCode key)
{
	for (ActionMapping mapping : m_ActionMappings.m_Mappings)
	{
		bool fire = false;
		for (InputCode mkey : mapping.m_Keys)
		{
			if (mkey == key)
				fire = true;
		}

		if (fire)
		{
			for (InputComponent* component : m_InputComponents)
			{
				for (ActionBinding action : component->GetActionBindings())
				{
					if (mapping.m_Name == action.m_Name && action.m_KeyState == state)
						action.m_Callback();
				}
			}
		}
	}
}

void InputManager::DispatchAxisInputs(float delta)
{
	Platform::GetMouseDelta(m_MouseX, m_MouseY);
	
	for (AxisMapping mapping : m_AxisMappings.m_Mappings)
	{
		float value = 0.f;
		for (AxisProperties axis : mapping.m_Axis)
		{
			std::lock_guard<std::mutex> guard(m_MouseMutex);

			switch (axis.m_Axis)
			{
			case InputCode::MouseDeltaX:
				value += MouseInputScale(m_MouseX) * axis.scale;
				break;
			case InputCode::MouseDeltaY:
				value += MouseInputScale(m_MouseY) * axis.scale;
				break;
			// case AXIS_CONTROLLER_L_X:
			// 	value += XInputScale(m_Xstate.Gamepad.sThumbLX) * axis.scale;
			// 	break;
			// case AXIS_CONTROLLER_L_Y:
			// 	value += XInputScale(m_Xstate.Gamepad.sThumbLY) * axis.scale;
			// 	break;
			// case AXIS_CONTROLLER_R_X:
			// 	value += XInputScale(m_Xstate.Gamepad.sThumbRX) * axis.scale;
			// 	break;
			// case AXIS_CONTROLLER_R_Y:
			// 	value += XInputScale(m_Xstate.Gamepad.sThumbRY) * axis.scale;
			// 	break;
			default:
				if (Platform::IsKeyPressed(axis.m_Axis))
				{
					value += axis.scale * delta;
				}
			}
		}


		for (InputComponent* component : m_InputComponents)
		{
			for (AxisBinding axis : component->GetAxisBindings())
			{
				if (mapping.m_Name == axis.m_Name)
				{
					axis.m_Callback(value);
				}
			}
		}
	}
}

void InputManager::RegisterInputComponent(InputComponent* component)
{
	m_InputComponents.push_back(component);
}

void InputManager::Update(float delta)
{
	//Read state of controller
	int controllerId = -1;

	// for (DWORD i = 0; i < XUSER_MAX_COUNT && controllerId == -1; i++)
	// {
	// 	if (XInputGetState(i, &m_Xstate) == ERROR_SUCCESS)
	// 		controllerId = i;
	// 	m_Xconnected = true;
	// }

	DispatchAxisInputs(delta);

	m_MouseX = 0.f;
	m_MouseY = 0.f;

}

