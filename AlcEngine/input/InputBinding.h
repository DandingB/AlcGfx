#pragma once
#include <functional>
#include <string>

enum class KeyState
{
	KEY_PRESSED,
	KEY_RELEASED
};

struct ActionBinding
{
	/** The name of this action */
	std::string m_Name;

	/** The key state of the action e.g. "PRESSED" or "RELEASED" */
	KeyState m_KeyState;

	/** The action to run */
	std::function<void(void)> m_Callback;

	ActionBinding(std::string actionname, KeyState keystate, std::function<void(void)> callback)
		: m_Name(actionname), m_KeyState(keystate), m_Callback(callback)
	{}

};

struct AxisBinding
{
	/** The name of this Axis */
	std::string m_Name;

	/** The axis value */
	float m_AxisValue;

	/** The action to run */
	std::function<void(float)> m_Callback;

	AxisBinding(std::string axisname, std::function<void(float)> callback)
		: m_Name(axisname), m_Callback(callback), m_AxisValue(0.f)
	{}

};