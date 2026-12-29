#pragma once

#include "gpukit/device.h"
#include "gpukit/types.h"

namespace glsim {

struct FrameData {
	gpukit::CommandPool command_pool = GL_NULL_HANDLE;
	gpukit::CommandBuffer cmd = GL_NULL_HANDLE;

	gpukit::Semaphore wait_sem = GL_NULL_HANDLE;
	gpukit::Fence render_fence = GL_NULL_HANDLE;

	void init(gpukit::CommandQueue p_queue);
	void destroy();
};

/**
 * Class responsible for creating render resources and handling synchronization.
 */
class Renderer {
public:
	Renderer(uint32_t swapchain_image_count = 3);
	~Renderer();

	/**
	 * Starts a frame to render, prepares render resources and handles
	 * synchronization.
	 *
	 * @param p_target Target image to draw
	 */
	gpukit::CommandBuffer begin_frame(gpukit::Image p_target);

	void end_frame(uint32_t swapchain_image_index = 0);

	/**
	 * Waits for `render_fence` / render operations to finish.
	 */
	void wait_for_frame();

	void on_swapchain_resized(uint32_t swapchain_image_count);

	gpukit::Semaphore get_wait_sem();
	gpukit::Semaphore get_signal_sem(uint32_t swapchain_image_index);

private:
	FrameData& _get_current_frame();
	void _recreate_signal_semaphores(uint32_t count);

private:
	gpukit::CommandQueue _graphics_queue = GL_NULL_HANDLE;

	static constexpr uint8_t FRAMES_IN_FLIGHT = 3;

	FrameData _frames[FRAMES_IN_FLIGHT];
	std::vector<gpukit::Semaphore> _render_finished_sems;
	uint32_t _frame_number = 0;

	// Render state
	gpukit::Image _target_image = GL_NULL_HANDLE;
};

} //namespace glsim
