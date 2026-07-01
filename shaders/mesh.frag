#version 330 core

in vec3 vWorldPos;
in vec3 vColor;
in vec3 vNormal;
in vec4 vFragPosLightSpace;

uniform sampler2D uShadowMap;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform float uSunIntensity;
uniform vec3 uAmbientColor;
uniform float uAmbientIntensity;
uniform vec3 uFillColor;
uniform float uFillIntensity;
uniform vec3 uRimColor;
uniform float uRimIntensity;
uniform vec3 uCamPos;
uniform float uRoughness;
uniform float uMetalness;
uniform vec3 uFogColor;
uniform float uFogNear;
uniform float uFogFar;

out vec4 FragColor;

float shadowCalc(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir) {
    vec3 proj = fragPosLightSpace.xyz / fragPosLightSpace.w;
    proj = proj * 0.5 + 0.5;
    if (proj.z > 1.0) return 0.0;

    float bias = max(0.002 * (1.0 - dot(normal, lightDir)), 0.0005);
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(uShadowMap, 0);

    // PCF 3x3
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(uShadowMap, proj.xy + vec2(x, y) * texelSize).r;
            shadow += (proj.z - bias > pcfDepth) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

// ACES filmic tone mapping approximation
vec3 acesToneMap(vec3 color) {
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

void main() {
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uCamPos - vWorldPos);
    vec3 L = normalize(uSunDir);

    // Ambient
    vec3 ambient = uAmbientColor * uAmbientIntensity * vColor;

    // Sun (directional) with shadow
    float NdotL = max(dot(N, L), 0.0);
    float shadow = shadowCalc(vFragPosLightSpace, N, L);
    vec3 diffuse = uSunColor * uSunIntensity * vColor * NdotL * (1.0 - shadow * 0.85);

    // Fill light (opposite side of sun)
    vec3 fillDir = normalize(vec3(-uSunDir.x, -0.3, -uSunDir.z));
    float fillDot = max(dot(N, fillDir), 0.0);
    vec3 fill = uFillColor * uFillIntensity * vColor * fillDot * 0.5;

    // Rim light
    float rimDot = 1.0 - max(dot(N, V), 0.0);
    vec3 rim = uRimColor * uRimIntensity * vColor * pow(rimDot, 3.0);

    // Specular (Blinn-Phong)
    vec3 H = normalize(L + V);
    float spec = pow(max(dot(N, H), 0.0), (1.0 - uRoughness) * 256.0);
    vec3 specular = uSunColor * uSunIntensity * spec * uMetalness * 0.3;

    vec3 color = ambient + diffuse + fill + rim + specular;

    // ACES tone mapping
    color = acesToneMap(color);

    // Gamma
    color = pow(color, vec3(1.0 / 2.2));

    // Fog
    float dist = length(uCamPos - vWorldPos);
    float fogFactor = clamp((dist - uFogNear) / (uFogFar - uFogNear), 0.0, 1.0);
    color = mix(color, uFogColor, fogFactor);

    FragColor = vec4(color, 1.0);
}
