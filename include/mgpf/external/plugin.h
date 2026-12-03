
#ifndef MGPF_EXTERNAL_PLUGIN_H_INCLUDED
#define MGPF_EXTERNAL_PLUGIN_H_INCLUDED

#include "mgpf/common.h"
#include "meme/string_fwd.h"
#include "mego/predef/helper_macros.h"

#include <stdint.h>

#define MGPF_VER_MAJOR 0
#define MGPF_VER_MINOR 1
#define MGPF_VER_PATCH 0

#define MGPF_VER_NUMBER (MEGO__MAKE_VERSION_NUMBER(MGPF_VER_MAJOR, MGPF_VER_MINOR, MGPF_VER_PATCH))
#define MGPF_VER_STRING (MEGO__STRINGIZE(MGPF_VER_MAJOR) "." MEGO__STRINGIZE(MGPF_VER_MINOR) "." MEGO__STRINGIZE(MGPF_VER_PATCH))

MGPF_EXTERN_C_SCOPE_START

typedef MemeInteger_t mgpf_version_t;
typedef MemeInteger_t mgpf_app_version_t;

typedef int32_t mgpf_ifacelang_e;
enum mgpf_ifacelang
{
    mgpf_ifacelang_C
};

typedef int32_t mgpf_loglvl_e;
enum mgpf_loglvl
{
    mgpf_loglvl_trace,
    mgpf_loglvl_debug,
    mgpf_loglvl_info,
    mgpf_loglvl_warning,
    mgpf_loglvl_error,
    mgpf_loglvl_fatal
};

typedef struct mgpf_plugin_t
{	
    uint32_t __v0;		//!< Plugin manager usage
	uint32_t __v1;		//!< Plugin manager usage
	uint32_t __v2;		//!< Plugin manager usage
	uint32_t __v3;		//!< Plugin manager usage
	void * object;
} mgpf_plugin_t;

//! @brief The header every plugin object must carry at offset 0.
//!        Named alias of mgpf_plugin_t; the layout is identical.
typedef mgpf_plugin_t mgpf_plugin_object_header_t;

typedef MemeInteger_t mgpf_obj_preproc_func_t(
    mgpf_plugin_t* _basic, mmint_t _basic_stsize, const MemeByte_t* _app_type, mmint_t _app_type_slen);
typedef mgpf_obj_preproc_func_t * mgpf_obj_preproc_func_ptr;

typedef struct mgpf_obj_params
{
	const MemeByte_t * obj_id;
    mmint_t id_slen;
	mgpf_obj_preproc_func_ptr preproc;
	const struct mgpf_app_services * app_services;
} mgpf_obj_params_t;

typedef struct mgpf_manage_t* mgpf_manage_ptr;

//! @brief Alias for the manager handle. "manage" and "manager" denote the
//!        same object; new code should prefer this name.
typedef mgpf_manage_ptr mgpf_manager_ptr;

typedef struct mgpf_app_t* mgpf_app_ptr;

typedef void *  mgpf_create_func_t(struct mgpf_obj_params *, mmint_t _stsize);
typedef mgpf_create_func_t * mgpf_create_func_ptr;

typedef MemeInteger_t mgpf_destroy_func_t(void *);
typedef mgpf_destroy_func_t * mgpf_destroy_func_ptr;

//! @brief The structure filled in by the plugin when registering the object.
//!
//! Register plugin related information to the plugin manager via the callback passed in by the plugin manager
typedef struct mgpf_register_params
{
    const MemeByte_t*  app_type;		//!< 
    mmint_t app_type_slen;				//!<
    mgpf_create_func_ptr  create_func;	//!< Create object callback provided by the plugin
    mgpf_destroy_func_ptr destroy_func;	//!< Destroy object callback provided by the plugin
} mgpf_register_params_t;

typedef MemeInteger_t mgpf_register_obj_func_t(
    mgpf_manage_ptr, const MemeByte_t * _obj_id, 
    mmint_t _id_slen, const struct mgpf_register_params *, mmint_t _stsize);
typedef mgpf_register_obj_func_t * mgpf_register_obj_func_ptr;

//! @brief The plugin provides its own information to the manager
typedef struct mgpf_build_info
{
    mgpf_version_t version;				//!< Plugin framework version used
    mgpf_ifacelang_e ifacelang;
    int32_t res1;                       //!< Reserved
    const MemeByte_t * build_date;		//!< Usually use __DATE__ to fill
    mmint_t build_date_slen;
    const MemeByte_t * build_time;		//!< Usually use __TIME__ to fill
    mmint_t build_time_slen;
} mgpf_build_info_t;

typedef MemeInteger_t mgpf_register_info_func_t(mgpf_manage_ptr, const mgpf_build_info_t *, mmint_t _stsize);
typedef mgpf_register_info_func_t * mgpf_register_info_func_ptr;

typedef MemeInteger_t mgpf_app_invoke_func_t(
    mgpf_app_ptr, const MemeByte_t * _service_name, mmint_t _name_slen, void * _service_params);
typedef mgpf_app_invoke_func_t * mgpf_app_invoke_func_ptr;

typedef MemeInteger_t mgpf_manager_invoke_func_t(
    mgpf_manage_ptr, const MemeByte_t * _service_name, mmint_t _name_slen, void * _service_params);
typedef mgpf_manager_invoke_func_t * mgpf_manager_invoke_func_ptr;

typedef void mgpf_applog_func_t(mgpf_app_ptr, mgpf_loglvl_e, const MemeByte_t* _msg, mmint_t _msglen);
typedef mgpf_applog_func_t* mgpf_applog_func_ptr;

//! @brief Information provided by the manager
typedef struct mgpf_app_services
{
	mgpf_app_ptr app;
	mgpf_app_version_t version;                 
	mgpf_app_invoke_func_ptr invoke_service;	//!< Invoke service callback provided by the manager
	mgpf_applog_func_ptr log_func;              //!< Log callback provided by the manager

} mgpf_app_services_t;

typedef void mgpf_log_func_t(mgpf_manage_ptr, mgpf_loglvl_e, const MemeByte_t* _msg, mmint_t _msglen);
typedef mgpf_log_func_t* mgpf_log_func_ptr;

typedef struct mgpf_manage_services {

	mgpf_manage_ptr manage;
	mgpf_version_t version;					        //!< The version used by the platform framework
	mgpf_manager_invoke_func_ptr invoke_service;	//!< Current version not used
	mgpf_log_func_ptr log_func;

} mgpf_manage_services_t;

//! @brief The structure passed by the manager for use by the plugin
typedef struct mgpf_init_params
{
	mgpf_register_obj_func_ptr register_object;		    //!< Register object callback provided by the manager
	mgpf_register_info_func_ptr register_plugin_info;	//!< Register plugin information callback provided by the manager
	const struct mgpf_manage_services * manage_services;		//!< Manager provides its own information
} mgpf_init_params_t;

//! @brief Invoked once for every unload or pause event.
//! resume() reloads the plugin and runs its init function again, so a later
//! pause invokes the exit function again. The same unload or pause event never
//! invokes it twice; do not rely on a duplicate call as a fallback.
typedef MemeInteger_t mgpf_exit_func_t();
typedef mgpf_exit_func_t * mgpf_exit_func_ptr;

typedef MemeInteger_t mgpf_init_func_t(const mgpf_init_params_t*, mmint_t, mgpf_exit_func_ptr *);
typedef mgpf_init_func_t * mgpf_init_func_ptr;

#ifndef MGPF_PLUGIN_API
#	if !defined(MGPF_IMPORTS)
#		define MGPF_PLUGIN_API MGPF_EXTERN_C MEGO_SYMBOL__EXPORT
#	else
#		define MGPF_PLUGIN_API MGPF_EXTERN_C MEGO_SYMBOL__IMPORT
#	endif
#endif

//! @brief Plugin loading entrance
//! @param[in] _params Callbacks and information passed in by the manager
//! @param[in] _stsize mgpf_init_params Structure size, For compatibility
//! @param[out] _func Callback returned by the plugin, Called when the manager uninstalls the plugin
//! 
//! The function of the same name must be implemented by the plugin. 
//! The manager will look for the function with the same name when loading the dynamic library.
MGPF_PLUGIN_API
MemeInteger_t mgpf_init(const struct mgpf_init_params * _params, mmint_t _stsize, mgpf_exit_func_ptr * _func);

MGPF_EXTERN_C_SCOPE_ENDED

#endif // !MGPF_EXTERNAL_PLUGIN_H_INCLUDED
