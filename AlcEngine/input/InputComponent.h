#pragma once
#include "InputBinding.h"
#include <vector>
#include <functional>

class InputComponent
{
	/** Array of action bindings */
	std::vector<ActionBinding> m_ActionBindings;

	/** Array of axis bindings */
	std::vector<AxisBinding> m_AxisBindings;

public: 
	/** Add a existing binding */
	void AddActionBinding(const ActionBinding& actionbinding);

	/** Creates a new binding action */
	void BindAction(std::string name, KeyState keystate, std::function<void(void)> callback);

	/** Creates a new binding axis */
	void BindAxis(std::string name, std::function<void(float)> callback);


	/** Get all the action bindings.*/
	std::vector<ActionBinding> GetActionBindings();

	/** Get all the axis bindings.*/
	std::vector<AxisBinding> GetAxisBindings();
};