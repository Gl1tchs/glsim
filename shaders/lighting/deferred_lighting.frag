/**
 * @file deferred_lighting.frag
 *
 * Draw light objects on top of albedo pass.
 */

#version 450

layout(location = 0) in vec2 v_uv;

layout(location = 0) out vec4 o_color;

layout(set = 0, binding = 0) uniform sampler2D g_albedo;
layout(set = 0, binding = 1) uniform sampler2D g_normal;
layout(set = 0, binding = 2) uniform sampler2D g_ssao;
layout(set = 0, binding = 3) uniform sampler2D g_position;

struct GPULight {
    vec4 position_type;      // xyz = position, w = type (0 = directional, 1 = point)
    vec4 direction_range;    // xyz = direction, w = range
    vec4 color_intensity;    // rgb = color, w = intensity
};

layout(set = 0, binding = 4) uniform LightUBO {
    vec4 ambient_color;      // rgb = ambient color, w = unused
    vec4 camera_pos_count;   // xyz = camera_pos, w = light_count (as float)
    GPULight lights[32];
} u_lights;

void main() {
    vec4 albedo = texture(g_albedo, v_uv);

    // Make clear color shown
    if (albedo.a <= 0.01) {
        discard;
    }

    vec3 normal = normalize(texture(g_normal, v_uv).xyz);
    vec3 frag_pos = texture(g_position, v_uv).xyz;
    float ssao = texture(g_ssao, v_uv).r; // Single channel R8 AO

    // Ambient lighting (SSAO modulates ambient term)
    vec3 lighting = u_lights.ambient_color.rgb * albedo.rgb * ssao;

    int light_count = int(u_lights.camera_pos_count.w);
    for (int i = 0; i < light_count && i < 32; ++i) {
        GPULight light = u_lights.lights[i];
        int light_type = int(light.position_type.w + 0.5);
        vec3 light_color = light.color_intensity.rgb * light.color_intensity.w;

        vec3 L;
        float attenuation = 1.0;

        if (light_type == 0) {
            // Directional light
            L = normalize(light.direction_range.xyz);
        } else {
            // Point light
            vec3 to_light = light.position_type.xyz - frag_pos;
            float dist = length(to_light);
            float range = max(light.direction_range.w, 0.001);
            if (dist >= range) {
                continue;
            }
            L = to_light / max(dist, 0.0001);
            float ratio = clamp(1.0 - (dist / range), 0.0, 1.0);
            attenuation = ratio * ratio;
        }

        float diff = max(dot(normal, L), 0.0);
        lighting += diff * albedo.rgb * light_color * attenuation;
    }

    o_color = vec4(lighting, 1.0);
}
