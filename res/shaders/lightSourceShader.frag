#version 460 core

out vec4 FragColor;

// Ta zmienna pozwola zmieniać kolor z poziomu C++
uniform vec3 lightColor;

void main()
{
    FragColor = vec4(lightColor, 1.0);
}