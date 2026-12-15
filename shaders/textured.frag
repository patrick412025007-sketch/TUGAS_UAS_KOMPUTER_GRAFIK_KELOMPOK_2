#version 330 core
out vec4 FragColor;

in vec2 TexCoords;
in vec3 Normal;

uniform sampler2D uTexture;

void main() {
    FragColor = texture(uTexture, TexCoords);
}
