#version 330 core

in vec4 vFragPosLightSpace;

uniform sampler2D uShadowMap;
uniform float uOpacity;

out vec4 FragColor;

float shadowCalc(vec4 fragPosLightSpace) {
    vec3 proj = fragPosLightSpace.xyz / fragPosLightSpace.w;
    proj = proj * 0.5 + 0.5;
    if (proj.z > 1.0) return 0.0;

    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(uShadowMap, 0);

    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(uShadowMap, proj.xy + vec2(x, y) * texelSize).r;
            shadow += (proj.z - 0.001 > pcfDepth) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

void main() {
    float shadow = shadowCalc(vFragPosLightSpace);
    // White ground that darkens where shadows fall
    float alpha = uOpacity * (1.0 - shadow * 0.7);
    FragColor = vec4(0.5, 0.5, 0.5, alpha);
}
