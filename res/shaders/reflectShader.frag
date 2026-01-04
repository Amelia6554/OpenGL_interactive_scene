#version 460 core
out vec4 FragColor;

in vec3 Normal;
in vec3 Position;

uniform vec3 viewPos;
uniform samplerCube skybox;

void main() {
    vec3 I = normalize(Position - viewPos);
    vec3 R = reflect(I, normalize(Normal));

    vec3 reflectColor = texture(skybox, R).rgb;

    // Mieszamy odbicie z ciemnym szarym, żeby wyglądało jak stal/chrom
    // zamiast idealnego lustra
    vec3 metalColor = vec3(0.2, 0.2, 0.2);

    FragColor = vec4(mix(reflectColor, metalColor, 0.2), 1.0);
}