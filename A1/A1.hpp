// Termm--Fall 2020

#pragma once


#include <glm/glm.hpp>

#include "cs488-framework/CS488Window.hpp"
#include "cs488-framework/OpenGLImport.hpp"
#include "cs488-framework/ShaderProgram.hpp"

#include "maze.hpp"

class A1 : public CS488Window {
public:
	A1();
	virtual ~A1();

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

private:
	void initGrid();
	void initFloor();
	void initCube();
	void initSphere();

	// helper function to draw maze
	void drawMaze(double height);

	void moveAvatar(int dx, int dz);

	void reset();
	void dig();

	// Fields related to the shader and uniforms.
	ShaderProgram m_shader;
	GLint P_uni; // Uniform location for Projection matrix.
	GLint V_uni; // Uniform location for View matrix.
	GLint M_uni; // Uniform location for Model matrix.
	GLint col_uni;   // Uniform location for cube colour.

	// Fields related to grid geometry.
	GLuint m_grid_vao; // Vertex Array Object
	GLuint m_grid_vbo; // Vertex Buffer Object
	
	// VAO and VBO for floor, cube, and sphere
	GLuint m_floor_vao; 
	GLuint m_floor_vbo; 
	GLuint m_cube_vao;
	GLuint m_cube_vbo;
	GLuint m_sphere_vao;
	GLuint m_sphere_vbo;

	// Matrices controlling the camera and projection.
	glm::mat4 proj;
	glm::mat4 view;

	float colour[3];
	int current_col;

	Maze maze;
	// maze wall height
	float height;
	// avatar position in 2D maze coords
	int avatar_pos[2];
	// rendered avator position; used for smooth animation
	float avatar_pos_real[2];
	// changable colours
	float maze_colour[3];
	float floor_colour[3];
	float avatar_colour[3];

	// previous mouse x coord
	float mouse_prev_x;
	// whether mouse_prev_x is valid
	bool mouse_prev_valid;
	float cam_rotation;
	float momentum;
	// time (s) of next rotation update
	float next_update;
	// object scale (for zooming)
	float zoom;

	// direciton avatar is facing
	float face_direction;
	// rendered avatar facing direction; used for smooth animation
	float face_direction_real;
};
