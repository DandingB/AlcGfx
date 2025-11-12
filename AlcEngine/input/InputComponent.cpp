#include "InputComponent.h"

void InputComponent::AddActionBinding(const ActionBinding & actionbinding)
{
}

void InputComponent::BindAction(std::string name, KeyState keystate, std::function<void(void)> callback)
{
	ActionBinding action(name, keystate, callback);
	m_ActionBindings.push_back(action);
}

void InputComponent::BindAxis(std::string name, std::function<void(float)> callback)
{
	AxisBinding axis(name, callback);
	m_AxisBindings.push_back(axis);
}

std::vector<ActionBinding> InputComponent::GetActionBindings()
{
	return m_ActionBindings;
}

std::vector<AxisBinding> InputComponent::GetAxisBindings()
{
	return m_AxisBindings;
}