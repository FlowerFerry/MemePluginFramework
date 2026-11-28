// Regression tests for the plugin exit lifetime: a dynamically loaded plugin's
// exit function must run exactly once per unload or pause event, and resume()
// must re-initialize the plugin without invoking exit.

#include <catch2/catch.hpp>
#include <mmpfpp/internal/manager.h>
#include <megopp/os/dynamic_library.h>

#include <windows.h>

#include <cstring>
#include <memory>
#include <string>

namespace mmp = mmpfpp::internal;
namespace mm  = memepp;

namespace {

std::string plugin_dll_name()
{
    char exe_path[MAX_PATH] = { 0 };
    ::GetModuleFileNameA(nullptr, exe_path, MAX_PATH);

    char* last_slash = std::strrchr(exe_path, '\\');
    if (last_slash)
        last_slash[1] = 0;

    return std::string(exe_path) + "mmpf_test_plugin.dll";
}

mm::string plugin_dll_path()
{
    auto path = plugin_dll_name();
    return mm::string(path.c_str());
}

// Keeps the DLL mapped so the counters stay readable after the manager drops
// its own reference to the module. The handle is intentionally leaked: letting
// the last reference go during static destruction crashes the MinGW runtime.
std::shared_ptr<megopp::os::dynamic_library>& module_anchor()
{
    static auto* anchor = new std::shared_ptr<megopp::os::dynamic_library>();
    return *anchor;
}

struct plugin_probe
{
    std::shared_ptr<megopp::os::dynamic_library> lib;
    int (*exit_count)() = nullptr;
    int (*exit_reset)() = nullptr;

    bool open()
    {
        mm::string err;
        lib = megopp::os::dynamic_library::load(plugin_dll_path(), err, true);
        if (!lib)
            return false;

        module_anchor() = lib;

        exit_count = lib->get_symbol<int()>("mmpf_test_exit_count");
        exit_reset = lib->get_symbol<int()>("mmpf_test_exit_reset");
        return exit_count && exit_reset;
    }
};

} // namespace

TEST_CASE("manager - unload invokes the plugin exit function once", "[manager][exit]")
{
    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = std::make_shared<mmp::manager>();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);
    REQUIRE(mgr->unload("dynplug") == 0);

    REQUIRE(probe.exit_count() == 1);
}

TEST_CASE("manager - pause invokes the plugin exit function once", "[manager][exit]")
{
    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = std::make_shared<mmp::manager>();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);
    REQUIRE(mgr->try_pause("dynplug") == 0);

    REQUIRE(probe.exit_count() == 1);
}

TEST_CASE("manager - resume re-initializes and the next pause exits again", "[manager][exit]")
{
    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = std::make_shared<mmp::manager>();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);

    REQUIRE(mgr->try_pause("dynplug") == 0);
    REQUIRE(probe.exit_count() == 1);

    REQUIRE(mgr->resume("dynplug") == 0);
    REQUIRE(probe.exit_count() == 1);   // resume itself must not invoke exit

    REQUIRE(mgr->try_pause("dynplug") == 0);
    REQUIRE(probe.exit_count() == 2);
}
