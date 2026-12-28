#include <iostream>

#include "core/build_info.hpp"

int main() {
	const auto info{exchange::get_build_info()};

	std::cout << std::boolalpha << "Mini exchange:\n"
	          << "  compiler: " << info.compiler << '\n'
	          << "  version: " << info.cpp_standard << '\n'
	          << "  asserts enabled: " << info.asserts_enabled << '\n';

	return 0;
}
