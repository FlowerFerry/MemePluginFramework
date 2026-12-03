
#ifndef MGPF_COMMON_H_INCLUDED
#define MGPF_COMMON_H_INCLUDED

#include "mego/predef/os/windows.h"
#include "mego/predef/symbol/export.h"
#include "mego/predef/symbol/import.h"

#ifndef MGPF_API
#	if defined(MGPF_OPTION__BUILD_SHARED)
#		define MGPF_API MEGO_SYMBOL__EXPORT
#	elif !defined(MGPF_OPTION__BUILD_STATIC)
#		define MGPF_API MEGO_SYMBOL__IMPORT
#	else
#		define MGPF_API
#	endif
#endif

#ifndef MGPF_EXTERN_C
#	ifdef __cplusplus
#		define MGPF_EXTERN_C extern "C"
#	else
#		define MGPF_EXTERN_C
#	endif
#endif

#ifndef MGPF_EXTERN_C_SCOPE_START
#	ifdef __cplusplus
#		define MGPF_EXTERN_C_SCOPE_START extern "C" {
#	else
#		define MGPF_EXTERN_C_SCOPE_START
#	endif
#endif

#ifndef MGPF_EXTERN_C_SCOPE_ENDED
#	ifdef __cplusplus
#		define MGPF_EXTERN_C_SCOPE_ENDED } // extern "C"
#	else
#		define MGPF_EXTERN_C_SCOPE_ENDED
#	endif
#endif

#ifndef MGPF_STDCALL
#	if MEGO_OS__WINDOWS__AVAILABLE
#		define MGPF_STDCALL __stdcall
#	else
#		define MGPF_STDCALL
#	endif
#endif



#endif // !MGPF_COMMON_H_INCLUDED
