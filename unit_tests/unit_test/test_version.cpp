
#include <catch2/catch.hpp>
#include <mgpf/external/plugin.h>

#include <string>

TEST_CASE("plugin.h - version macros are consistent", "[version]")
{
    REQUIRE(MGPF_VER_MAJOR == 0);
    REQUIRE(MGPF_VER_MINOR == 1);
    REQUIRE(MGPF_VER_PATCH == 0);

    REQUIRE(std::string(MGPF_VER_STRING) == "0.1.0");

    REQUIRE(MEGO__GET_VERSION_MAJOR(MGPF_VER_NUMBER) == MGPF_VER_MAJOR);
    REQUIRE(MEGO__GET_VERSION_MINOR(MGPF_VER_NUMBER) == MGPF_VER_MINOR);
    REQUIRE(MEGO__GET_VERSION_PATCH(MGPF_VER_NUMBER) == MGPF_VER_PATCH);
}

TEST_CASE("plugin.h - log level enum ordering", "[version]")
{
    REQUIRE(mgpf_loglvl_trace == 0);
    REQUIRE(mgpf_loglvl_debug > mgpf_loglvl_trace);
    REQUIRE(mgpf_loglvl_info  > mgpf_loglvl_debug);
    REQUIRE(mgpf_loglvl_warning > mgpf_loglvl_info);
    REQUIRE(mgpf_loglvl_error  > mgpf_loglvl_warning);
    REQUIRE(mgpf_loglvl_fatal  > mgpf_loglvl_error);
}

TEST_CASE("plugin.h - mgpf_plugin_t layout", "[version]")
{
    // The manager writes __v0..__v3 and 'object' must be the last member.
    mgpf_plugin_t p{};
    REQUIRE(p.__v0 == 0);
    REQUIRE(p.__v3 == 0);
    REQUIRE(p.object == nullptr);
}
