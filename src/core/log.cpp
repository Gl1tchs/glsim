#include "core/log.h"

namespace glsim {

constexpr std::array<std::string_view, 5> VERBOSITY_TO_COLOR = {
	"\x1B[1m", // LOG_LEVEL_TRACE
	"\x1B[32m", // LOG_LEVEL_INFO
	"\x1B[93m", // LOG_LEVEL_WARNING
	"\x1B[91m", // LOG_LEVEL_ERROR
	"\x1B[31m", // LOG_LEVEL_FATAL
};

static std::string _get_timestamp() {
	const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

	std::tm tm_now{};
	std::stringstream ss;
#if GL_PLATFORM_WINDOWS
	localtime_s(&tm_now, &now);
#else
	localtime_r(&now, &tm_now);
#endif

	ss << std::put_time(&tm_now, "%H:%M:%S");

	return ss.str();
}

void Logger::log(LogLevel level, const std::string& fmt) {
	// Output to stdout
	std::cout << VERBOSITY_TO_COLOR[level] << std::format("[{}] {}", _get_timestamp(), fmt)
			  << "\x1B[0m\n";
}

} //namespace glsim
