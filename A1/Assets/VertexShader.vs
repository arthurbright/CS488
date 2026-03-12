#version 330

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 P;
uniform mat4 V;
uniform mat4 M;
in vec3 position;
out vec3 Normal;

void main() {
	gl_Position = P * V * M * vec4(position, 1.0);
	Normal = mat3(transpose(inverse(M))) * aNormal;
}
