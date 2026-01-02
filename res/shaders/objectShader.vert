#version 460 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

// Macierz mat4 zajmuje 4 lokacje atrybutów (3, 4, 5, 6)
layout (location = 3) in mat4 aInstanceMatrix;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 view;
uniform mat4 projection;

// Przełącznik
uniform bool isInstanced;

// Zwykła macierz
uniform mat4 model;

uniform bool isTrack;        // Czy to mesh gąsienicy?
uniform float trackUVOffset; // Offset UV dla animacji

void main()
{
    // Krok 1: Wybieramy odpowiednią macierz modelu
    mat4 currentModel;
    if (isInstanced)
    { // Rysujemy domek -> bierzemy macierz z listy (attribute)
        currentModel = aInstanceMatrix;
    }
    else
    {
        // Rysujemy podłogę -> bierzemy macierz pojedynczą (uniform)
        currentModel = model;
    }

    // Krok 2: Standardowe obliczenia (używając wybranej macierzy)
    FragPos = vec3(currentModel * vec4(aPos, 1.0));

    // Obliczanie normalnej
    Normal = mat3(transpose(inverse(currentModel))) * aNormal;

    // ANIMACJA UV DLA GĄSIENIC
    if (isTrack) {
        TexCoords = vec2(aTexCoords.x, aTexCoords.y + trackUVOffset);
    } else {
        TexCoords = aTexCoords;
    }

    gl_Position = projection * view * currentModel * vec4(aPos, 1.0);
}