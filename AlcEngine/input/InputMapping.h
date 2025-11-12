#pragma once
#include <stdint.h>
#include <vector>
#include <string>
#include "../platform/KeyCode.h"

struct ActionMapping
{
	/** The name of this action */
	std::string m_Name;

	/** The mapped keys */
	std::vector<InputCode> m_Keys;

};

struct AxisProperties
{
	/** The axis identifier */
	InputCode m_Axis;

	/** The axis scale */
	float scale;
};

struct AxisMapping
{
	/** The name of this Axis */
	std::string m_Name;

	/** The mapped Axis */
	std::vector<AxisProperties> m_Axis;

};

struct ActionMappings
{
	std::vector<ActionMapping> m_Mappings;

	void AddMapping(std::string name, InputCode key)
	{
		ActionMapping action;
		action.m_Name = name;

		action.m_Keys.push_back(key);
		m_Mappings.push_back(action);
	}
};

struct AxisMappings
{
	std::vector<AxisMapping> m_Mappings;

	void AddAxis(std::string name, InputCode axis, float scale)
	{
		AxisMapping axisMap;
		axisMap.m_Name = name;

		AxisProperties axisProp;
		axisProp.m_Axis = axis;
		axisProp.scale = scale;

		axisMap.m_Axis.push_back(axisProp);
		m_Mappings.push_back(axisMap);
	}

	void AddAxisMapping(std::string name)
	{
		AxisMapping axisMap;
		axisMap.m_Name = name;

		m_Mappings.push_back(axisMap);
	}

	void AddAxisSource(std::string name, InputCode axis, float scale)
	{
		for (AxisMapping& exaxis : m_Mappings)
		{
			if (exaxis.m_Name == name)
			{
				AxisProperties axisProp;
				axisProp.m_Axis = axis;
				axisProp.scale = scale;

				exaxis.m_Axis.push_back(axisProp);
			}
		}
	}
};