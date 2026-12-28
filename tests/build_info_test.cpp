#include "core/build_info.hpp"

#include <gtest/gtest.h>

namespace {
TEST(BuildInfo, UsesCpp20OrNewer) {
	const auto info{exchange::get_build_info()};
	EXPECT_GE(info.cpp_standard, 202002L);
}

TEST(BuildInfo, ReportsACompiler) {
	const auto info{exchange::get_build_info()};
	EXPECT_FALSE(info.compiler.empty());
}

TEST(BuildInfo, AssertFlagMatchesBuildType) {
	const auto info{exchange::get_build_info()};
#ifdef NDEBUG
	EXPECT_FALSE(info.asserts_enabled);
#else
	EXPECT_TRUE(info.asserts_enabled);
#endif
}
}  // namespace
