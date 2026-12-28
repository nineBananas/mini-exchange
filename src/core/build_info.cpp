#include "core/build_info.hpp"

namespace exchange {
BuildInfo get_build_info() noexcept {
	return {
		.compiler = __VERSION__,
		.cpp_standard = __cplusplus,
#ifdef NDEBUG
		.asserts_enabled = false,
#else
		.asserts_enabled = true,
#endif
	};
}
}  // namespace exchange
