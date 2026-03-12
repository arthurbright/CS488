// Termm--Fall 2020

#include "A1.hpp"
#include "cs488-framework/GlErrorCheck.hpp"

#include <iostream>

#include <sys/types.h>
#include <unistd.h>

#include <imgui/imgui.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace glm;
using namespace std;

static const size_t DIM = 16;
const float PI = 3.14159265f;
const int lon_count = 20; // number of polygons longitudally in avatar
const int lat_count = 20; // number of polygons latitudally
const int sphere_vert_size = 3 * 3 * 2 * lon_count * (lat_count - 2) + 3 * 3 * 1 * lon_count * 2;

//----------------------------------------------------------------------------------------
// Constructor
A1::A1()
	: current_col( 0 ), next_update(glfwGetTime()), maze(DIM)
{
	reset();
}

//----------------------------------------------------------------------------------------
// Destructor
A1::~A1()
{}

void A1::reset(){
	current_col = 0;
	maze.reset();
	height = 1.0f;
	avatar_pos[0] = 0;
	avatar_pos[1] = 0;
	avatar_pos_real[0] = avatar_pos[0];
	avatar_pos_real[1] = avatar_pos[1];
	colour[0] = maze_colour[0] = 0.4f;
	colour[1] = maze_colour[0] = 0.4f;
	colour[2] = maze_colour[0] = 0.6f;
	floor_colour[0] = 0.2f;
	floor_colour[1] = 0.6f;
	floor_colour[2] = 0.2f;
	avatar_colour[0] = 1.0f;
	avatar_colour[1] = 0.2f;
	avatar_colour[2] = 0.2f;

	mouse_prev_x = 0.0f;
	mouse_prev_valid = false;
	cam_rotation = 0.0f;
	momentum = 0.0f;
	zoom = 0.0f;

	face_direction = -PI/2;
	face_direction_real = face_direction;

}

void A1::dig(){
	avatar_pos[0] = -1;
	avatar_pos[1] = -1;
	maze.digMaze();
	// maze.printMaze();
	for(int i = 0; i < DIM; i ++){
		if(maze.getValue(0, i) == 0){
			avatar_pos[0] = i;
			avatar_pos[1] = 0;
			break;
		}
	}
	avatar_pos_real[0] = avatar_pos[0];
	avatar_pos_real[1] = avatar_pos[1];
}

//----------------------------------------------------------------------------------------
/*
 * Called once, at program start.
 */
void A1::init()
{
	// Initialize random number generator
	int rseed=getpid();
	srandom(rseed);
	// Print random number seed in case we want to rerun with
	// same random numbers
	cout << "Random number seed = " << rseed << endl;
	
	// Set the background colour.
	glClearColor( 0.3, 0.5, 0.7, 1.0 );

	// Build the shader
	m_shader.generateProgramObject();
	m_shader.attachVertexShader(
		getAssetFilePath( "VertexShader.vs" ).c_str() );
	m_shader.attachFragmentShader(
		getAssetFilePath( "FragmentShader.fs" ).c_str() );
	m_shader.link();

	// Set up the uniforms
	P_uni = m_shader.getUniformLocation( "P" );
	V_uni = m_shader.getUniformLocation( "V" );
	M_uni = m_shader.getUniformLocation( "M" );
	col_uni = m_shader.getUniformLocation( "colour" );

	initGrid();
	initFloor();
	initCube();
	initSphere();

	// Set up initial view and projection matrices (need to do this here,
	// since it depends on the GLFW window being set up correctly).
	view = glm::lookAt( 
		glm::vec3( 0.0f, 2.*float(DIM)*2.0*M_SQRT1_2, float(DIM)*2.0*M_SQRT1_2 ),
		glm::vec3( 0.0f, 0.0f, 0.0f ),
		glm::vec3( 0.0f, 1.0f, 0.0f ) );

	proj = glm::perspective( 
		glm::radians( 30.0f ),
		float( m_framebufferWidth ) / float( m_framebufferHeight ),
		1.0f, 1000.0f );
}

void A1::initGrid()
{
	size_t sz = 3 * 2 * 2 * (DIM+3);

	float *verts = new float[ sz ];
	size_t ct = 0;
	for( int idx = 0; idx < DIM+3; ++idx ) {
		verts[ ct ] = -1;
		verts[ ct+1 ] = 0;
		verts[ ct+2 ] = idx-1;
		verts[ ct+3 ] = DIM+1;
		verts[ ct+4 ] = 0;
		verts[ ct+5 ] = idx-1;
		ct += 6;

		verts[ ct ] = idx-1;
		verts[ ct+1 ] = 0;
		verts[ ct+2 ] = -1;
		verts[ ct+3 ] = idx-1;
		verts[ ct+4 ] = 0;
		verts[ ct+5 ] = DIM+1;
		ct += 6;
	}

	// add norms
	float verts_with_norm[sz * 2];
	for(int i = 0; i < sz; i += 3){
		verts_with_norm[2 * i] = verts[i];
		verts_with_norm[2 * i + 1] = verts[i + 1];
		verts_with_norm[2 * i + 2] = verts[i + 2];
		verts_with_norm[2 * i + 3] = 0.0f;
		verts_with_norm[2 * i + 4] = 1.0f;
		verts_with_norm[2 * i + 5] = 0.0f;

	}

	// Create the vertex array to record buffer assignments.
	glGenVertexArrays( 1, &m_grid_vao );
	glBindVertexArray( m_grid_vao );

	// Create the cube vertex buffer
	glGenBuffers( 1, &m_grid_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, m_grid_vbo );
	glBufferData( GL_ARRAY_BUFFER, 2 * sz*sizeof(float),
		verts_with_norm, GL_STATIC_DRAW );

	// Specify the means of extracting the position values properly.
	GLint posAttrib = m_shader.getAttribLocation( "position" );
	glEnableVertexAttribArray( posAttrib );
	glVertexAttribPointer( posAttrib, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr );

	// NORMALS
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float))); 
	glEnableVertexAttribArray(1);

	// Reset state to prevent rogue code from messing with *my* 
	// stuff!
	glBindVertexArray( 0 );
	glBindBuffer( GL_ARRAY_BUFFER, 0 );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, 0 );

	// OpenGL has the buffer now, there's no need for us to keep a copy.
	delete [] verts;

	CHECK_GL_ERRORS;
}

void A1::initFloor()
{
	size_t sz = 6 * 3 * 2;
	float h = -0.01f;
	float verts_with_norm[] = {
		0.0f, h, 0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, h, DIM, 0.0f, 1.0f, 0.0f,
		DIM, h, DIM, 0.0f, 1.0f, 0.0f,
		0.0f, h, 0.0f, 0.0f, 1.0f, 0.0f,
		DIM, h, DIM, 0.0f, 1.0f, 0.0f,
		DIM, h, 0.0f, 0.0f, 1.0f, 0.0f,
	};

	// Create the vertex array to record buffer assignments.
	glGenVertexArrays( 1, &m_floor_vao );
	glBindVertexArray( m_floor_vao );

	// Create the cube vertex buffer
	glGenBuffers( 1, &m_floor_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, m_floor_vbo );
	glBufferData( GL_ARRAY_BUFFER, sz*sizeof(float),
		verts_with_norm, GL_STATIC_DRAW );

	// Specify the means of extracting the position values properly.
	GLint posAttrib = m_shader.getAttribLocation( "position" );
	glEnableVertexAttribArray( posAttrib );
	glVertexAttribPointer( posAttrib, 3, GL_FLOAT, GL_FALSE, 6 * (sizeof(float)), nullptr );
	glEnableVertexAttribArray( 1 );
	glVertexAttribPointer( 1, 3, GL_FLOAT, GL_FALSE, 6 * (sizeof(float)),  (void*)(3 * sizeof(float)) );

	// Reset state to prevent rogue code from messing with *my* 
	// stuff!
	glBindVertexArray( 0 );
	glBindBuffer( GL_ARRAY_BUFFER, 0 );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, 0 );

	CHECK_GL_ERRORS;
}

void A1::initCube(){

	// procedural cube vertex generation (DOES NOT INCLUDE NORMALS)

	// int size = 6 * 2 * 3 * 3;
	// float *verts = new float[ size ];
	// int cnt = 0;
	// double sign = 1;
	
	// float face_verts[] = {
	// 	0.5f, 0.5f,
	// 	-0.5f, 0.5f,
	// 	-0.5f, -0.5f,
	// 	0.5f, 0.5f,
	// 	-0.5f, -0.5f,
	// 	0.5f, -0.5f,
	// };

	// // rotate face verts 6 times
	// int ind = 0;
	// for(int dim = 0; dim < 3; dim ++){
	// 	for(int sign = -1; sign <= 1; sign += 2){

	// 		for(int pt = 0; pt < 6; pt ++){
	// 			int cnt = 0;
	// 			for(int i = 0; i < 3; i ++){
	// 				if(dim == i){
	// 					verts[ind++] = 0.5f * sign;
	// 				}
	// 				else{
	// 					verts[ind++] = face_verts[pt * 2 + cnt];
	// 					cnt ++;
	// 				}
	// 			}
	// 		}
	// 	}
	// }

	/// vertices with normals, from learnOpenGL.com
	float vertices[] = {
		-0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
		0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f, 
		0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f, 
		0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f, 
		-0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f, 
		-0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f, 

		-0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
		0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
		0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
		0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
		-0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
		-0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,

		-0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
		-0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
		-0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
		-0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
		-0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
		-0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,

		0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
		0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
		0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
		0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
		0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
		0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,

		-0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
		0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
		0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
		0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
		-0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
		-0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,

		-0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
		0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
		0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
		0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
		-0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
		-0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f
	};

	int size = 6 * 6 * 6;

	// Create the vertex array to record buffer assignments.
	glGenVertexArrays( 1, &m_cube_vao );
	glBindVertexArray( m_cube_vao );

	// Create the cube vertex buffer
	GLuint vbo;
	glGenBuffers( 1, &m_cube_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, m_cube_vbo );
	glBufferData( GL_ARRAY_BUFFER, size*sizeof(float),
		vertices, GL_STATIC_DRAW );

	// Specify the means of extracting the position values properly.
	GLint posAttrib = m_shader.getAttribLocation( "position" );
	glEnableVertexAttribArray( posAttrib );
	glVertexAttribPointer( posAttrib, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr );

	// NORMAL
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float))); 
	glEnableVertexAttribArray(1);


	// Reset state to prevent rogue code from messing with *my* 
	// stuff!
	glBindVertexArray( 0 );
	glBindBuffer( GL_ARRAY_BUFFER, 0 );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, 0 );

	CHECK_GL_ERRORS;
}

static vec3 sphereToXYZ(float theta, float phi){
	return vec3(
		sin(theta) * sin(phi) * 0.5f,
		cos(theta) * 0.5f,
		sin(theta) * cos(phi) * 0.5f
	);
}

// UV sphere
void A1::initSphere(){
	int size = sphere_vert_size;
	float *verts = new float[ size ];
	int cnt = 0;
	
	for(int lat = 0; lat < lat_count; lat ++){
		for(int lon = 0; lon < lon_count; lon ++){
			vec3 p1 = sphereToXYZ(PI/lat_count * (lat), (PI * 2.0f)/lon_count * (lon));
			vec3 p2 = sphereToXYZ(PI/lat_count * (lat + 1), (PI * 2.0f)/lon_count * (lon));
			vec3 p3 = sphereToXYZ(PI/lat_count * (lat + 1), (PI * 2.0f)/lon_count * (lon + 1));
			vec3 p4 = sphereToXYZ(PI/lat_count * (lat), (PI * 2.0f)/lon_count * (lon + 1));

			// add both triangles p1 p2 p3, p1 p3 p4, except at caps (only add one triangle)
			vec3 tri1[] = {p1, p2, p3};
			vec3 tri2[] = {p1, p3, p4};
			
			for(int i = 0; i < 3; i ++){
				for(int j = 0; j < 3; j ++){
					verts[cnt++] = tri1[i][j];
				}
			}

			if(0 < lat && lat < lat_count - 1){
				for(int i = 0; i < 3; i ++){
					for(int j = 0; j < 3; j ++){
						verts[cnt++] = tri2[i][j];
					}
				}
			}
		}
	}

	float verts_with_norm[size * 2];
	for(int i = 0; i < size; i += 3){
		verts_with_norm[2 * i] = verts[i];
		verts_with_norm[2 * i + 1] = verts[i + 1];
		verts_with_norm[2 * i + 2] = verts[i + 2];
	}
	//calculate norms
	for(int i = 0; i < size; i += 9){
		vec3 p1 = vec3(verts[i], verts[i + 1], verts[i + 2]);
		vec3 p2 = vec3(verts[i + 3], verts[i + 4], verts[i + 5]);
		vec3 p3 = vec3(verts[i + 6], verts[i + 7], verts[i + 8]);

		vec3 e1 = p2 - p1;
		vec3 e2 = p3 - p1;

		vec3 norm = normalize(cross(e1, e2));

		for(int j = 0; j < 3; j ++){
			verts_with_norm[2 * i + 6 * j + 3] = norm[0];
			verts_with_norm[2 * i + 6 * j + 4] = norm[1];
			verts_with_norm[2 * i + 6 * j + 5] = norm[2];
		}
	}

	// Create the vertex array to record buffer assignments.
	glGenVertexArrays( 1, &m_sphere_vao );
	glBindVertexArray( m_sphere_vao );

	// Create the cube vertex buffer
	GLuint vbo;
	glGenBuffers( 1, &m_sphere_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, m_sphere_vbo );
	glBufferData( GL_ARRAY_BUFFER, 2 * size*sizeof(float),
		verts_with_norm, GL_STATIC_DRAW );

	// Specify the means of extracting the position values properly.
	GLint posAttrib = m_shader.getAttribLocation( "position" );
	glEnableVertexAttribArray( posAttrib );
	glVertexAttribPointer( posAttrib, 3, GL_FLOAT, GL_FALSE, 6 * (sizeof(float)), nullptr );
	glEnableVertexAttribArray( 1 );
	glVertexAttribPointer( 1, 3, GL_FLOAT, GL_FALSE, 6 * (sizeof(float)), (void*)(3 * sizeof(float)) );

	// Reset state to prevent rogue code from messing with *my* 
	// stuff!
	glBindVertexArray( 0 );
	glBindBuffer( GL_ARRAY_BUFFER, 0 );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, 0 );

	// OpenGL has the buffer now, there's no need for us to keep a copy.
	delete [] verts;

	CHECK_GL_ERRORS;
}

void A1::moveAvatar(int dx, int dz){
	int new_x = avatar_pos[0] + dx;
	int new_z = avatar_pos[1] + dz;

	int dim = (int) DIM;
	
	//if off grid
	if(new_x < -1 || new_x >= dim + 1 || new_z < -1 || new_z >= dim + 1){
		// do not move
	}
	//if in wall
	else if(!(new_x < 0 || new_x >= dim || new_z < 0 || new_z >= dim) && maze.getValue(new_z, new_x) == 1){
		// if shift is held, kill wall
		if(glfwGetKey(m_window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(m_window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS){
			avatar_pos[0] = new_x;
			avatar_pos[1] = new_z;
			maze.setValue(new_z, new_x, 0);
		}
	} 
	else{
		avatar_pos[0] = new_x;
		avatar_pos[1] = new_z;
	}
}

//----------------------------------------------------------------------------------------
/*
 * Called once per frame, before guiLogic().
 */
void A1::appLogic()
{
	// Place per frame, application logic here ...
	height = glm::clamp(height, 0.1f, 10.0f);
	zoom = glm::clamp(zoom, -2.0f, 2.0f);


	const float update_s = 1.0f/60.0f;
	const float lerp = 0.25f;
	if(glfwGetTime() > next_update + update_s){
		// spin momentum
		if(!ImGui::IsMouseDown(0) || ImGui::IsMouseHoveringAnyWindow()){
			cam_rotation += momentum;
		}
		next_update += update_s;

		// lerp avatar position
		for(int i = 0; i < 2; i ++) {
			avatar_pos_real[i] = lerp * avatar_pos[i] + (1.0f - lerp) * avatar_pos_real[i];	
		}

		//lerp avatar face direction
		// face_direction in [-pi, pi]
		face_direction_real -=  round(face_direction_real / (2.0f * PI)) * (2.0f * PI);
		if(abs(face_direction_real - 2.0f * PI - face_direction) < abs(face_direction_real - face_direction)){
			face_direction_real -= 2.0f * PI;
		}
		if(abs(face_direction_real + 2.0f * PI - face_direction) < abs(face_direction_real - face_direction)){
			face_direction_real += 2.0f * PI;
		}
		face_direction_real = lerp * face_direction + (1.0f - lerp) * face_direction_real;
	}

}

//----------------------------------------------------------------------------------------
/*
 * Called once per frame, after appLogic(), but before the draw() method.
 */
void A1::guiLogic()
{
	// We already know there's only going to be one window, so for 
	// simplicity we'll store button states in static local variables.
	// If there was ever a possibility of having multiple instances of
	// A1 running simultaneously, this would break; you'd want to make
	// this into instance fields of A1.
	static bool showTestWindow(false);
	static bool showDebugWindow(true);

	ImGuiWindowFlags windowFlags(ImGuiWindowFlags_AlwaysAutoResize);
	float opacity(0.5f);

	ImGui::Begin("Debug Window", &showDebugWindow, ImVec2(100,100), opacity, windowFlags);
		if( ImGui::Button( "Quit Application" ) ) {
			glfwSetWindowShouldClose(m_window, GL_TRUE);
		}
		if( ImGui::Button( "Dig" ) ) {
			dig();
		}
		if( ImGui::Button( "Reset" ) ) {
			reset();
		}

		// Eventually you'll create multiple colour widgets with
		// radio buttons.  If you use PushID/PopID to give them all
		// unique IDs, then ImGui will be able to keep them separate.
		// This is unnecessary with a single colour selector and
		// radio button, but I'm leaving it in as an example.

		// Prefixing a widget name with "##" keeps it from being
		// displayed.

		ImGui::PushID( 0 );
		ImGui::ColorEdit3( "##Colour", colour );
		// ImGui::SameLine();
		if( ImGui::RadioButton( "Maze Colour", &current_col, 0 ) ) {
			current_col = 0;
			for(int i = 0; i < 3; i ++) colour[i] = maze_colour[i];
		}
		if( ImGui::RadioButton( "Floor Colour", &current_col, 1 ) ) {
			current_col = 1;
			for(int i = 0; i < 3; i ++) colour[i] = floor_colour[i];
		}
		if( ImGui::RadioButton( "Avatar Colour", &current_col, 2 ) ) {
			current_col = 2;
			for(int i = 0; i < 3; i ++) colour[i] = avatar_colour[i];
		}
		ImGui::PopID();

/*
		// For convenience, you can uncomment this to show ImGui's massive
		// demonstration window right in your application.  Very handy for
		// browsing around to get the widget you want.  Then look in 
		// shared/imgui/imgui_demo.cpp to see how it's done.
		if( ImGui::Button( "Test Window" ) ) {
			showTestWindow = !showTestWindow;
		}
*/

		ImGui::Text( "Framerate: %.1f FPS", ImGui::GetIO().Framerate );

	ImGui::End();

	if( showTestWindow ) {
		ImGui::ShowTestWindow( &showTestWindow );
	}

    float* colour_to_change;
	if(current_col == 0) colour_to_change = maze_colour;
	else if(current_col == 1) colour_to_change = floor_colour;
	else colour_to_change = avatar_colour;

	for(int i = 0; i < 3; i ++){
		colour_to_change[i] = colour[i];
	}
	
}

//----------------------------------------------------------------------------------------
/*
 * Called once per frame, after guiLogic().
 */
void A1::draw()
{
	// Create a global transformation for the model (centre it).
	mat4 W;
	// rotate
	glm::vec3 rotationAxis = glm::vec3(0.0f, 1.0f, 0.0f); // Y-axis
	W = glm::rotate(W, glm::radians(cam_rotation), rotationAxis);
	// scale (zoom)
	W = glm::scale(W, vec3(exp(zoom)));


	W = glm::translate( W, vec3( -float(DIM)/2.0f, 0, -float(DIM)/2.0f ) );

	m_shader.enable();
		glEnable( GL_DEPTH_TEST );

		glUniformMatrix4fv( P_uni, 1, GL_FALSE, value_ptr( proj ) );
		glUniformMatrix4fv( V_uni, 1, GL_FALSE, value_ptr( view ) );
		glUniformMatrix4fv( M_uni, 1, GL_FALSE, value_ptr( W ) );

		// Draw maze
		for(int i = 0; i < DIM; i ++){
			for(int j = 0; j < DIM; j ++){
				if(maze.getValue(j, i) == 1){
					mat4 W2 = W;
					W2 = glm::translate( W2, vec3(0.5f + i, height/2.0f, 0.5f + j));
					W2 = glm::scale(W2, vec3(1.0f, height, 1.0f));
					glUniformMatrix4fv( M_uni, 1, GL_FALSE, value_ptr( W2 ) );

					glBindVertexArray(m_cube_vao);
					glUniform3f( col_uni, maze_colour[0], maze_colour[1], maze_colour[2]);
					glDrawArrays(GL_TRIANGLES, 0, 6 * 2 * 3 * 3 * 2);
				}
			}
		}

		// Draw avatar
		mat4 W2 = W;
		W2 = glm::translate( W2, vec3(0.5f + avatar_pos_real[0], 0.5f, 0.5f + avatar_pos_real[1]));
		glUniformMatrix4fv( M_uni, 1, GL_FALSE, value_ptr( W2 ) );

		glBindVertexArray(m_sphere_vao);
		glUniform3f( col_uni, avatar_colour[0], avatar_colour[1], avatar_colour[2]);
		glDrawArrays(GL_TRIANGLES, 0, sphere_vert_size * 2);

			// Draw eyes
			const float eye_angle = PI/6.0f;
			for(int side = -1; side <= 1; side += 2){
				mat4 W3 = W;
				W3 = glm::translate( W3, vec3(0.5f + avatar_pos_real[0], 0.7f, 0.5f + avatar_pos_real[1]));
				W3 = glm::scale(W3, vec3(0.35f));
				float angle = face_direction_real + side * eye_angle;
				W3 = glm::translate(W3, vec3(cos(angle), 0.0f, 0.0f - sin(angle)));
				glUniformMatrix4fv( M_uni, 1, GL_FALSE, value_ptr( W3 ) );

				glBindVertexArray(m_sphere_vao);
				glUniform3f( col_uni, 1, 1, 1);
				glDrawArrays(GL_TRIANGLES, 0, sphere_vert_size * 2);
			}


		// Draw grid
		glUniformMatrix4fv( M_uni, 1, GL_FALSE, value_ptr( W ) );
		glBindVertexArray( m_grid_vao );
		glUniform3f( col_uni, 1, 1, 1);
		glDrawArrays( GL_LINES, 0, (3+DIM)*4 * 2 );

		// Draw floor
		glBindVertexArray(m_floor_vao);
		glUniform3f( col_uni, floor_colour[0], floor_colour[1], floor_colour[2]);
		glDrawArrays( GL_TRIANGLES, 0, 6 * 3 * 2);

	m_shader.disable();

	// Restore defaults
	glBindVertexArray( 0 );

	CHECK_GL_ERRORS;
}

//----------------------------------------------------------------------------------------
/*
 * Called once, after program is signaled to terminate.
 */
void A1::cleanup()
{}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles cursor entering the window area events.
 */
bool A1::cursorEnterWindowEvent (
		int entered
) {
	bool eventHandled(false);

	// Fill in with event handling code...

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles mouse cursor movement events.
 */
bool A1::mouseMoveEvent(double xPos, double yPos) 
{
	bool eventHandled(false);

	if (!ImGui::IsMouseHoveringAnyWindow()) {
		// Put some code here to handle rotations.  Probably need to
		// check whether we're *dragging*, not just moving the mouse.
		// Probably need some instance variables to track the current
		// rotation amount, and maybe the previous X position (so 
		// that you can rotate relative to the *change* in X.

		if(ImGui::IsMouseDown(0)){
			if(mouse_prev_valid){
				cam_rotation += (xPos - mouse_prev_x) * 0.2f;
			}
			mouse_prev_valid = true;
			momentum = (xPos - mouse_prev_x) * 0.2f;
			mouse_prev_x = xPos;

		}
	}

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles mouse button events.
 */
bool A1::mouseButtonInputEvent(int button, int action, int mods) {
	bool eventHandled(false);

	if (!ImGui::IsMouseHoveringAnyWindow()) {
		// The user clicked in the window.  If it's the left
		// mouse button, initiate a rotation.
		if(button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS){
			mouse_prev_valid = false;
			momentum = 0.0f;
		}
		else if(button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE){

		}
	}

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles mouse scroll wheel events.
 */
bool A1::mouseScrollEvent(double xOffSet, double yOffSet) {
	bool eventHandled(false);

	// Zoom in or out.
	zoom += yOffSet * 0.2f;

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles window resize events.
 */
bool A1::windowResizeEvent(int width, int height) {
	bool eventHandled(false);

	// Fill in with event handling code...

	return eventHandled;
}

//----------------------------------------------------------------------------------------
/*
 * Event handler.  Handles key input events.
 */
bool A1::keyInputEvent(int key, int action, int mods) {
	bool eventHandled(false);

	// Fill in with event handling code...
	if( action == GLFW_PRESS ) {
		// Respond to some key events.
		if (key == 'Q'){
			glfwSetWindowShouldClose(m_window, GL_TRUE);
		}
		else if (key == 'R'){
			reset();
		}
		else if (key == 'D'){
			dig();
		}
		else if(key == GLFW_KEY_SPACE) {
			height += 1.0;
		}
		else if(key == GLFW_KEY_BACKSPACE){
			height -= 1.0;
		}
		else if(key == GLFW_KEY_UP){
			moveAvatar(0, -1);
			face_direction = PI/2.0f;
		}
		else if(key == GLFW_KEY_DOWN){
			moveAvatar(0, 1);
			face_direction = -PI/2.0f;
		}
		else if(key == GLFW_KEY_LEFT){
			moveAvatar(-1, 0);
			face_direction = PI;
		}
		else if(key == GLFW_KEY_RIGHT){
			moveAvatar(1, 0);
			face_direction = 0.0f;
		}
	}

	return eventHandled;
}
