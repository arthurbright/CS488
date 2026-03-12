// Termm-Fall 2020

#pragma once

#include "SceneNode.hpp"

class JointNode : public SceneNode {
public:
	JointNode(const std::string & name);
	virtual ~JointNode();

	void set_joint_x(double min, double init, double max);
	void set_joint_y(double min, double init, double max);

	struct JointRange {
		double min, init, max;
	};

	double cur_x = 0.0;
	double cur_y = 0.0;


	JointRange m_joint_x, m_joint_y;

	static JointNode* headPivot;

};
