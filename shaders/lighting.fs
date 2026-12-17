#version 330 core
out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D gAlbedo;
uniform sampler2D gNormal;
uniform sampler2D gDepth;
uniform sampler2D ssao;
uniform mat4 invProjection;
uniform mat4 invView;
uniform vec3 viewPos;
uniform float ambientStrength;
uniform vec3 dirLightDir;
uniform vec3 dirLightColor;
uniform float dirLightIntensity;
uniform vec3 spotLightPos;
uniform vec3 spotLightDir;
uniform float spotLightCutOff;
uniform float spotLightOuterCutOff;
uniform vec3 spotLightColor;
uniform float spotLightIntensity;
uniform float spotLightQuadratic;

vec3 reconstructWorldPosition(vec2 texCoords, float depth)
{
    vec4 clipPosition = vec4(texCoords * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 viewPosition = invProjection * clipPosition;
    viewPosition /= viewPosition.w;
    return (invView * viewPosition).xyz;
}

vec3 phongContribution(vec3 normal, vec3 viewDirection, vec3 lightDirection,
                       vec3 lightColor, float intensity, vec3 albedo)
{
    float diffuse = max(dot(normal, lightDirection), 0.0);
    vec3 reflected = reflect(-lightDirection, normal);
    float specular = pow(max(dot(viewDirection, reflected), 0.0), 32.0);
    return intensity * lightColor * (albedo * diffuse + vec3(0.25) * specular);
}

void main()
{
    float depth = texture(gDepth, TexCoords).r;
    if (depth >= 1.0) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    vec3 position = reconstructWorldPosition(TexCoords, depth);
    vec3 albedo = texture(gAlbedo, TexCoords).rgb;
    vec3 normalView = normalize(texture(gNormal, TexCoords).xyz);
    vec3 normal = normalize(mat3(invView) * normalView);
    vec3 viewDirection = normalize(viewPos - position);
    float ambientOcclusion = texture(ssao, TexCoords).r;

    vec3 result = ambientStrength * ambientOcclusion * albedo;

    vec3 directionalDirection = normalize(-dirLightDir);
    result += phongContribution(normal, viewDirection, directionalDirection,
                                dirLightColor, dirLightIntensity, albedo);

    vec3 toSpot = spotLightPos - position;
    float distanceToSpot = length(toSpot);
    vec3 spotDirection = toSpot / max(distanceToSpot, 0.0001);
    float theta = dot(-spotDirection, normalize(spotLightDir));
    float cone = clamp((theta - spotLightOuterCutOff) /
                       max(spotLightCutOff - spotLightOuterCutOff, 0.0001), 0.0, 1.0);
    float attenuation = 1.0 /
                       (1.0 + 0.09 * distanceToSpot +
                        spotLightQuadratic * distanceToSpot * distanceToSpot);
    result += phongContribution(normal, viewDirection, spotDirection, spotLightColor,
                                spotLightIntensity * cone * attenuation, albedo);

    result = max(result, vec3(0.0));
    result = pow(result / (result + vec3(1.0)), vec3(1.0 / 2.2));
    FragColor = vec4(result, 1.0);
}
