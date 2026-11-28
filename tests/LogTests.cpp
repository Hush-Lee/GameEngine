#include <catch2/catch_test_macros.hpp>

import Engine.Logging;
#include "Log/LogMacros.hpp"

TEST_CASE("logging macros compile and forward", "[log]")
{
	ENGINE_LOG_INFO("engine info {}", 1);
	ENGINE_LOG_WARN("engine warn");
	APP_LOG_INFO("app info {}", 2);
	APP_LOG_ERROR("app error");
	REQUIRE(true);
}
