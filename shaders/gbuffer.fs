#version 330 core
layout(location = 0) out vec4 gNormal;
layout(location = 1) out vec4 gAlbedo;

in vec3 Normal;

uniform vec3 u_objectColor;

void main()
{
    gNormal = vec4(normalize(Normal), 1.0);
    gAlbedo = vec4(u_objectColor, 1.0);
}
