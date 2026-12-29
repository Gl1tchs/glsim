#version 450

layout(push_constant) uniform FieldPushConstants {
    mat4 mvp;
    uvec2 field_addr;
    uvec2 overlay_addr;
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

layout(location = 0) out vec2 v_uv;

const vec2 QUAD_POS[6] = vec2[](
    vec2(-0.5, -0.5),
    vec2( 0.5, -0.5),
    vec2( 0.5,  0.5),
    vec2(-0.5, -0.5),
    vec2( 0.5,  0.5),
    vec2(-0.5,  0.5)
);

const vec2 QUAD_UV[6] = vec2[](
    vec2(0.0, 0.0),
    vec2(1.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 1.0)
);

void main() {
    vec2 p = QUAD_POS[gl_VertexIndex];
    v_uv = QUAD_UV[gl_VertexIndex];
    gl_Position = pc.mvp * vec4(p, 0.0, 1.0);
}
