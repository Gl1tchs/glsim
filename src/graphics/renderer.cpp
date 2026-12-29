#include "graphics/renderer.h"

#include "core/log.h"
#include "gpukit/types.h"

namespace glsim {

void FrameData::init(gpukit::CommandQueue p_queue) {
	command_pool = gpukit::command_pool_create(p_queue).value();
	cmd = gpukit::command_pool_allocate(command_pool).value();

	wait_sem = gpukit::semaphore_create();
	render_fence = gpukit::fence_create();
}

void FrameData::destroy() {
	if (command_pool) {
		gpukit::command_pool_free(command_pool);
		command_pool = GL_NULL_HANDLE;
	}
	if (wait_sem) {
		gpukit::semaphore_free(wait_sem);
		wait_sem = GL_NULL_HANDLE;
	}
	if (render_fence) {
		gpukit::fence_free(render_fence);
		render_fence = GL_NULL_HANDLE;
	}
}

Renderer::Renderer(uint32_t swapchain_image_count) :
		_graphics_queue(gpukit::queue_get(gpukit::QueueType::GRAPHICS).value()) {
	for (auto& frame_data : _frames) {
		frame_data.init(_graphics_queue);
	}
	_recreate_signal_semaphores(std::max<uint32_t>(swapchain_image_count, 1));
}

Renderer::~Renderer() {
	gpukit::device_wait();
	for (auto& frame_data : _frames) {
		frame_data.destroy();
	}
	for (auto sem : _render_finished_sems) {
		if (sem) {
			gpukit::semaphore_free(sem);
		}
	}
	_render_finished_sems.clear();
}

void Renderer::_recreate_signal_semaphores(uint32_t count) {
	for (auto sem : _render_finished_sems) {
		if (sem) {
			gpukit::semaphore_free(sem);
		}
	}
	_render_finished_sems.resize(count);
	for (uint32_t i = 0; i < count; ++i) {
		_render_finished_sems[i] = gpukit::semaphore_create();
	}
}

void Renderer::on_swapchain_resized(uint32_t swapchain_image_count) {
	gpukit::device_wait();
	_recreate_signal_semaphores(std::max<uint32_t>(swapchain_image_count, 1));
}

gpukit::CommandBuffer Renderer::begin_frame(gpukit::Image p_target) {
	if (!p_target) {
		GL_LOG_ERROR("[Renderer::begin_frame] Invalid target image.");
		return GL_NULL_HANDLE;
	}

	FrameData& frame = _get_current_frame();

	gpukit::fence_reset(frame.render_fence);

	// Standard Command setup
	gpukit::command_reset(frame.cmd);
	gpukit::command_begin(frame.cmd);

	// Dynamic State
	const gpukit::Vec3u extent = gpukit::image_get_size(p_target).value();
	gpukit::command_set_viewport(frame.cmd, extent);
	gpukit::command_set_scissor(frame.cmd, extent);

	// Set render state
	_target_image = p_target;

	return frame.cmd;
}

void Renderer::end_frame(uint32_t swapchain_image_index) {
	if (!_target_image) {
		GL_LOG_WARNING("[Renderer::end_frame] Called without Renderer::begin_frame.");
		return;
	}

	FrameData& frame = _get_current_frame();

	gpukit::command_end(frame.cmd);

	gpukit::Semaphore signal_sem = get_signal_sem(swapchain_image_index);

	// Render
	gpukit::queue_submit(
			_graphics_queue, frame.cmd, frame.render_fence, frame.wait_sem, signal_sem);

	// Reset render state
	_target_image = GL_NULL_HANDLE;

	_frame_number++;
}

void Renderer::wait_for_frame() { gpukit::fence_wait(_get_current_frame().render_fence); }

gpukit::Semaphore Renderer::get_wait_sem() { return _get_current_frame().wait_sem; }

gpukit::Semaphore Renderer::get_signal_sem(uint32_t swapchain_image_index) {
	return _render_finished_sems[swapchain_image_index % _render_finished_sems.size()];
}

FrameData& Renderer::_get_current_frame() { return _frames[_frame_number % FRAMES_IN_FLIGHT]; }

} // namespace glsim
