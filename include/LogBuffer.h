#pragma once

namespace LogBuffer
{
	inline StringSet buffer{};

	inline void clear()
	{
		free_container(buffer);
	}

	template <class... Args>
	inline void info(std::format_string<Args...> a_fmt, Args&&... a_args)
	{
		auto msg = std::format(a_fmt, std::forward<Args>(a_args)...);
		if (buffer.insert(msg).second) {
			spdlog::info("{}", msg);
		}
	}

	template <class... Args>
	inline void warn(std::format_string<Args...> a_fmt, Args&&... a_args)
	{
		auto msg = std::format(a_fmt, std::forward<Args>(a_args)...);
		if (buffer.insert(msg).second) {
			spdlog::warn("{}", msg);
		}
	}

	template <class... Args>
	inline void error(std::format_string<Args...> a_fmt, Args&&... a_args)
	{
		auto msg = std::format(a_fmt, std::forward<Args>(a_args)...);
		if (buffer.insert(msg).second) {
			spdlog::error("{}", msg);
		}
	}
}
