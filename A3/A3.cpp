// Termm-Fall 2020

#include "A3.hpp"
#include "scene_lua.hpp"
using namespace std;

#include "cs488-framework/GlErrorCheck.hpp"
#include "cs488-framework/MathUtils.hpp"
#include "GeometryNode.hpp"
#include "JointNode.hpp"

#include <imgui/imgui.h>

#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/io.hpp>
#include <glm/gtc/matrix_transform.hpp>

using namespace glm;

static bool show_gui = true;

const size_t CIRCLE_PTS = 48;

//----------------------------------------------------------------------------------------
// Constructor
A3::A3(const std::string & luaSceneFile)
	: m_luaSceneFile(luaSceneFile),
	  m_positionAttribLocation(0),
	  m_normalAttribLocation(0),
	  m_vao_meshData(0),
	  m_vbo_vertexPositions(0),
	  m_vbo_vertexNormals(0),
	  m_vao_arcCircle(0),
	  m_vbo_arcCircle(0)
{

}

//----------------------------------------------------------------------------------------
// Destructor
A3::~A3()
{

}

//----------------------------------------------------------------------------------------
/*
 * Called once, at program start.
 */
void A3::init()
{
	// Set the background colour.
	glClearColor(0.85, 0.85, 0.85, 1.0);

	createShaderProgram();

	glGenVertexArrays(1, &m_vao_arcCircle);
	glGenVertexArrays(1, &m_vao_meshData);
	enableVertexShaderInputSlots();

	processLuaSceneFile(m_luaSceneFile);

	// Load and decode all .obj files at once here.  You may add additional .obj files to
	// this list in order to support rendering additional mesh types.  All vertex
	// positions, and normals will be extracted and stored within the MeshConsolidator
	// class.
	unique_ptr<MeshConsolidator> meshConsolidator (new MeshConsolidator{
			getAssetFilePath("cube.obj"),
			getAssetFilePath("sphere.obj"),
			getAssetFilePath("suzanne.obj")
	});


	// Acquire the BatchInfoMap from the MeshConsolidator.
	meshConsolidator->getBatchInfoMap(m_batchInfoMap);

	// Take all vertex data within the MeshConsolidator and upload it to VBOs on the GPU.
	uploadVertexDataToVbos(*meshConsolidator);

	mapVboDataToVertexShaderInputLocations();

	initPerspectiveMatrix();

	initViewMatrix();

	initLightSources();


	// Exiting the current scope calls delete automatically on meshConsolidator freeing
	// all vertex data resources.  This is fine since we already copied this data to
	// VBOs on the GPU.  We have no use for storing vertex data on the CPU side beyond
	// this point.
}

//----------------------------------------------------------------------------------------
void A3::processLuaSceneFile(const std::string & filename) {
	// This version of the code treats the Lua file as an Asset,
	// so that you'd launch the program with just the filename
	// of a puppet in the Assets/ directory.
	// std::string assetFilePath = getAssetFilePath(filename.c_str());
	// m_rootNode = std::shared_ptr<SceneNode>(import_lua(assetFilePath));

	// This version of the code treats the main program argument
	// as a straightforward pathname.
	m_rootNode = std::shared_ptr<SceneNode>(import_lua(filename));
	if (!m_rootNode) {
		std::cerr << "Could Not Open " << filename << std::endl;
	}
}

//----------------------------------------------------------------------------------------
void A3::createShaderProgram()
{
	m_shader.generateProgramObject();
	// m_shader.attachVertexShader( getAssetFilePath("VertexShader.vs").c_str() );
	// m_shader.attachFragmentShader( getAssetFilePath("FragmentShader.fs").c_str() );
	m_shader.attachVertexShader( getAssetFilePath("Phong.vs").c_str() );
	m_shader.attachFragmentShader( getAssetFilePath("Phong.fs").c_str() );
	m_shader.link();

	m_shader_arcCircle.generateProgramObject();
	m_shader_arcCircle.attachVertexShader( getAssetFilePath("arc_VertexShader.vs").c_str() );
	m_shader_arcCircle.attachFragmentShader( getAssetFilePath("arc_FragmentShader.fs").c_str() );
	m_shader_arcCircle.link();
}

//----------------------------------------------------------------------------------------
void A3::enableVertexShaderInputSlots()
{
	//-- Enable input slots for m_vao_meshData:
	{
		glBindVertexArray(m_vao_meshData);

		// Enable the vertex shader attribute location for "position" when rendering.
		m_positionAttribLocation = m_shader.getAttribLocation("position");
		glEnableVertexAttribArray(m_positionAttribLocation);

		// Enable the vertex shader attribute location for "normal" when rendering.
		m_normalAttribLocation = m_shader.getAttribLocation("normal");
		glEnableVertexAttribArray(m_normalAttribLocation);

		CHECK_GL_ERRORS;
	}


	//-- Enable input slots for m_vao_arcCircle:
	{
		glBindVertexArray(m_vao_arcCircle);

		// Enable the vertex shader attribute location for "position" when rendering.
		m_arc_positionAttribLocation = m_shader_arcCircle.getAttribLocation("position");
		glEnableVertexAttribArray(m_arc_positionAttribLocation);

		CHECK_GL_ERRORS;
	}

	// Restore defaults
	glBindVertexArray(0);
}

//----------------------------------------------------------------------------------------
void A3::uploadVertexDataToVbos (
		const MeshConsolidator & meshConsolidator
) {
	// Generate VBO to store all vertex position data
	{
		glGenBuffers(1, &m_vbo_vertexPositions);

		glBindBuffer(GL_ARRAY_BUFFER, m_vbo_vertexPositions);

		glBufferData(GL_ARRAY_BUFFER, meshConsolidator.getNumVertexPositionBytes(),
				meshConsolidator.getVertexPositionDataPtr(), GL_STATIC_DRAW);

		glBindBuffer(GL_ARRAY_BUFFER, 0);
		CHECK_GL_ERRORS;
	}

	// Generate VBO to store all vertex normal data
	{
		glGenBuffers(1, &m_vbo_vertexNormals);

		glBindBuffer(GL_ARRAY_BUFFER, m_vbo_vertexNormals);

		glBufferData(GL_ARRAY_BUFFER, meshConsolidator.getNumVertexNormalBytes(),
				meshConsolidator.getVertexNormalDataPtr(), GL_STATIC_DRAW);

		glBindBuffer(GL_ARRAY_BUFFER, 0);
		CHECK_GL_ERRORS;
	}

	// Generate VBO to store the trackball circle.
	{
		glGenBuffers( 1, &m_vbo_arcCircle );
		glBindBuffer( GL_ARRAY_BUFFER, m_vbo_arcCircle );

		float *pts = new float[ 2 * CIRCLE_PTS ];
		for( size_t idx = 0; idx < CIRCLE_PTS; ++idx ) {
			float ang = 2.0 * M_PI * float(idx) / CIRCLE_PTS;
			pts[2*idx] = cos( ang );
			pts[2*idx+1] = sin( ang );
		}

		glBufferData(GL_ARRAY_BUFFER, 2*CIRCLE_PTS*sizeof(float), pts, GL_STATIC_DRAW);

		glBindBuffer(GL_ARRAY_BUFFER, 0);
		CHECK_GL_ERRORS;
	}
}

//----------------------------------------------------------------------------------------
void A3::mapVboDataToVertexShaderInputLocations()
{
	// Bind VAO in order to record the data mapping.
	glBindVertexArray(m_vao_meshData);

	// Tell GL how to map data from the vertex buffer "m_vbo_vertexPositions" into the
	// "position" vertex attribute location for any bound vertex shader program.
	glBindBuffer(GL_ARRAY_BUFFER, m_vbo_vertexPositions);
	glVertexAttribPointer(m_positionAttribLocation, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

	// Tell GL how to map data from the vertex buffer "m_vbo_vertexNormals" into the
	// "normal" vertex attribute location for any bound vertex shader program.
	glBindBuffer(GL_ARRAY_BUFFER, m_vbo_vertexNormals);
	glVertexAttribPointer(m_normalAttribLocation, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

	//-- Unbind target, and restore default values:
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	CHECK_GL_ERRORS;

	// Bind VAO in order to record the data mapping.
	glBindVertexArray(m_vao_arcCircle);

	// Tell GL how to map data from the vertex buffer "m_vbo_arcCircle" into the
	// "position" vertex attribute location for any bound vertex shader program.
	glBindBuffer(GL_ARRAY_BUFFER, m_vbo_arcCircle);
	glVertexAttribPointer(m_arc_positionAttribLocation, 2, GL_FLOAT, GL_FALSE, 0, nullptr);

	//-- Unbind target, and restore default values:
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	CHECK_GL_ERRORS;
}

//----------------------------------------------------------------------------------------
void A3::initPerspectiveMatrix()
{
	float aspect = ((float)m_windowWidth) / m_windowHeight;
	m_perpsective = glm::perspective(degreesToRadians(60.0f), aspect, 0.1f, 100.0f);
}


//----------------------------------------------------------------------------------------
void A3::initViewMatrix() {
	m_view = glm::lookAt(vec3(0.0f, 0.0f, 10.0f), vec3(0.0f, 0.0f, -1.0f),
			vec3(0.0f, 1.0f, 0.0f));
}

//----------------------------------------------------------------------------------------
void A3::initLightSources() {
	// World-space position
	m_light.position = vec3(10.0f, 10.0f, 10.0f);
	m_light.rgbIntensity = vec3(1.0f); // light
}

//----------------------------------------------------------------------------------------
void A3::uploadCommonSceneUniforms() {
	m_shader.enable();
	{
		//-- Set Perpsective matrix uniform for the scene:
		GLint location = m_shader.getUniformLocation("Perspective");
		glUniformMatrix4fv(location, 1, GL_FALSE, value_ptr(m_perpsective));
		CHECK_GL_ERRORS;

		// upload picking bool
		location = m_shader.getUniformLocation("picking");
		glUniform1i( location, do_picking ? 1 : 0 );

		//-- Set LightSource uniform for the scene:
		{
			location = m_shader.getUniformLocation("light.position");
			glUniform3fv(location, 1, value_ptr(m_light.position));
			location = m_shader.getUniformLocation("light.rgbIntensity");
			glUniform3fv(location, 1, value_ptr(m_light.rgbIntensity));
			CHECK_GL_ERRORS;
		}

		//-- Set background light ambient intensity
		{
			location = m_shader.getUniformLocation("ambientIntensity");
			vec3 ambientIntensity(0.2f);
			glUniform3fv(location, 1, value_ptr(ambientIntensity));
			CHECK_GL_ERRORS;
		}
	}
	m_shader.disable();
}

//----------------------------------------------------------------------------------------
/*
 * Called once per frame, before guiLogic().
 */
void A3::appLogic()
{
	// Place per frame, application logic here ...

	uploadCommonSceneUniforms();
}

//----------------------------------------------------------------------------------------
/*
 * Called once per frame, after appLogic(), but before the draw() method.
 */
void A3::guiLogic()
{
	if( !show_gui ) {
		return;
	}

	static bool firstRun(true);
	if (firstRun) {
		ImGui::SetNextWindowPos(ImVec2(50, 50));
		firstRun = false;
	}

	static bool showDebugWindow(true);
	ImGuiWindowFlags windowFlags(ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_MenuBar);
	float opacity(0.5f);

	ImGui::Begin("Properties", &showDebugWindow, ImVec2(100,100), opacity,
			windowFlags);

		// Add more gui elements here here ...
		if (ImGui::BeginMenuBar()) {
			if (ImGui::BeginMenu("Application")) {
				if (ImGui::MenuItem("Reset Position", "I")) { reset_position(); }
				if (ImGui::MenuItem("Reset Orientation", "O")) { reset_orientation(); }
				if (ImGui::MenuItem("Reset Joints", "S")) { reset_joints(); }
				if (ImGui::MenuItem("Reset All", "A")) { reset_all(); }
				if (ImGui::MenuItem("Quit", "Q")) { glfwSetWindowShouldClose(m_window, GL_TRUE); }
				ImGui::EndMenu();
			}
			if (ImGui::BeginMenu("Edit")) {
				if (ImGui::MenuItem("Undo", "U")) { undo(); }
				if (ImGui::MenuItem("Redo", "R")) { redo(); }
				ImGui::EndMenu();
			}
			if (ImGui::BeginMenu("Options")) {
				if (ImGui::Checkbox("Circle (C)", &draw_circle)) {}
				if (ImGui::Checkbox("Z-buffer (Z)", &zbuffer)) {}
				if (ImGui::Checkbox("Backface Culling (B)", &backface_cull)) {}
				if (ImGui::Checkbox("Frontface Culling (F)", &frontface_cull)) {}
				ImGui::EndMenu();
			}
			ImGui::EndMenuBar();
		}
    	
		ImGui::Text( "Interaction Mode:");
		ImGui::RadioButton("Position/Orientation (P)", &interaction_mode, 0); 
		ImGui::RadioButton("Joints (J)", &interaction_mode, 1); 

		if(undoStatusMessage == 1){
			ImGui::Text("Cannot undo; reached end of undo/redo stack.");
		}
		if(undoStatusMessage == 2){
			ImGui::Text("Cannot redo; reached end of undo/redo stack.");
		}

		// Create Button, and check if it was clicked:
		if( ImGui::Button( "Quit Application" ) ) {
			glfwSetWindowShouldClose(m_window, GL_TRUE);
		}

		ImGui::Text( "Framerate: %.1f FPS", ImGui::GetIO().Framerate );

	ImGui::End();
}

//----------------------------------------------------------------------------------------
// Update mesh specific shader uniforms:
static void updateShaderUniforms(
		const ShaderProgram & shader,
		const GeometryNode & node,
		const glm::mat4 & viewMatrix,
		const bool& do_picking,
		const bool& is_selected,
		const unsigned int& idx,
		const bool& is_joint_mode
) {

	shader.enable();
	{
		//-- Set ModelView matrix:
		GLint location = shader.getUniformLocation("ModelView");
		mat4 modelView = viewMatrix * node.trans;
		glUniformMatrix4fv(location, 1, GL_FALSE, value_ptr(modelView));
		CHECK_GL_ERRORS;

		if( do_picking ) {
			float r = float(idx&0xff) / 255.0f;
			float g = float((idx>>8)&0xff) / 255.0f;
			float b = float((idx>>16)&0xff) / 255.0f;

			location = shader.getUniformLocation("material.kd");
			glUniform3f( location, r, g, b );
			CHECK_GL_ERRORS;
		}
		else{
			//-- Set NormMatrix:
			location = shader.getUniformLocation("NormalMatrix");
			mat3 normalMatrix = glm::transpose(glm::inverse(mat3(modelView)));
			glUniformMatrix3fv(location, 1, GL_FALSE, value_ptr(normalMatrix));
			CHECK_GL_ERRORS;


			//-- Set Material values:
			location = shader.getUniformLocation("material.kd");
			vec3 kd = node.material.kd;
			if(is_selected && is_joint_mode){
				kd = glm::vec3( 1.0, 1.0, 0.0 );
			}
			glUniform3fv(location, 1, value_ptr(kd));

			location = shader.getUniformLocation("material.ks");
			vec3 ks = node.material.ks;
			glUniform3fv(location, 1, value_ptr(ks));

			location = shader.getUniformLocation("material.shininess");
			GLfloat s = node.material.shininess;
			glUniform1f(location, s);




			CHECK_GL_ERRORS;
		}
	}
	shader.disable();

}

//----------------------------------------------------------------------------------------
/*
 * Called once per frame, after guiLogic().
 */
void A3::draw() {

	if(zbuffer)glEnable( GL_DEPTH_TEST ); else glDisable( GL_DEPTH_TEST );
	if(backface_cull || frontface_cull){
		glEnable(GL_CULL_FACE);
		if(backface_cull && frontface_cull){
			glCullFace(GL_FRONT_AND_BACK);
		}
		else if(backface_cull) glCullFace(GL_BACK);
		else glCullFace(GL_FRONT);
	}

	renderSceneGraph(*m_rootNode);


	glDisable( GL_DEPTH_TEST );
	renderArcCircle();
}

void A3::renderNode(SceneNode* node){
	if (node->m_nodeType == NodeType::GeometryNode){
		// GEOMETRY NODE
		const GeometryNode * geometryNode = static_cast<const GeometryNode *>(node);
		mat4 W = m_view * m_model_trans * m_model_rot;
		for(auto trans: transformation_stack){
			W = W * trans;
		}

		SceneNode* j = getJoint(node);
		// highlight all nodes with the same joint
		updateShaderUniforms(m_shader, *geometryNode, W, do_picking, (selected.count(j) > 0 && j != nullptr), node->m_nodeId, interaction_mode);

		// Get the BatchInfo corresponding to the GeometryNode's unique MeshId.
		BatchInfo batchInfo = m_batchInfoMap[geometryNode->meshId];

		//-- Now render the mesh:
		m_shader.enable();
		glDrawArrays(GL_TRIANGLES, batchInfo.startIndex, batchInfo.numIndices);
		m_shader.disable();

		transformation_stack.push_back(node->trans);

	}
	else if (node->m_nodeType == NodeType::JointNode){
		// JOINT NODE
		const JointNode * jointNode = static_cast<const JointNode *>(node);
		mat4 W = jointNode->trans;
		// rotate x then y
		W = W * glm::rotate(mat4(1.0f), float(jointNode->cur_y) / 57.2958f, vec3(0, 1.0, 0));
		W = W * glm::rotate(mat4(1.0f), float(jointNode->cur_x) / 57.2958f, vec3(1.0, 0, 0));
		transformation_stack.push_back(W);
	}
	else{
		// NODE NODE
		transformation_stack.push_back(node->trans);

	}

	for(SceneNode* s: node->children){
		renderNode(s);
	}

	transformation_stack.pop_back();
}

//----------------------------------------------------------------------------------------
void A3::renderSceneGraph(SceneNode & root) {

	// Bind the VAO once here, and reuse for all GeometryNode rendering below.
	glBindVertexArray(m_vao_meshData);

	// You'll want to turn this into recursive code that walks over the tree.
	// You can do that by putting a method in SceneNode, overridden in its
	// subclasses, that renders the subtree rooted at every node.  Or you
	// could put a set of mutually recursive functions in this class, which
	// walk down the tree from nodes of different types.

	transformation_stack = vector<mat4>();
	renderNode(&root);

	glBindVertexArray(0);
	CHECK_GL_ERRORS;
}

//----------------------------------------------------------------------------------------
// Draw the trackball circle.
void A3::renderArcCircle() {
	if (!draw_circle) return;
	glBindVertexArray(m_vao_arcCircle);

	m_shader_arcCircle.enable();
		GLint m_location = m_shader_arcCircle.getUniformLocation( "M" );
		float aspect = float(m_framebufferWidth)/float(m_framebufferHeight);
		glm::mat4 M;
		if( aspect > 1.0 ) {
			M = glm::scale( glm::mat4(), glm::vec3( 0.5/aspect, 0.5, 1.0 ) );
		} else {
			M = glm::scale( glm::mat4(), glm::vec3( 0.5, 0.5*aspect, 1.0 ) );
		}
		glUniformMatrix4fv( m_location, 1, GL_FALSE, value_ptr( M ) );
		glDrawArrays( GL_LINE_LOOP, 0, CIRCLE_PTS );
	m_shader_arcCircle.disable();

	glBindVertexArray(0);
	CHECK_GL_ERRORS;
}

//----------------------------------------------------------------------------------------
/*
 * Called once, after program is signaled to terminate.
 */
void A3::cleanup()
{

}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles cursor entering the window area events.
 */
bool A3::cursorEnterWindowEvent (
		int entered
) {
	bool eventHandled(false);

	// Fill in with event handling code...

	return eventHandled;
}


vec3 A3::sphereCoords(vec2 mousePos, const int& width, const int& height, const float& R){
	float x = -(mousePos[0] - float(width)/2.0f)/R;
	float y = (mousePos[1] - float(height)/2.0f)/R;
	float d2 = x * x + y * y;
	// 0.95 to smooth out
	if(d2 > 1.0f){
		// if outside of circle, normalize to circle edge
		float norm = std::sqrt(d2);
		x = x/norm;
		y = y/norm;
		d2 = 1.0f;
	}
	return vec3(x, y, -std::sqrt(1 - d2));
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles mouse cursor movement events.
 */
bool A3::mouseMoveEvent (
		double xPos,
		double yPos
) {
	bool eventHandled(false);

	// Fill in with event handling code...
	if (!ImGui::IsMouseHoveringAnyWindow()) {
		bool mouse_left = ImGui::IsMouseDown(0);
		bool mouse_middle = ImGui::IsMouseDown(2);
		bool mouse_right = ImGui::IsMouseDown(1);
		if(mouse_left || mouse_right || mouse_middle){
			vec2 delta = vec2(0.0f);
			if(mouse_last_valid){
				delta = mouse_last_pos - vec2(xPos, yPos);
			}
			mouse_last_valid = true;
			mouse_last_pos = vec2(xPos, yPos);

			if(interaction_mode == 0){
				// POSITION/ORIENTATION MODE
				if(mouse_left){
					float factor = 0.03f;
					m_model_trans = glm::translate(mat4(1.0f), vec3(-delta[0] * factor, delta[1] * factor, 0)) * m_model_trans;
					
				}
				if(mouse_middle){
					m_model_trans = glm::translate(mat4(1.0f), vec3( 0, 0, -delta[1] * 0.2f)) * m_model_trans;
				}
				if(mouse_right){
					// trackball
					int width, height;
					glfwGetWindowSize(m_window, &width, &height);
					float R = float(std::min(width, height))/4.0f;

					vec3 p1 = sphereCoords(vec2(xPos, yPos) + delta, width, height, R);
					vec3 p2 = sphereCoords(vec2(xPos, yPos), width, height, R);

					vec3 axis = cross(p1, p2);
					if(glm::length(axis) > 0.001f){
						float angle = acos(dot(p1, p2));
						angle = glm::clamp(angle, -0.5f, 0.5f);
						m_model_rot = glm::rotate(mat4(1.0f), angle, axis) * m_model_rot;
					}
				}
			}
			else{
				
				if(mouse_middle){
					set<JointNode*> to_spin;
					float d = delta[1] * 0.5;
					for(SceneNode* node: selected){
						if(node == nullptr) continue;
						JointNode * jointNode = static_cast<JointNode *>(node);
						to_spin.insert(jointNode);
					}
					for(JointNode* jointNode: to_spin){
						jointNode->cur_x = glm::clamp(jointNode->cur_x + d, jointNode->m_joint_x.min, jointNode->m_joint_x.max);
						jointNode->cur_y = glm::clamp(jointNode->cur_y + d, jointNode->m_joint_y.min, jointNode->m_joint_y.max);
					}
				}
				if(mouse_right){
					// HEAD PIVOT
					float d = -delta[0] * 0.5;
					if(selected.count(JointNode::headPivot) && JointNode::headPivot != nullptr){
						JointNode* piv = static_cast<JointNode *>(JointNode::headPivot->parent);
						piv->cur_y = glm::clamp(piv->cur_y + d, piv->m_joint_y.min, piv->m_joint_y.max);
					}
				}
			}
		}
	}

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles mouse button events.
 */
bool A3::mouseButtonInputEvent (
		int button,
		int actions,
		int mods
) {
	bool eventHandled(false);

	// Fill in with event handling code...
	if(actions == GLFW_PRESS){
		// if((button == GLFW_MOUSE_BUTTON_LEFT && !ImGui::IsMouseDown(1) && ImGui::IsMouseDown(2)) || 
		// (button == GLFW_MOUSE_BUTTON_MIDDLE && !ImGui::IsMouseDown(0) && ImGui::IsMouseDown(1)) ||
		// (button == GLFW_MOUSE_BUTTON_RIGHT && !ImGui::IsMouseDown(0) && ImGui::IsMouseDown(2))){
		if(button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_MIDDLE || button == GLFW_MOUSE_BUTTON_RIGHT){
			mouse_last_valid = false;
		}

		if(button == GLFW_MOUSE_BUTTON_LEFT && interaction_mode == 1){
			pick();
		}
	}

	if((button == GLFW_MOUSE_BUTTON_MIDDLE || button == GLFW_MOUSE_BUTTON_RIGHT)  && interaction_mode == 1){
		if(actions == GLFW_RELEASE &&
		((button == GLFW_MOUSE_BUTTON_MIDDLE && !ImGui::IsMouseDown(1)) || (button == GLFW_MOUSE_BUTTON_RIGHT && !ImGui::IsMouseDown(2)))){
			// end
			if(undoStack.size() != 0){
				getJointAngles(undoStack.back(), m_rootNode.get(), true);
			}
		}
		else if(actions == GLFW_PRESS && 
		((button == GLFW_MOUSE_BUTTON_MIDDLE && !ImGui::IsMouseDown(1)) || (button == GLFW_MOUSE_BUTTON_RIGHT && !ImGui::IsMouseDown(2)))){
			// start
			map<JointNode*, Undo> frame = map<JointNode*, Undo>();
			getJointAngles(frame, m_rootNode.get(), false);

			if(undoStack.size() > nextAction){
				undoStack.resize(nextAction);
			}
			undoStack.push_back(frame);
			nextAction ++;
			
		}

	}

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles mouse scroll wheel events.
 */
bool A3::mouseScrollEvent (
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
bool A3::windowResizeEvent (
		int width,
		int height
) {
	bool eventHandled(false);
	initPerspectiveMatrix();
	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles key input events.
 */
bool A3::keyInputEvent (
		int key,
		int action,
		int mods
) {
	bool eventHandled(false);

	if( action == GLFW_PRESS ) {
		if( key == GLFW_KEY_M ) {
			show_gui = !show_gui;
			eventHandled = true;
		}
		if(key == 'Q'){
			glfwSetWindowShouldClose(m_window, GL_TRUE);
		}
		if(key == 'I') reset_position();
		if(key == 'O') reset_orientation();
		if(key == 'S') reset_joints();
		if(key == 'A') reset_all();

		if(key == 'U') undo();
		if(key == 'R') redo();

		if(key == 'C') draw_circle = !draw_circle;
		if(key == 'Z') zbuffer = !zbuffer;
		if(key == 'B') backface_cull = !backface_cull;
		if(key == 'F') frontface_cull = !frontface_cull;

		if(key == 'P') interaction_mode = 0;
		if(key == 'J') interaction_mode = 1;
		eventHandled = true;
	}
	// Fill in with event handling code...

	return eventHandled;
}

// ================================ ADDED FUNCTIONS =========================================
void A3::reset_position(){
	m_model_trans = mat4(1.0);
}
void A3::reset_orientation(){
	m_model_rot = mat4(1.0);
}
void A3::reset_joints_rec(SceneNode* node){
	
	if(node->m_nodeType == NodeType::JointNode){
		JointNode * jointNode = static_cast<JointNode *>(node);
		jointNode->cur_x = jointNode->m_joint_x.init;
		jointNode->cur_y = jointNode->m_joint_y.init;
	}

	for(SceneNode* child: node->children){
		reset_joints_rec(child);
	}
}
void A3::reset_joints(){
	reset_joints_rec(m_rootNode.get());
	undoStack.clear();
	nextAction = 0;
	undoStatusMessage = 0;
}
void A3::reset_all(){
	reset_position();
	reset_orientation();
	reset_joints();
}

void A3::undo(){
	if(nextAction == 0){
		undoStatusMessage = 1;
		return;
	}
	undoStatusMessage = 0;

	
	nextAction -= 1;
	for(auto & p : undoStack[nextAction]){
		auto jointNode = p.first;
		auto undo = p.second;
		jointNode->cur_x = undo.old_x;
		jointNode->cur_y = undo.old_y;
	}
}

void A3::redo(){
	if(nextAction >= undoStack.size()){
		undoStatusMessage = 2;
		return;
	}
	undoStatusMessage = 0;

	for(auto & p : undoStack[nextAction]){
		auto jointNode = p.first;
		auto undo = p.second;
		jointNode->cur_x = undo.new_x;
		jointNode->cur_y = undo.new_y;
	}

	nextAction += 1;
}

void A3::pick(){
	double xpos, ypos;
	glfwGetCursorPos( m_window, &xpos, &ypos );
	do_picking = true;

	uploadCommonSceneUniforms();
	glClearColor(1.0, 1.0, 1.0, 1.0 );
	glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
	glClearColor(0.85, 0.85, 0.85, 1.0);

	draw();

	// I don't know if these are really necessary anymore.
	// glFlush();
	// glFinish();

	// CHECK_GL_ERRORS;

	// Ugly -- FB coordinates might be different than Window coordinates
	// (e.g., on a retina display).  Must compensate.
	xpos *= double(m_framebufferWidth) / double(m_windowWidth);
	// WTF, don't know why I have to measure y relative to the bottom of
	// the window in this case.
	ypos = m_windowHeight - ypos;
	ypos *= double(m_framebufferHeight) / double(m_windowHeight);

	GLubyte buffer[ 4 ] = { 0, 0, 0, 0 };
	// A bit ugly -- don't want to swap the just-drawn false colours
	// to the screen, so read from the back buffer.
	glReadBuffer( GL_BACK );
	// Actually read the pixel at the mouse location.
	glReadPixels( int(xpos), int(ypos), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, buffer );
	CHECK_GL_ERRORS;

	// Reassemble the object ID.
	unsigned int what = buffer[0] + (buffer[1] << 8) + (buffer[2] << 16);
	
	if( what < SceneNode::nodeInstanceCount ) {
		SceneNode* node = getJoint(SceneNode::id_to_node[what]);

		if(selected.count(node)) selected.erase(node);
		else selected.insert(node);
	}

	do_picking = false;

	CHECK_GL_ERRORS;
}

SceneNode* A3::getJoint(SceneNode* node){
	if(node->m_nodeId == m_rootNode->m_nodeId) return nullptr;

	// dont select head pivot joint
	if(node->m_nodeType == NodeType::JointNode && node->m_name != "head pivot"){
		return node;
	}

	return getJoint(node->parent);
}

void A3::getJointAngles(map<JointNode*, Undo>& frame, SceneNode* node, bool is_new){
	if(node->m_nodeType == NodeType::JointNode){
		JointNode * jointNode = static_cast<JointNode *>(node);
		if(is_new){
			frame[jointNode].new_x = jointNode->cur_x;
			frame[jointNode].new_y = jointNode->cur_y;
		}
		// make a new entry
		else frame[jointNode] = Undo{jointNode->cur_x, jointNode->cur_y, 0, 0};
	}

	for(SceneNode* child: node->children){
		getJointAngles(frame, child, is_new);
	}
}