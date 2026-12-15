#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D uTexture;
uniform vec3 uTint;

void main() {
    vec3 texColor = texture(uTexture, TexCoords).rgb;
    FragColor = vec4(texColor * uTint, 1.0);
}