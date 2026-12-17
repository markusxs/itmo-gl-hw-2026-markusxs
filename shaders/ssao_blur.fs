#version 330 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D gColorMap;
uniform int gBlurRadius;

void main()
{
    vec2 TexelSize = 1.0 / vec2(textureSize(gColorMap, 0));
    float AO = 0.0;
    float cnt = 0.0;
    for (int x = -gBlurRadius; x <= gBlurRadius; x++) {
        for (int y = -gBlurRadius; y <= gBlurRadius; y++) {
            AO += texture(gColorMap, TexCoords + vec2(x, y) * TexelSize).r;
            cnt += 1.0;
        }
    }
    FragColor = vec4(AO / cnt);
}