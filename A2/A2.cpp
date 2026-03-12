// Termm--Fall 2020

#include "A2.hpp"
#include "cs488-framework/GlErrorCheck.hpp"

#include <iostream>
using namespace std;

#include <imgui/imgui.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/io.hpp>
using namespace glm;

const float PI = 3.1415926535;

//----------------------------------------------------------------------------------------
// Constructor
VertexData::VertexData()
	: numVertices(0),
	  index(0)
{
	positions.resize(kMaxVertices);
	colours.resize(kMaxVertices);
}


//----------------------------------------------------------------------------------------
// Constructor
A2::A2()
	: m_currentLineColour(vec3(0.0f))
{

}

//----------------------------------------------------------------------------------------
// Destructor
A2::~A2()
{

}

//----------------------------------------------------------------------------------------
/*
 * Called once, at program start.
 */
void A2::init()
{
	// Set the background colour.
	glClearColor(0.3, 0.5, 0.7, 1.0);

	createShaderProgram();

	glGenVertexArrays(1, &m_vao);

	enableVertexAttribIndices();

	generateVertexBuffers();

	mapVboDataToVertexAttributeLocation();

	reset();
}

void A2::reset(){
	mode = ROTATE_MODEL;
	mouse_prev_x = 0.0f;
	mouse_prev_valid = false;
	near = 1.0f;
	far = 10.0f;
	cube_origin = vec3(0.0f);
	cube_axes = mat3(1.0f);
	view_origin = vec3(0.0f, 0.0f, -5.0f);
	view_axes = mat3(1.0f);
	cube_scale = mat3(1.0f);
	fov = PI/3;
	mouse_down = vec2(0.0f);
	viewport = vec4(-0.9f, -0.9f, 0.9f, 0.9f);
}

//----------------------------------------------------------------------------------------
void A2::createShaderProgram()
{
	m_shader.generateProgramObject();
	m_shader.attachVertexShader( getAssetFilePath("VertexShader.vs").c_str() );
	m_shader.attachFragmentShader( getAssetFilePath("FragmentShader.fs").c_str() );
	m_shader.link();
}

//---------------------------------------------------------------------------------------- Spring 2020
void A2::enableVertexAttribIndices()
{
	glBindVertexArray(m_vao);

	// Enable the attribute index location for "position" when rendering.
	GLint positionAttribLocation = m_shader.getAttribLocation( "position" );
	glEnableVertexAttribArray(positionAttribLocation);

	// Enable the attribute index location for "colour" when rendering.
	GLint colourAttribLocation = m_shader.getAttribLocation( "colour" );
	glEnableVertexAttribArray(colourAttribLocation);

	// Restore defaults
	glBindVertexArray(0);

	CHECK_GL_ERRORS;
}

//----------------------------------------------------------------------------------------
void A2::generateVertexBuffers()
{
	// Generate a vertex buffer to store line vertex positions
	{
		glGenBuffers(1, &m_vbo_positions);

		glBindBuffer(GL_ARRAY_BUFFER, m_vbo_positions);

		// Set to GL_DYNAMIC_DRAW because the data store will be modified frequently.
		glBufferData(GL_ARRAY_BUFFER, sizeof(vec2) * kMaxVertices, nullptr,
				GL_DYNAMIC_DRAW);


		// Unbind the target GL_ARRAY_BUFFER, now that we are finished using it.
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		CHECK_GL_ERRORS;
	}

	// Generate a vertex buffer to store line colors
	{
		glGenBuffers(1, &m_vbo_colours);

		glBindBuffer(GL_ARRAY_BUFFER, m_vbo_colours);

		// Set to GL_DYNAMIC_DRAW because the data store will be modified frequently.
		glBufferData(GL_ARRAY_BUFFER, sizeof(vec3) * kMaxVertices, nullptr,
				GL_DYNAMIC_DRAW);


		// Unbind the target GL_ARRAY_BUFFER, now that we are finished using it.
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		CHECK_GL_ERRORS;
	}
}

//----------------------------------------------------------------------------------------
void A2::mapVboDataToVertexAttributeLocation()
{
	// Bind VAO in order to record the data mapping.
	glBindVertexArray(m_vao);

	// Tell GL how to map data from the vertex buffer "m_vbo_positions" into the
	// "position" vertex attribute index for any bound shader program.
	glBindBuffer(GL_ARRAY_BUFFER, m_vbo_positions);
	GLint positionAttribLocation = m_shader.getAttribLocation( "position" );
	glVertexAttribPointer(positionAttribLocation, 2, GL_FLOAT, GL_FALSE, 0, nullptr);

	// Tell GL how to map data from the vertex buffer "m_vbo_colours" into the
	// "colour" vertex attribute index for any bound shader program.
	glBindBuffer(GL_ARRAY_BUFFER, m_vbo_colours);
	GLint colorAttribLocation = m_shader.getAttribLocation( "colour" );
	glVertexAttribPointer(colorAttribLocation, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

	//-- Unbind target, and restore default values:
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	CHECK_GL_ERRORS;
}

//---------------------------------------------------------------------------------------
void A2::initLineData()
{
	m_vertexData.numVertices = 0;
	m_vertexData.index = 0;
}

//---------------------------------------------------------------------------------------
void A2::setLineColour (
		const glm::vec3 & colour
) {
	m_currentLineColour = colour;
}

//---------------------------------------------------------------------------------------
void A2::drawLine(
		const glm::vec2 & V0,   // Line Start (NDC coordinate)
		const glm::vec2 & V1    // Line End (NDC coordinate)
) {

	m_vertexData.positions[m_vertexData.index] = V0;
	m_vertexData.colours[m_vertexData.index] = m_currentLineColour;
	++m_vertexData.index;
	m_vertexData.positions[m_vertexData.index] = V1;
	m_vertexData.colours[m_vertexData.index] = m_currentLineColour;
	++m_vertexData.index;

	m_vertexData.numVertices += 2;
}

vec3 A2::viewTransform(vec3 p){
	p -= view_origin;
	p = p * view_axes;
	return p;
}

vec3 A2::modelTransform(vec3 p){
	p = cube_axes * p;
	p += cube_origin;
	return p;
}

vec2 A2::perspectiveTransform(vec3 p){
	if(p[2] == 0){
		return vec2(-FLT_MAX, -FLT_MAX);
	}
	return vec2(p[0]/p[2] /tan(fov/2), p[1]/p[2] /tan(fov/2));
}

vec2 A2::mapToViewport(vec2 p){
	float xscale = (viewport[2] - viewport[0])/2.0f;
	float yscale = (viewport[3] - viewport[1])/2.0f;
	float xmid = (viewport[2] + viewport[0])/2.0f;
	float ymid = (viewport[3] + viewport[1])/2.0f;

	return vec2(p[0] * xscale + xmid, p[1] * yscale + ymid);
}

static void pv2(vec2 a){
	printf("vector: %.1f, %.1f\n", a[0], a[1]);
}
static void pv3(vec3 a){
	printf("vector: %.1f, %.1f, %.1f\n", a[0], a[1], a[2]);
}

void A2::drawLineWorld(vec3 a, vec3 b){
	vec3 aa = viewTransform(a);
	vec3 bb = viewTransform(b);
	if(!clip3d(aa, bb, -vec3(0.0f, 0.0f, 1.0f), -near)){
		return;
	}
	if(!clip3d(aa, bb, vec3(0.0f, 0.0f, 1.0f), far)){
		return;
	}

	vec2 aaa = perspectiveTransform(aa);
	vec2 bbb = perspectiveTransform(bb);
	if(!clip2d(aaa, bbb, vec2(1.0, 0.0), 1.0)) return;
	if(!clip2d(aaa, bbb, vec2(-1.0, 0.0), 1.0)) return;
	if(!clip2d(aaa, bbb, vec2(0.0, 1.0), 1.0)) return;
	if(!clip2d(aaa, bbb, vec2(0.0, -1.0), 1.0)) return;


	drawLine(mapToViewport(aaa), mapToViewport(bbb));
}

void A2::drawLineModel(vec3 a, vec3 b){
	drawLineWorld(modelTransform(a), modelTransform(b));
}

//returns false if line is not in view at all
bool A2::clip3d(vec3 &a, vec3 &b, vec3 norm, float dist){
	float da = dot(norm, a) - dist;
	float db = dot(norm, b) - dist;

	if(da <= 0.0f && db <= 0.0f) return true;
	if(da > 0.0f && db > 0.0f){
		return false;
	}

	float t = da/(da - db);
	if(da > 0.0f){
		// clip A
		a = t * (b - a) + a;
	}
	else{
		b = t * (b - a) + a;
	}

	return true;
}

bool A2::clip2d(vec2 &a, vec2 &b, vec2 norm, float dist){
	float da = dot(norm, a) - dist;
	float db = dot(norm, b) - dist;

	if(da <= 0.0f && db <= 0.0f) return true;
	if(da > 0.0f && db > 0.0f) return false;

	float t = da/(da - db);
	if(da > 0.0f){
		a = t * (b - a) + a;
	}
	else{
		b = t * (b - a) + a;
	}

	return true;
}


//----------------------------------------------------------------------------------------
/*
 * Called once per frame, before guiLogic().
 */
void A2::appLogic()
{
	// Place per frame, application logic here ...
	for(int i = 0; i < 3; i ++){
			cube_scale[i][i] = glm::clamp(cube_scale[i][i], 0.1f, 10.0f);
	}
	fov = glm::clamp(fov, 5.0f * PI/180.0f, 160 * PI/180.0f);
	near = glm::clamp(near, 0.1f, glm::min(30.0f, far));
	// near = glm::clamp(near, 0.1f, far);
	// far = glm::clamp(far, 0.1f, 30.0f);
	far = glm::clamp(far, glm::max(near, 0.1f), 30.0f);
	near = glm::clamp(near, 0.1f, glm::min(30.0f, far));


	int width, height;
	glfwGetWindowSize(m_window, &width, &height);

	viewport[0] = glm::clamp(viewport[0], -((float) height - 1)/height, 1.0f);
	viewport[2] = glm::clamp(viewport[2], -((float) height - 1)/height, 1.0f);
	viewport[1] = glm::clamp(viewport[1], -((float) width - 1)/width, 1.0f);
	viewport[3] = glm::clamp(viewport[3], -((float) width - 1)/width, 1.0f);
	

	// Call at the beginning of frame, before drawing lines:
	initLineData();

	// draw world gnomon
	setLineColour(vec3(0.0f, 1.0f, 1.0f));
	drawLineWorld(vec3(0.0f), vec3(1.0f, 0.0f, 0.0f));
	setLineColour(vec3(1.0f, 0.0f, 1.0f));
	drawLineWorld(vec3(0.0f), vec3(0.0f, 1.0f, 0.0f));
	setLineColour(vec3(1.0f, 1.0f, 0.0f));
	drawLineWorld(vec3(0.0f), vec3(0.0f, 0.0f, 1.0f));

	// draw cube gnomon
	setLineColour(vec3(1.0f, 0.0f, 0.0f));
	drawLineModel(vec3(0.0f), vec3(1.0f, 0.0f, 0.0f));
	setLineColour(vec3(0.0f, 1.0f, 0.0f));
	drawLineModel(vec3(0.0f), vec3(0.0f, 1.0f, 0.0f));
	setLineColour(vec3(0.0f, 0.0f, 1.0f));
	drawLineModel(vec3(0.0f), vec3(0.0f, 0.0f, 1.0f));

	// draw cube
	setLineColour(vec3(1.0f, 1.0f, 1.0f));
	for(int i = 0; i < 24; i += 2){
		drawLineModel(cube_scale * cube_verts[i], cube_scale * cube_verts[i + 1]);
	}


	// Draw viewport
	setLineColour(vec3(1.0f, 0.7f, 0.8f));
	drawLine(vec2(viewport[0], viewport[1]), vec2(viewport[2], viewport[1]));
	drawLine(vec2(viewport[0], viewport[1]), vec2(viewport[0], viewport[3]));
	drawLine(vec2(viewport[2], viewport[3]), vec2(viewport[2], viewport[1]));
	drawLine(vec2(viewport[2], viewport[3]), vec2(viewport[0], viewport[3]));


	// // Draw inner square:
	// setLineColour(vec3(0.2f, 1.0f, 1.0f));
	// drawLine(vec2(-0.25f, -0.25f), vec2(0.25f, -0.25f));
	// drawLine(vec2(0.25f, -0.25f), vec2(0.25f, 0.25f));
	// drawLine(vec2(0.25f, 0.25f), vec2(-0.25f, 0.25f));
	// drawLine(vec2(-0.25f, 0.25f), vec2(-0.25f, -0.25f));
}

//----------------------------------------------------------------------------------------
/*
 * Called once per frame, after appLogic(), but before the draw() method.
 */

void A2::guiLogic()
{
	static bool firstRun(true);
	if (firstRun) {
		ImGui::SetNextWindowPos(ImVec2(50, 50));
		firstRun = false;
	}

	static bool showDebugWindow(true);
	ImGuiWindowFlags windowFlags(ImGuiWindowFlags_AlwaysAutoResize);
	float opacity(0.5f);

	ImGui::Begin("Properties", &showDebugWindow, ImVec2(100,100), opacity,
			windowFlags);


		// Add more gui elements here here ...
		if( ImGui::RadioButton( "Rotate View (O)", &mode, ROTATE_VIEW ) ) {
			mode = ROTATE_VIEW;
		}
		if( ImGui::RadioButton( "Translate View (E)", &mode, TRANSLATE_VIEW ) ) {
			mode = TRANSLATE_VIEW;
		}
		if( ImGui::RadioButton( "Persepctive (P)", &mode, PERSEPCTIVE ) ) {
			mode = PERSEPCTIVE;
		}
		if( ImGui::RadioButton( "Rotate Model (R)", &mode, ROTATE_MODEL ) ) {
			mode = ROTATE_MODEL;
		}
		if( ImGui::RadioButton( "Translate Model (T)", &mode, TRANSLATE_MODEL ) ) {
			mode = TRANSLATE_MODEL;
		}
		if( ImGui::RadioButton( "Scale Model (S)", &mode, SCALE_MODEL ) ) {
			mode = SCALE_MODEL;
		}
		if( ImGui::RadioButton( "Viewport (V)", &mode, VIEWPORT ) ) {
			mode = VIEWPORT;
		}

		if( ImGui::Button( "Reset (A)" ) ) {
			reset();
		}

		// Create Button, and check if it was clicked:
		if( ImGui::Button( "Quit Application" ) ) {
			glfwSetWindowShouldClose(m_window, GL_TRUE);
		}

		ImGui::Text( "Framerate: %.1f FPS", ImGui::GetIO().Framerate );
		ImGui::Text( "Near: %.1f, Far: %.1f", near, far );

	ImGui::End();
}

//----------------------------------------------------------------------------------------
void A2::uploadVertexDataToVbos() {

	//-- Copy vertex position data into VBO, m_vbo_positions:
	{
		glBindBuffer(GL_ARRAY_BUFFER, m_vbo_positions);
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vec2) * m_vertexData.numVertices,
				m_vertexData.positions.data());
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		CHECK_GL_ERRORS;
	}

	//-- Copy vertex colour data into VBO, m_vbo_colours:
	{
		glBindBuffer(GL_ARRAY_BUFFER, m_vbo_colours);
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vec3) * m_vertexData.numVertices,
				m_vertexData.colours.data());
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		CHECK_GL_ERRORS;
	}
}

//----------------------------------------------------------------------------------------
/*
 * Called once per frame, after guiLogic().
 */
void A2::draw()
{
	uploadVertexDataToVbos();

	glBindVertexArray(m_vao);

	m_shader.enable();
		glDrawArrays(GL_LINES, 0, m_vertexData.numVertices);
	m_shader.disable();

	// Restore defaults
	glBindVertexArray(0);

	CHECK_GL_ERRORS;
}

//----------------------------------------------------------------------------------------
/*
 * Called once, after program is signaled to terminate.
 */
void A2::cleanup()
{

}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles cursor entering the window area events.
 */
bool A2::cursorEnterWindowEvent (
		int entered
) {
	bool eventHandled(false);

	// Fill in with event handling code...

	return eventHandled;
}

static mat3 rotationMatrix(float theta, int xyz){
	// x = 0, y = 1, z = 2
	mat3 ans = mat3(0.0f);

	int r1 = (xyz + 1) % 3;
	int r2 = (xyz + 2) % 3;

	ans[xyz][xyz] = 1.0f;
	ans[r1][r1] = cos(theta);
	ans[r2][r2] = cos(theta);
	ans[r1][r2] = -sin(theta);
	ans[r2][r1] = sin(theta);
	return ans;

}

static void pmat3(mat3 m){
	for(int i = 0; i < 3; i ++){
		printf("%.2f %.2f %.2f\n", m[i][0], m[i][1], m[i][2]);

	}
			cout << endl;
}

static mat3 rotateAroundAxis(mat3 axes, int axis, float theta){
	// rotate desired axis to align with y
	vec3 skew = axes[axis];

	// axes = transpose(axes);

	if(skew[0] == 0.0f && skew[2] == 0.0f){
		// already aligned, just need to flip
		if(skew[1] < 0) return rotationMatrix(-theta, 1) * axes;
		return (rotationMatrix(theta, 1) * axes);
	}
	
	float phi = atan2(skew[2], skew[0]);

	axes = rotationMatrix(-phi, 1) * axes; // rotate so skew is aligned with xy plane
	skew = rotationMatrix(-phi, 1) * skew;
	
	float phi2 = atan2(skew[0], skew[1]);
	axes = rotationMatrix(-phi2, 2) * axes; // rotate so skew is aligned with y

	axes = rotationMatrix(theta, 1) * axes; //execute desired rotation

	
	// revert setup rotations
	axes = rotationMatrix(phi, 1) * rotationMatrix(phi2, 2) * axes;
	return axes;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles mouse cursor movement events.
 */
bool A2::mouseMoveEvent (
		double xPos,
		double yPos
) {
	bool eventHandled(false);

	// Fill in with event handling code...
	if (!ImGui::IsMouseHoveringAnyWindow()) {
		// LEFT CLICK
		float delta = 0.0f;
		bool mouse_left = ImGui::IsMouseDown(0);
		bool mouse_right = ImGui::IsMouseDown(1);
		bool mouse_mid = ImGui::IsMouseDown(2);

		const float sens_tr = 0.03f;
		const float sens_rot = 0.01f;

		if(mouse_left || mouse_right || mouse_mid){
			if(mouse_prev_valid){
				delta = (xPos - mouse_prev_x);
			}
			else{
				delta = 0.0f;
			}
			mouse_prev_valid = true;
			mouse_prev_x = xPos;
		}
		if(mode == PERSEPCTIVE){
			if(mouse_left) fov += delta * 0.03f;
			float sens = 0.05f;
			if(mouse_mid) near += delta * sens;
			if(mouse_right) far += delta * sens;
		}
		if(mode == TRANSLATE_VIEW){
			if(mouse_left) view_origin += view_axes[0] * sens_tr * delta;
			if(mouse_mid) view_origin += view_axes[1] * sens_tr * delta;
			if(mouse_right) view_origin += view_axes[2] * sens_tr * delta;
		}
		if(mode == ROTATE_VIEW){
			if(mouse_left) view_axes = rotateAroundAxis(view_axes, 0, sens_rot * delta);
			if(mouse_mid) view_axes = rotateAroundAxis(view_axes, 1, sens_rot * delta);
			if(mouse_right) view_axes = rotateAroundAxis(view_axes, 2, sens_rot * delta);
		}
		if(mode == TRANSLATE_MODEL){
			if(mouse_left) cube_origin += cube_axes[0] * sens_tr * delta;
			if(mouse_mid) cube_origin += cube_axes[1] * sens_tr * delta;
			if(mouse_right) cube_origin += cube_axes[2] * sens_tr * delta;
		}
		if(mode == ROTATE_MODEL){
			if(mouse_left) cube_axes = rotateAroundAxis(cube_axes, 0, sens_rot * delta);
			if(mouse_mid) cube_axes = rotateAroundAxis(cube_axes, 1, sens_rot * delta);
			if(mouse_right) cube_axes = rotateAroundAxis(cube_axes, 2, sens_rot * delta);
		}
		if(mode == SCALE_MODEL){
			float sens_scale = 0.01f;
			if(mouse_left) cube_scale[0][0] += delta * sens_scale;
			if(mouse_mid) cube_scale[1][1] += delta * sens_scale;
			if(mouse_right) cube_scale[2][2] += delta * sens_scale;
		}
		if(mode == VIEWPORT){
			if(mouse_left){
				double x, y;
				int width, height;
				glfwGetWindowSize(m_window, &width, &height);
				glfwGetCursorPos(m_window, &x, &y);

				//convert to screen coords
				float xf = (x/width) * 2.0f - 1.0f;
				float yf = -(y/height) * 2.0f + 1.0f;
				vec2 other_corner = vec2(xf, yf);
				viewport = vec4(min(mouse_down, other_corner), max(mouse_down, other_corner));
				// viewport = vec4(min(mouse_down[0], xf), min(mouse_down[1], yf),
				                // max(mouse_down[0], xf), max(mouse_down[1], yf));
			}
		}
	}

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles mouse button events.
 */
bool A2::mouseButtonInputEvent (
		int button,
		int action,
		int mods
) {
	bool eventHandled(false);

	if (!ImGui::IsMouseHoveringAnyWindow()) {
		if((button == GLFW_MOUSE_BUTTON_RIGHT || button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_MIDDLE)
		 && action == GLFW_PRESS){
			mouse_prev_valid = false;
		}
		else if(button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE){

		}

		if(button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && mode == VIEWPORT){
			double x, y;
			int width, height;
			glfwGetWindowSize(m_window, &width, &height);
			glfwGetCursorPos(m_window, &x, &y);

			//convert to screen coords
			x = (x/width) * 2.0f - 1.0f;
			y = -(y/height) * 2.0f + 1.0f;

			mouse_down = vec2(x, y);
			viewport = vec4(x, y, x, y);
		}
	}

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles mouse scroll wheel events.
 */
bool A2::mouseScrollEvent (
		double xOffSet,
		double yOffSet
) {
	bool eventHandled(false);

	// Fill in with event handling code...

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles window resize events.
 */
bool A2::windowResizeEvent (
		int width,
		int height
) {
	bool eventHandled(false);

	// Fill in with event handling code...

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles key input events.
 */
bool A2::keyInputEvent (
		int key,
		int action,
		int mods
) {
	bool eventHandled(false);

	// Fill in with event handling code...
	if(action == GLFW_PRESS){
		if(key == 'Q') glfwSetWindowShouldClose(m_window, GL_TRUE);
		if(key == 'O') mode = ROTATE_VIEW;
		if(key == 'E') mode = TRANSLATE_VIEW;
		if(key == 'P') mode = PERSEPCTIVE;
		if(key == 'R') mode = ROTATE_MODEL;
		if(key == 'T') mode = TRANSLATE_MODEL;
		if(key == 'S') mode = SCALE_MODEL;
		if(key == 'V') mode = VIEWPORT;
		if(key == 'A') reset();

		eventHandled = true;
	}

	return eventHandled;
}
