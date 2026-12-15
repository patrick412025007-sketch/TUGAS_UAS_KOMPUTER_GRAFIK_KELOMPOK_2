#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D uTexture;
uniform vec3 uLightPos;
uniform vec3 uLightColor;
uniform vec3 uViewPos;
uniform bool uLightEnabled;
uniform float uSpecularStrength;
uniform float uShininess;

void main() {
    vec3 texColor = texture(uTexture, TexCoords).rgb;

    // Ambient dasar (tetap terlihat redup di sisi gelap planet)
    float ambientStrength = 0.14;
    vec3 ambient = ambientStrength * texColor;

    if (!uLightEnabled) {
        FragColor = vec4(ambient, 1.0);
        return;
    }

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(uLightPos - FragPos);

    // Diffuse
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * uLightColor * texColor;

    // Specular (Blinn-Phong / Phong)
    vec3 viewDir = normalize(uViewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), uShininess);
    vec3 specular = uSpecularStrength * spec * uLightColor;

    // Attenuation halus berdasarkan jarak dari Matahari
    float distance = length(uLightPos - FragPos);
    float attenuation = 1.0 / (1.0 + 0.007 * distance + 0.0002 * distance * distance);

    vec3 result = ambient + (diffuse + specular) * attenuation;
    FragColor = vec4(result, 1.0);
}