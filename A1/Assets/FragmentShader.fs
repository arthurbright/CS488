#version 330

uniform vec3 colour;

out vec4 fragColor;

in vec3 Normal;

// uniform vec3 lightDir;

void main() {
    float ambient = 0.1;
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(vec3(0.5, 3.0, 1.1));
    float diff = max(dot(norm, lightDir), 0.0);

    fragColor = vec4((ambient + diff) * colour, 1);
    
}
