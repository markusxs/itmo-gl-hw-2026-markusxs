#version 330 core
layout(location = 0) in vec3 aNormal;
layout(location = 1) in vec3 aPosition;

out vec3 Normal;

uniform mat4 trs;
uniform mat4 view;
uniform mat4 projection;
uniform float u_morphFactor;
uniform int u_isMorphingObject;

vec3 cubeToSphere(vec3 position)
{
    float x2 = position.x * position.x;
    float y2 = position.y * position.y;
    float z2 = position.z * position.z;
    return vec3(
        position.x * sqrt(1.0 - y2 / 2.0 - z2 / 2.0 + y2 * z2 / 3.0),
        position.y * sqrt(1.0 - x2 / 2.0 - z2 / 2.0 + x2 * z2 / 3.0),
        position.z * sqrt(1.0 - x2 / 2.0 - y2 / 2.0 + x2 * y2 / 3.0));
}

void main()
{
    vec3 position = aPosition;
    vec3 localNormal = aNormal;
    if (u_isMorphingObject == 1) {
        vec3 spherePosition = cubeToSphere(aPosition);
        position = mix(aPosition, spherePosition, u_morphFactor);
        localNormal = normalize(mix(aNormal, normalize(spherePosition), u_morphFactor));
    }

    mat4 modelView = view * trs;
    Normal = normalize(transpose(inverse(mat3(modelView))) * localNormal);
    gl_Position = projection * modelView * vec4(position, 1.0);
}
