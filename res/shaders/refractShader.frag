#version 460 core
out vec4 FragColor;

in vec3 Normal;
in vec3 Position;

uniform vec3 viewPos;
uniform samplerCube skybox;

uniform vec3 iorValues;

void main()
{
    // Definiujemy trzy różne współczynniki IoR dla kanałów R, G i B
    vec3 ior = vec3(1.0 / iorValues.r, 1.0 / iorValues.g, 1.0 / iorValues.b);

    vec3 I = normalize(Position - viewPos);
    vec3 N = normalize(Normal);

    // Obliczamy trzy oddzielne wektory refrakcji
    vec3 R_red   = refract(I, N, ior.r);
    vec3 R_green = refract(I, N, ior.g);
    vec3 R_blue  = refract(I, N, ior.b);

    // Próbkujemy kolory z cubemapy dla każdego kierunku oddzielnie
    float r = texture(skybox, R_red).r;
    float g = texture(skybox, R_green).g;
    float b = texture(skybox, R_blue).b;

    // Łączymy komponenty w ostateczny kolor
    FragColor = vec4(r, g, b, 1.0);
}