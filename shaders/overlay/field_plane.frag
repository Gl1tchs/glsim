#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout(buffer_reference, std430, buffer_reference_align = 4) readonly buffer FloatBuffer {
    float values[];
};

layout(push_constant) uniform FieldPushConstants {
    mat4 mvp;
    FloatBuffer field_buf;
    FloatBuffer overlay_buf;
    uint width;
    uint height;
    uint colormap;
    uint has_overlay;
    float vmin;
    float vmax;
    float opacity;
    float overlay_threshold;
    vec4 overlay_color;
} pc;

layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;

float sample_bilinear(FloatBuffer buf, vec2 uv, uint w, uint h) {
    vec2 coord = clamp(uv, 0.0, 1.0) * vec2(float(w - 1u), float(h - 1u));
    uvec2 i0 = uvec2(floor(coord));
    uvec2 i1 = min(i0 + uvec2(1u), uvec2(w - 1u, h - 1u));
    vec2 f = fract(coord);

    float s00 = buf.values[i0.y * w + i0.x];
    float s10 = buf.values[i0.y * w + i1.x];
    float s01 = buf.values[i1.y * w + i0.x];
    float s11 = buf.values[i1.y * w + i1.x];

    return mix(mix(s00, s10, f.x), mix(s01, s11, f.x), f.y);
}

vec3 colormap_rdbu(float t) {
    // Diverging blue -> white -> red (classic signed wave field colormap)
    vec3 neg = vec3(0.05, 0.25, 0.80);
    vec3 mid = vec3(0.04, 0.06, 0.10);
    vec3 pos = vec3(0.92, 0.18, 0.12);
    vec3 neg_hi = vec3(0.18, 0.72, 1.00);
    vec3 pos_hi = vec3(1.00, 0.78, 0.22);
    if (t < 0.5) {
        float u = (0.5 - t) * 2.0;
        return u < 0.65 ? mix(mid, neg, u / 0.65) : mix(neg, neg_hi, (u - 0.65) / 0.35);
    } else {
        float u = (t - 0.5) * 2.0;
        return u < 0.65 ? mix(mid, pos, u / 0.65) : mix(pos, pos_hi, (u - 0.65) / 0.35);
    }
}

vec3 colormap_inferno(float t) {
    vec3 c0 = vec3(0.001, 0.000, 0.014);
    vec3 c1 = vec3(0.258, 0.039, 0.406);
    vec3 c2 = vec3(0.578, 0.148, 0.404);
    vec3 c3 = vec3(0.865, 0.317, 0.226);
    vec3 c4 = vec3(0.988, 0.645, 0.040);
    vec3 c5 = vec3(0.988, 0.998, 0.645);
    float s = t * 5.0;
    if (s < 1.0) return mix(c0, c1, s);
    if (s < 2.0) return mix(c1, c2, s - 1.0);
    if (s < 3.0) return mix(c2, c3, s - 2.0);
    if (s < 4.0) return mix(c3, c4, s - 3.0);
    return mix(c4, c5, s - 4.0);
}

vec3 colormap_viridis(float t) {
    vec3 c0 = vec3(0.267, 0.005, 0.329);
    vec3 c1 = vec3(0.230, 0.322, 0.546);
    vec3 c2 = vec3(0.128, 0.567, 0.551);
    vec3 c3 = vec3(0.369, 0.789, 0.383);
    vec3 c4 = vec3(0.993, 0.906, 0.144);
    float s = t * 4.0;
    if (s < 1.0) return mix(c0, c1, s);
    if (s < 2.0) return mix(c1, c2, s - 1.0);
    if (s < 3.0) return mix(c2, c3, s - 2.0);
    return mix(c3, c4, s - 3.0);
}

vec3 colormap_magma(float t) {
    vec3 c0 = vec3(0.001, 0.000, 0.014);
    vec3 c1 = vec3(0.232, 0.059, 0.438);
    vec3 c2 = vec3(0.550, 0.161, 0.506);
    vec3 c3 = vec3(0.870, 0.289, 0.409);
    vec3 c4 = vec3(0.995, 0.625, 0.428);
    vec3 c5 = vec3(0.987, 0.991, 0.749);
    float s = t * 5.0;
    if (s < 1.0) return mix(c0, c1, s);
    if (s < 2.0) return mix(c1, c2, s - 1.0);
    if (s < 3.0) return mix(c2, c3, s - 2.0);
    if (s < 4.0) return mix(c3, c4, s - 3.0);
    return mix(c4, c5, s - 4.0);
}

vec3 colormap_cyan_hot(float t) {
    vec3 c0 = vec3(0.01, 0.02, 0.06);
    vec3 c1 = vec3(0.02, 0.28, 0.68);
    vec3 c2 = vec3(0.08, 0.80, 0.95);
    vec3 c3 = vec3(0.95, 0.99, 1.00);
    float s = t * 3.0;
    if (s < 1.0) return mix(c0, c1, s);
    if (s < 2.0) return mix(c1, c2, s - 1.0);
    return mix(c2, c3, s - 2.0);
}

vec3 apply_colormap(uint mode, float t) {
    if (mode == 0u) return colormap_rdbu(t);
    if (mode == 1u) return colormap_inferno(t);
    if (mode == 2u) return colormap_viridis(t);
    if (mode == 3u) return colormap_magma(t);
    if (mode == 4u) return colormap_cyan_hot(t);
    return vec3(t);
}

void main() {
    float val = sample_bilinear(pc.field_buf, v_uv, pc.width, pc.height);
    float denom = max(pc.vmax - pc.vmin, 1e-6);
    float t = clamp((val - pc.vmin) / denom, 0.0, 1.0);

    vec3 rgb = apply_colormap(pc.colormap, t);

    if (pc.has_overlay != 0u) {
        float ov = sample_bilinear(pc.overlay_buf, v_uv, pc.width, pc.height);
        if (ov >= pc.overlay_threshold) {
            rgb = mix(rgb, pc.overlay_color.rgb, pc.overlay_color.a);
        }
    }

    o_color = vec4(rgb, pc.opacity);
}
