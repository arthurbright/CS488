// Termm-Fall 2020

#pragma once

#include "cs488-framework/CS488Window.hpp"
#include "cs488-framework/OpenGLImport.hpp"
#include "cs488-framework/ShaderProgram.hpp"
#include "cs488-framework/MeshConsolidator.hpp"

#include "SceneNode.hpp"
#include "JointNode.hpp"

#include <glm/glm.hpp>
#include <memory>
#include <vector>

struct LightSource {
	glm::vec3 position;
	glm::vec3 rgbIntensity;
};

struct Undo{
	double old_x;
	double old_y;
	double new_x;
	double new_y;
};



class A3 : public CS488Window {
public:
	A3(const std::string & luaSceneFile);
	virtual ~A3();

protected:
	virtual void init() override;
	virtual void appLogic() override;
	virtual void guiLogic() override;
	virtual void draw() override;
	virtual void cleanup() override;

	//-- Virtual callback methods
	virtual bool cursorEnterWindowEvent(int entered) override;
	virtual bool mouseMoveEvent(double xPos, double yPos) override;
	virtual bool mouseButtonInputEvent(int button, int actions, int mods) override;
	virtual bool mouseScrollEvent(double xOffSet, double yOffSet) override;
	virtual bool windowResizeEvent(int width, int height) override;
	virtual bool keyInputEvent(int key, int action, int mods) override;

	//-- One time initialization methods:
	void processLuaSceneFile(const std::string & filename);
	void createShaderProgram();
	void enableVertexShaderInputSlots();
	void uploadVertexDataToVbos(const MeshConsolidator & meshConsolidator);
	void mapVboDataToVertexShaderInputLocations();
	void initViewMatrix();
	void initLightSources();

	void initPerspectiveMatrix();
	void uploadCommonSceneUniforms();
	void renderSceneGraph( SceneNode &node);
	void renderArcCircle();

	glm::mat4 m_perpsective;
	glm::mat4 m_view;

	LightSource m_light;

	//-- GL resources for mesh geometry data:
	GLuint m_vao_meshData;
	GLuint m_vbo_vertexPositions;
	GLuint m_vbo_vertexNormals;
	GLint m_positionAttribLocation;
	GLint m_normalAttribLocation;
	ShaderProgram m_shader;

	//-- GL resources for trackball circle geometry:
	GLuint m_vbo_arcCircle;
	GLuint m_vao_arcCircle;
	GLint m_arc_positionAttribLocation;
	ShaderProgram m_shader_arcCircle;

	// BatchInfoMap is an associative container that maps a unique MeshId to a BatchInfo
	// object. Each BatchInfo object contains an index offset and the number of indices
	// required to render the mesh with identifier MeshId.
	BatchInfoMap m_batchInfoMap;

	std::string m_luaSceneFile;

	std::shared_ptr<SceneNode> m_rootNode;

	// Added functions/fields:
	void reset_position();
	void reset_orientation();
	void reset_joints();
	void reset_joints_rec(SceneNode* node);
	void reset_all();

	void undo();
	void redo();

	bool draw_circle = false;
	bool zbuffer = true;
	bool backface_cull = false;
	bool frontface_cull = false;
	
	int interaction_mode = 0;

	// mouse movement
	glm::vec2 mouse_last_pos;
	bool mouse_last_valid = false;

	glm::mat4 m_model_trans;
	glm::mat4 m_model_rot;
	glm::vec3 sphereCoords(glm::vec2 mousePos, const int& width, const int& height, const float& R);

	void renderNode( SceneNode* node);

	std::vector<glm::mat4> transformation_stack;

	float angle = 0;
	float angle2 = 0;

	// picking
	void pick();
	std::set<SceneNode*> selected; // only store selected joints
	bool do_picking = false;
	SceneNode* getJoint( SceneNode* node);

public:
	std::vector<std::map<JointNode*, Undo>> undoStack;
	int nextAction = 0;

	void getJointAngles(std::map<JointNode*, Undo>& frame, SceneNode* node, bool is_new);

	int undoStatusMessage = 0;
};
