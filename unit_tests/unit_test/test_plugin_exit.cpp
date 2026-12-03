// Regression tests for the plugin exit lifetime: a dynamically loaded plugin's
// exit function must run exactly once per unload or pause event, and resume()
// must re-initialize the plugin without invoking exit.

#include <catch2/catch.hpp>
#include <mgpfpp/internal/manager.h>
#include <megopp/os/dynamic_library.h>

#include <windows.h>

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <thread>

namespace mmp = mgpfpp::internal;
namespace mm  = memepp;

namespace {

std::string plugin_dll_name()
{
    char exe_path[MAX_PATH] = { 0 };
    ::GetModuleFileNameA(nullptr, exe_path, MAX_PATH);

    char* last_slash = std::strrchr(exe_path, '\\');
    if (last_slash)
        last_slash[1] = 0;

    return std::string(exe_path) + "mgpf_test_plugin.dll";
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

        exit_count = lib->get_symbol<int()>("mgpf_test_exit_count");
        exit_reset = lib->get_symbol<int()>("mgpf_test_exit_reset");
        return exit_count && exit_reset;
    }
};

struct shrink_object_header
{
    mgpf_plugin_t base;
    int           payload = 7;
};

struct shrink_adapter : public mmp::iplugin
{
    MGPF_ADAPTERCLASS_MEMBER(shrink_adapter, shrink_object_header)
};

struct shrink_factory : public mmp::object_adapter<shrink_adapter, shrink_object_header>
{
    virtual memepp::string app_type() const override { return "test.type"; }

    static shrink_factory& instance()
    {
        static shrink_factory f;
        return f;
    }
};

void set_skip_second_object(const char* _value)
{
    _putenv_s("MGPF_TEST_SKIP_SECOND_OBJECT", _value);
}

struct skip_env_reset
{
    ~skip_env_reset() { set_skip_second_object(""); }
};

} // namespace

TEST_CASE("manager - unload invokes the plugin exit function once", "[manager][exit]")
{
    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = mmp::manager::create();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);
    REQUIRE(mgr->unload("dynplug") == 0);

    REQUIRE(probe.exit_count() == 1);
}

TEST_CASE("manager - pause invokes the plugin exit function once", "[manager][exit]")
{
    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = mmp::manager::create();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);
    REQUIRE(mgr->try_pause("dynplug") == 0);

    REQUIRE(probe.exit_count() == 1);
}

TEST_CASE("manager - resume re-initializes and the next pause exits again", "[manager][exit]")
{
    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = mmp::manager::create();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);

    REQUIRE(mgr->try_pause("dynplug") == 0);
    REQUIRE(probe.exit_count() == 1);

    REQUIRE(mgr->resume("dynplug") == 0);
    REQUIRE(probe.exit_count() == 1);   // resume itself must not invoke exit

    REQUIRE(mgr->try_pause("dynplug") == 0);
    REQUIRE(probe.exit_count() == 2);
}

TEST_CASE("manager - create_object reports an error when the resumed plugin lost an object", "[manager][create]")
{
    skip_env_reset reset_env;

    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    set_skip_second_object("0");

    auto mgr = mmp::manager::create();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);

    REQUIRE(mgr->try_pause("dynplug") == 0);

    // The plugin is reloaded here and registers only dyn.object, so the object
    // parameters still know dyn.object2 while the instance does not.
    set_skip_second_object("1");
    REQUIRE(mgr->resume("dynplug") == 0);

    mmp::app_service_adapter app;
    shrink_factory& factory = shrink_factory::instance();

    bool thrown = false;
    long cec = -999;
    std::shared_ptr<shrink_adapter> obj;

    try {
        auto result = mgr->create_object("dyn.object2", "dynplug", app, factory);
        obj = std::get<0>(result);
        cec = (long)std::get<1>(result);
    }
    catch (...) {
        thrown = true;
    }

    // A missing object must come back as an error code, never as an exception.
    REQUIRE_FALSE(thrown);
    REQUIRE(obj == nullptr);
    REQUIRE(cec == -1);

    mgr->unload("dynplug");
}

TEST_CASE("manager - create_object is rejected while the exit callback runs", "[manager][create]")
{
    _putenv_s("MGPF_TEST_SLOW_EXIT_MS", "600");

    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = mmp::manager::create();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);

    std::thread pauser([&] { mgr->try_pause("dynplug"); });
    std::this_thread::sleep_for(std::chrono::milliseconds(150));

    mmp::app_service_adapter app;
    shrink_factory& factory = shrink_factory::instance();

    bool thrown = false;
    long cec = -999;
    std::shared_ptr<shrink_adapter> obj;

    try {
        auto result = mgr->create_object("dyn.object", "dynplug", app, factory);
        obj = std::get<0>(result);
        cec = (long)std::get<1>(result);
    }
    catch (...) {
        thrown = true;
    }

    pauser.join();

    // The create gate is closed for the whole exit callback.
    REQUIRE_FALSE(thrown);
    REQUIRE(obj == nullptr);
    REQUIRE(cec == -1);

    // Once the pause finished, a create wakes the plugin again.
    _putenv_s("MGPF_TEST_SLOW_EXIT_MS", "");

    auto [obj2, cec2] = mgr->create_object("dyn.object", "dynplug", app, factory);
    REQUIRE(cec2 == 0);
    REQUIRE(obj2 != nullptr);

    obj2.reset();
    mgr->unload("dynplug");
}

TEST_CASE("manager - try_pause with timeout waits for the last object", "[manager][exit]")
{
    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = mmp::manager::create();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);

    mmp::app_service_adapter app;
    shrink_factory& factory = shrink_factory::instance();

    auto [obj, ec] = mgr->create_object("dyn.object", "dynplug", app, factory);
    REQUIRE(ec == 0);
    REQUIRE(obj != nullptr);

    std::shared_ptr<shrink_adapter> holder = obj;
    obj.reset();
    std::thread releaser([o = std::move(holder)]() mutable {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        o.reset();
    });

    const auto start = std::chrono::steady_clock::now();
    auto rc = mgr->try_pause("dynplug", std::chrono::milliseconds(3000));
    const auto elapsed = std::chrono::steady_clock::now() - start;
    releaser.join();

    REQUIRE(rc == 0);
    REQUIRE(elapsed >= std::chrono::milliseconds(50));
    REQUIRE(probe.exit_count() == 1);
}

TEST_CASE("manager - try_pause with timeout reports busy when the object stays alive", "[manager][exit]")
{
    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = mmp::manager::create();
    REQUIRE(mgr->load_by_path("dynplug", plugin_dll_path()) == 0);

    mmp::app_service_adapter app;
    shrink_factory& factory = shrink_factory::instance();

    auto [obj, ec] = mgr->create_object("dyn.object", "dynplug", app, factory);
    REQUIRE(ec == 0);

    const auto start = std::chrono::steady_clock::now();
    auto rc = mgr->try_pause("dynplug", std::chrono::milliseconds(100));
    const auto elapsed = std::chrono::steady_clock::now() - start;

    REQUIRE(rc == MGEC__BUSY);
    REQUIRE(elapsed >= std::chrono::milliseconds(50));
    REQUIRE(probe.exit_count() == 0);

    obj.reset();
    REQUIRE(mgr->try_pause("dynplug") == 0);
    REQUIRE(probe.exit_count() == 1);
}

TEST_CASE("manager - a throwing exit is caught and unload still succeeds", "[manager][exit]")
{
    plugin_probe probe;
    REQUIRE(probe.open());
    REQUIRE(probe.exit_reset() == 0);

    auto mgr = mmp::manager::create();
    std::string logs;
    mgr->set_log_callback([&](mgpf_loglvl_e, const memepp::string_view& _sv)
    {
        logs.append(reinterpret_cast<const char*>(_sv.data()), _sv.size());
        logs.push_back('\n');
    });

    _putenv(const_cast<char*>("MGPF_TEST_EXIT_THROW=1"));
    auto load_ec = mgr->load_by_path("dynplug", plugin_dll_path());
    auto unload_ec = (load_ec == 0) ? mgr->unload("dynplug") : load_ec;
    _putenv(const_cast<char*>("MGPF_TEST_EXIT_THROW="));

    REQUIRE(load_ec == 0);
    REQUIRE(unload_ec == 0);
    REQUIRE(probe.exit_count() == 1);
    REQUIRE(logs.find("Plugin exit callback threw") != std::string::npos);
}

TEST_CASE("manager - failing dynamic init does not log bad_function_call", "[manager][exit]")
{
    auto mgr = mmp::manager::create();
    std::string logs;
    mgr->set_log_callback([&](mgpf_loglvl_e, const memepp::string_view& _sv)
    {
        logs.append(reinterpret_cast<const char*>(_sv.data()), _sv.size());
        logs.push_back('\n');
    });

    _putenv(const_cast<char*>("MGPF_TEST_INIT_FAIL=1"));
    auto ec = mgr->load_by_path("dynplug", plugin_dll_path());
    _putenv(const_cast<char*>("MGPF_TEST_INIT_FAIL="));

    REQUIRE(ec < 0);
    REQUIRE(logs.find("bad_function_call") == std::string::npos);
}
