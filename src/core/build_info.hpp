#pragma once

#include <string_view>

namespace exchange {
struct BuildInfo {
	std::string_view compiler;
	long cpp_standard;
	bool asserts_enabled;
};

[[nodiscard]] BuildInfo get_build_info() noexcept;
}  // namespace exchange
