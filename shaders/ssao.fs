
#version 330 core

in vec2 TexCoord;
in vec2 ViewRay;

out vec4 FragColor;

uniform sampler2D gDepthMap;
uniform sampler2D gNormalMap;
uniform sampler2D gNoiseMap;
uniform vec2 gNoiseScale;
uniform float gSampleRad;
uniform mat4 gProj;
uniform int gKernelSize;

const int MAX_KERNEL_SIZE = 64;
uniform vec3 gKernel[MAX_KERNEL_SIZE];

float CalcViewZ(vec2 Coords)
{
    float Depth = texture(gDepthMap, Coords).r;

    return gProj[3][2] /
           (1.0 - 2.0 * Depth - gProj[2][2]);
}

void main()
{
    float depth = texture(gDepthMap, TexCoord).r;

    if (depth >= 0.999999)
    {
        FragColor = vec4(1.0);
        return;
    }

    float ViewZ = CalcViewZ(TexCoord);

    vec3 Pos = vec3(
        ViewRay.x * -ViewZ,
        ViewRay.y * -ViewZ,
        ViewZ
    );

    vec3 normal = normalize(texture(gNormalMap, TexCoord).xyz);
    vec3 randomVec = texture(gNoiseMap, TexCoord * gNoiseScale).xyz;
    vec3 tangent = randomVec - normal * dot(randomVec, normal);
    if (dot(tangent, tangent) < 0.000001)
    {
        vec3 axis = abs(normal.z) < 0.999 ? vec3(0.0, 0.0, 1.0)
                                         : vec3(0.0, 1.0, 0.0);
        tangent = cross(axis, normal);
    }
    tangent = normalize(tangent);
    vec3 bitangent = normalize(cross(normal, tangent));
    mat3 TBN = mat3(tangent, bitangent, normal);

    float AO = 0.0;

    for (int i = 0; i < gKernelSize; i++)
    {
        int kernelIndex = i * MAX_KERNEL_SIZE / gKernelSize;
        vec3 samplePos = Pos + TBN * gKernel[kernelIndex];

        vec4 offset = gProj * vec4(samplePos, 1.0);

        if (offset.w <= 0.0)
            continue;

        offset.xy /= offset.w;
        offset.xy = offset.xy * 0.5 + vec2(0.5);

        if (offset.x < 0.0 || offset.x > 1.0 ||
            offset.y < 0.0 || offset.y > 1.0)
            continue;

        float sampleDepthBuffer = texture(gDepthMap, offset.xy).r;

        if (sampleDepthBuffer >= 0.999999)
            continue;

        float sampleDepth = CalcViewZ(offset.xy);

        if (abs(Pos.z - sampleDepth) < gSampleRad)
        {
            float bias = 0.025;
            if (sampleDepth > samplePos.z + bias)
            {
                AO += 1.0;
            }
        }
    }

    AO = 1.0 - AO / float(gKernelSize);
    AO = clamp(AO, 0.0, 1.0);

    FragColor = vec4(vec3(pow(AO, 2.0)), 1.0);
}
