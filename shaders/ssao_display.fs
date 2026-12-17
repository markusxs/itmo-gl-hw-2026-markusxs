#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D ssaoBuffer;
uniform sampler2D gDepth;

void main()
{
    if (texture(gDepth, TexCoords).r >= 1.0) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    float value = texture(ssaoBuffer, TexCoords).r;
    FragColor = vec4(vec3(0.2 + 0.8 * value), 1.0);
}
