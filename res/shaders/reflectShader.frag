#version 460 core
out vec4 FragColor;

in vec3 Normal;
in vec3 Position;

uniform vec3 viewPos;
uniform samplerCube skybox; // To jest Twoja tekstura cubemapy

void main() {
    vec3 I = normalize(Position - viewPos);     // Wektor od kamery do obiektu
    vec3 R = reflect(I, normalize(Normal));      // Wektor odbicia
    FragColor = vec4(texture(skybox, R).rgb, 1.0); // Próbkowanie cubemapy
}