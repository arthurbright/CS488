// Termm--Fall 2020

#pragma once

#include "cs488-framework/CS488Window.hpp"
#include "cs488-framework/OpenGLImport.hpp"
#include "cs488-framework/ShaderProgram.hpp"

#include <glm/glm.hpp>

#include <vector>

// Set a global maximum number of vertices in order to pre-allocate VBO data
// in one shot, rather than reallocating each frame.
const GLsizei kMaxVertices = 1000;


// Convenience class for storing vertex data in CPU memory.
// Data should be copied over to GPU memory via VBO storage before rendering.
class VertexData {
public:
	VertexData();

	std::vector<glm::vec2> positions;
	std::vector<glm::vec3> colours;
	GLuint index;
	GLsizei numVertices;
};

enum Mode {
  ROTATE_VIEW,
  TRANSLATE_VIEW,
  PERSEPCTIVE,
  ROTATE_MODEL,
  TRANSLATE_MODEL,
  SCALE_MODEL,
  VIEWPORT
};


class A2 : public CS488Window {
public:
	A2();
	virtual ~A2();

protected:
	virtual void init() override;
	virtual void appLogic() override;
	virtual void guiLogic() override;
	virtual void draw() override;
	virtual void cleanup() override;

	virtual bool cursorEnterWindowEvent(int entered) override;
	virtual bool mouseMoveEvent(double xPos, double yPos) override;
	virtual bool mouseButtonInputEvent(int button, int actions, int mods) override;
	virtual bool mouseScrollEvent(double xOffSet, double yOffSet) override;
	virtual bool windowResizeEvent(int width, int height) override;
	virtual bool keyInputEvent(int key, int action, int mods) override;

	void createShaderProgram();
	void enableVertexAttribIndices();
	void generateVertexBuffers();
	void mapVboDataToVertexAttributeLocation();
	void uploadVertexDataToVbos();

	void initLineData();
	void reset();

	void setLineColour(const glm::vec3 & colour);

	void drawLine (
			const glm::vec2 & v0,
			const glm::vec2 & v1
	);

	ShaderProgram m_shader;

	GLuint m_vao;            // Vertex Array Object
	GLuint m_vbo_positions;  // Vertex Buffer Object
	GLuint m_vbo_colours;    // Vertex Buffer Object

	VertexData m_vertexData;

	glm::vec3 m_currentLineColour;

	
	int mode; // radio button mode

	// previous mouse x coord
	float mouse_prev_x;
	// whether mouse_prev_x is valid
	bool mouse_prev_valid;

	float near;
	float far;


	glm::vec3 cube_origin;
	glm::mat3 cube_axes;
	glm::mat3 cube_scale;
	// vec3 cube_z;
	// float3 cube_rot;
	glm::vec3 view_origin;
	glm::mat3 view_axes;
	// vec3 view_dir;

	glm::vec2 perspectiveTransform(glm::vec3 p);
	glm::vec3 viewTransform(glm::vec3 p);
	glm::vec3 modelTransform(glm::vec3 p);
	glm::vec2 mapToViewport(glm::vec2 p);
	bool clip3d(glm::vec3 &a, glm::vec3 &b, glm::vec3 norm, float dist);
	bool clip2d(glm::vec2 &a, glm::vec2 &b, glm::vec2 norm, float dist);


	float fov;

	glm::vec2 mouse_down;
	glm::vec4 viewport;

	glm::vec3 cube_verts[24] = {
		glm::vec3(-1, -1, -1), glm::vec3(1, -1, -1), 
		glm::vec3(1, -1, -1), glm::vec3(1, 1, -1), 
		glm::vec3(1, 1, -1), glm::vec3(-1, 1, -1), 
		glm::vec3(-1, 1, -1), glm::vec3(-1, -1, -1), 

		glm::vec3(-1, -1, 1), glm::vec3(1, -1, 1), 
		glm::vec3(1, -1, 1), glm::vec3(1, 1, 1), 
		glm::vec3(1, 1, 1), glm::vec3(-1, 1, 1), 
		glm::vec3(-1, 1, 1), glm::vec3(-1, -1, 1), 

		glm::vec3(-1, -1, -1), glm::vec3(-1, -1, 1), 
		glm::vec3(1, -1, -1), glm::vec3(1, -1, 1), 
		glm::vec3(1, 1, -1), glm::vec3(1, 1, 1), 
		glm::vec3(-1, 1, -1), glm::vec3(-1, 1, 1), 
	};
	void drawLineModel(glm::vec3  a, glm::vec3  b);
	void drawLineWorld(glm::vec3  a, glm::vec3  b);

};
