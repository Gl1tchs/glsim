#include "graphics/passes/geometry_pass.h"

#include "core/log.h"
#include "gpukit/color.h"
#include "gpukit/types.h"
#include "graphics/rendering_system.h"

namespace glsim {

struct PushConstants {
	gpukit::BufferDeviceAddress vertex_buffer_addr;
	gpukit::BufferDeviceAddress scene_buffer_addr;
	gpukit::BufferDeviceAddress instance_buffer_addr;
	gpukit::BufferDeviceAddress material_buffer_addr;
	uint32_t base_instance_offset;
};

struct SceneData {
	gpukit::Mat4 viewproj;
};

struct MaterialData {
	gpukit::Color base_color;
	uint32_t diffuse_tex_id;
	uint32_t _padding[3];
};

struct InstanceData {
	gpukit::Mat4 transform;
	uint32_t material_id;
	uint32_t _padding[3];
};

GeometryPass::GeometryPass() {
	// Init pipeline
	const GraphicsPipelineCreateInfo create_info = {
		.color_attachments = {
			gpukit::DataFormat::R16G16B16A16_SFLOAT, // g_position
			gpukit::DataFormat::R16G16B16A16_SFLOAT, // g_normal
			gpukit::DataFormat::R8G8B8A8_UNORM, // g_albedo
		},
		.depth_attachment = gpukit::DataFormat::D32_SFLOAT, // g_depth
		.enable_depth_testing = true,
		.vertex_shader = "geometry/opaque_geometry.vert.spv",
		.fragment_shader = "geometry/opaque_geometry.frag.spv",
	};
	_pipeline = GraphicsPipeline::create(create_info);

	// Init scene buffer
	_scene_buffer = gpukit::buffer_create(sizeof(SceneData),
			gpukit::BUFFER_USAGE_STORAGE_BUFFER_BIT | gpukit::BUFFER_USAGE_TRANSFER_DST_BIT |
					gpukit::BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			gpukit::MemoryAllocationType::CPU)
							.value();
	_scene_buffer_addr = gpukit::buffer_get_device_address(_scene_buffer).value();

	// Init instance buffer
	_instance_buffer = gpukit::buffer_create(sizeof(InstanceData) * MAX_INSTANCES,
			gpukit::BUFFER_USAGE_STORAGE_BUFFER_BIT |
					gpukit::BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			gpukit::MemoryAllocationType::CPU)
							   .value();
	_instance_buffer_addr = gpukit::buffer_get_device_address(_instance_buffer).value();

	// Init material buffer
	_material_buffer = gpukit::buffer_create(sizeof(MaterialData) * MAX_INSTANCES,
			gpukit::BUFFER_USAGE_STORAGE_BUFFER_BIT |
					gpukit::BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			gpukit::MemoryAllocationType::CPU)
							   .value();
	_material_buffer_addr = gpukit::buffer_get_device_address(_material_buffer).value();

	// Allocate texture uniforms
	_bindless_textures =
			gpukit::uniform_set_create_bindless(_pipeline->shader, 0, 0, MAX_BINDLESS_TEXTURES)
					.value();
}

GeometryPass::~GeometryPass() {
	gpukit::buffer_free(_scene_buffer);
	gpukit::buffer_free(_instance_buffer);
	gpukit::buffer_free(_material_buffer);
	gpukit::uniform_set_free(_bindless_textures);
}

void GeometryPass::setup(RenderGraph& graph) {
	_g_position =
			graph.declare_image("GBuffer_Position", { gpukit::DataFormat::R16G16B16A16_SFLOAT });
	_g_normal = graph.declare_image("GBuffer_Normal", { gpukit::DataFormat::R16G16B16A16_SFLOAT });
	_g_albedo = graph.declare_image("GBuffer_Albedo", { gpukit::DataFormat::R8G8B8A8_UNORM });
	_g_depth = graph.declare_image("GBuffer_Depth", { gpukit::DataFormat::D32_SFLOAT });

	// Define usage
	graph.set_render_target(_g_position);
	graph.set_render_target(_g_normal);
	graph.set_render_target(_g_albedo);
	graph.set_render_target(_g_depth);
}

void GeometryPass::execute(
		gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) {
	// Upload materials & deduplicated bindless texture descriptors
	{
		MaterialData* gpu_mats =
				reinterpret_cast<MaterialData*>(gpukit::buffer_map(_material_buffer).value());

		std::unordered_map<const Texture*, uint32_t> texture_slots;
		uint32_t next_tex_slot = 0;

		// Ensure slot 0 always has the default white texture for GPU-driven batches
		if (queue.default_texture) {
			texture_slots.emplace(queue.default_texture.get(), 0);
			next_tex_slot = 1;
			gpukit::uniform_set_update_texture(_bindless_textures, 0, 0,
					queue.default_texture->get_image(), queue.default_texture->get_sampler());
		}

		const size_t mat_count = std::min<size_t>(queue.materials.size(), MAX_INSTANCES);
		for (size_t i = 0; i < mat_count; ++i) {
			const auto& q_mat = queue.materials[i];

			uint32_t tex_slot = 0;
			if (q_mat.albedo_map) {
				const Texture* tex_ptr = q_mat.albedo_map.get();
				auto it = texture_slots.find(tex_ptr);
				if (it != texture_slots.end()) {
					tex_slot = it->second;
				} else if (next_tex_slot < MAX_BINDLESS_TEXTURES) {
					tex_slot = next_tex_slot++;
					texture_slots.emplace(tex_ptr, tex_slot);
					gpukit::uniform_set_update_texture(_bindless_textures, 0, tex_slot,
							q_mat.albedo_map->get_image(), q_mat.albedo_map->get_sampler());
				}
			}

			// Write Buffer Data
			gpu_mats[i].base_color = q_mat.base_color;
			gpu_mats[i].diffuse_tex_id = tex_slot;
		}
		gpukit::buffer_unmap(_material_buffer);
	}

	// Upload Scene Data
	{
		SceneData* scene = reinterpret_cast<SceneData*>(gpukit::buffer_map(_scene_buffer).value());
		scene->viewproj = queue.viewproj;
		gpukit::buffer_unmap(_scene_buffer);
	}

	struct DrawCmd {
		std::shared_ptr<StaticMesh> mesh;
		uint32_t instance_count;
		uint32_t first_instance;
	};
	std::vector<DrawCmd> draw_cmds;

	// Flatten Queue Batches into Linear GPU Buffer
	{
		InstanceData* gpu_instances =
				reinterpret_cast<InstanceData*>(gpukit::buffer_map(_instance_buffer).value());
		size_t current_offset = 0;

		for (const auto& batch : queue.opaque_batches) {
			const size_t count = batch.instances.size();

			// Safety check
			if (current_offset + count > MAX_INSTANCES) {
				GL_LOG_WARNING("GeometryPass: Max instances exceeded, dropping batch.");
				continue;
			}

			// Transform QueueInstance -> GPU InstanceData
			for (size_t i = 0; i < count; ++i) {
				gpu_instances[current_offset + i].transform = batch.instances[i].transform;
				gpu_instances[current_offset + i].material_id = batch.instances[i].material_index;
			}

			draw_cmds.push_back({ batch.mesh, static_cast<uint32_t>(count),
					static_cast<uint32_t>(current_offset) });
			current_offset += count;
		}
		gpukit::buffer_unmap(_instance_buffer);
	}

	// Retrieve G-Buffer resources
	gpukit::Image g_position = graph.get_image(_g_position);
	gpukit::Image g_normal = graph.get_image(_g_normal);
	gpukit::Image g_albedo = graph.get_image(_g_albedo);
	gpukit::Image g_depth = graph.get_image(_g_depth);

	if (!g_position || !g_normal || !g_albedo || !g_depth) {
		GL_LOG_ERROR("[GeometryPass::execute] Could not retrieve render resources.");
		return;
	}

	// Define Attachments
	gpukit::RenderingAttachment pos_att = {};
	pos_att.image = g_position;
	pos_att.load_op = gpukit::AttachmentLoadOp::CLEAR;
	pos_att.store_op = gpukit::AttachmentStoreOp::STORE;
	pos_att.clear_color = gpukit::COLOR_TRANSPARENT;

	gpukit::RenderingAttachment norm_att = {};
	norm_att.image = g_normal;
	norm_att.load_op = gpukit::AttachmentLoadOp::CLEAR;
	norm_att.store_op = gpukit::AttachmentStoreOp::STORE;
	norm_att.clear_color = gpukit::COLOR_TRANSPARENT;

	gpukit::RenderingAttachment color_att = {};
	color_att.image = g_albedo;
	color_att.load_op = gpukit::AttachmentLoadOp::CLEAR;
	color_att.store_op = gpukit::AttachmentStoreOp::STORE;
	color_att.clear_color = gpukit::COLOR_TRANSPARENT;

	gpukit::Vec2u target_size = gpukit::image_get_size(g_albedo).value();

	const std::array<gpukit::RenderingAttachment, 3> attachments = { pos_att, norm_att, color_att };

	gpukit::command_begin_rendering(cmd, target_size, attachments, g_depth);
	{
		gpukit::command_bind_graphics_pipeline(cmd, _pipeline->pipeline);
		gpukit::command_bind_uniform_sets(cmd, _pipeline->shader, 0, _bindless_textures);

		auto draw_batch = [&](const StaticMesh& mesh, gpukit::BufferDeviceAddress instance_addr,
								  gpukit::BufferDeviceAddress material_addr,
								  uint32_t instance_count, uint32_t base_instance_offset) {
			PushConstants pc = {};
			pc.vertex_buffer_addr = mesh.vertex_buffer_address;
			pc.scene_buffer_addr = _scene_buffer_addr;
			pc.instance_buffer_addr = instance_addr;
			pc.material_buffer_addr = material_addr;
			pc.base_instance_offset = base_instance_offset;

			gpukit::command_push_constants(cmd, _pipeline->shader, 0, sizeof(PushConstants), &pc);
			gpukit::command_bind_index_buffer(cmd, mesh.index_buffer, 0, gpukit::IndexType::UINT32);
			gpukit::command_draw_indexed(cmd, mesh.index_count, instance_count);
		};

		for (const auto& dc : draw_cmds) {
			draw_batch(*dc.mesh, _instance_buffer_addr, _material_buffer_addr, dc.instance_count,
					dc.first_instance);
		}

		for (const auto& gb : queue.gpu_batches) {
			draw_batch(*gb.mesh, gb.instance_buffer_addr, gb.material_buffer_addr,
					gb.instance_count, 0);
		}
	}
	gpukit::command_end_rendering(cmd);
}

} //namespace glsim
