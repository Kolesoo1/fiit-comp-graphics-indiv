
#version 330 core

in vec2 texCoord;
in vec3 worldPosition;
in vec3 worldNormal;

uniform sampler2D uTexture;
uniform sampler2D uNormalMap;

uniform bool hasTexture;
uniform bool hasNormalMap;

uniform vec3 diffuse;
uniform vec3 emission;
uniform float opacity;

uniform bool spotlightEnabled;
uniform vec3 spotlightPosition;
uniform vec3 spotlightDirection;
uniform vec3 spotlightColor;

out vec4 color;

vec3 surfaceNormal()
{
    vec3 n = normalize(worldNormal);
    if (!hasNormalMap) return n;

    vec3 sampleNormal = texture(uNormalMap, texCoord).rgb * 2.0 - 1.0;

    vec3 dx = dFdx(worldPosition);
    vec3 dy = dFdy(worldPosition);
    vec2 u = dFdx(texCoord);
    vec2 v = dFdy(texCoord);

    float det = u.x * v.y - u.y * v.x;
    if (abs(det) < 1e-12)
        return n;

    vec3 t = (dx * v.y - dy * u.y) / det;
    vec3 b = (dy * u.x - dx * v.x) / det;

    t = normalize(t - n * dot(t, n));
    b = cross(n, t) * sign(dot(cross(n, t), b));

    return normalize(mat3(t, b, n) * sampleNormal);
}

void main()
{
    vec3 albedo = diffuse;

    if (hasTexture)
        albedo *= texture(uTexture, texCoord).rgb;

    vec3 light = normalize(vec3(-0.75, 0.38, 0.55));
    vec3 n = surfaceNormal();

    float intensity = max(dot(n, light), 0.0);

    vec3 ambient = vec3(0.19, 0.25, 0.43);
    vec3 sunlight = vec3(0.46, 0.30, 0.29);

    vec3 lit = albedo * (ambient + sunlight * intensity);

    if (spotlightEnabled)
    {
        vec3 toFragment = worldPosition - spotlightPosition;
        float distanceToFragment = length(toFragment);

        vec3 lightDirection = normalize(-toFragment);

        float theta = dot(
            normalize(spotlightDirection),
            normalize(toFragment)
        );

        float cone = smoothstep(0.82, 0.94, theta);

        float diffuseFactor = max(dot(n, lightDirection), 0.0);

        float attenuation = 1.0 / (
            1.0 +
            0.09 * distanceToFragment +
            0.032 * distanceToFragment * distanceToFragment
        );

        lit += albedo * spotlightColor *
            diffuseFactor * cone * attenuation;
    }

    lit += emission;

    color = vec4(lit, opacity);
}
