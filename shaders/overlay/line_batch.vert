#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

struct LineVertex {
    vec4 position;
    vec4 color;
};

layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer LineVertexBuffer {
    LineVertex vertices[];
};

layout(push_constant) uniform LinePushConstants {
    mat4 mvp;
    LineVertexBuffer vertex_buf;
} pc;

layout(location = 0) out vec4 v_color;

void main() {
    LineVertex v = pc.vertex_buf.vertices[gl_VertexIndex];
    v_color = v.color;
    gl_Position = pc.mvp * vec4(v.position.xyz, 1.0);
}
