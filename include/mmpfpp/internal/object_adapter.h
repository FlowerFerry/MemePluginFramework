
#ifndef MMPFPP_INTERNAL_OBJECT_ADAPTER_H_INCLUDED
#define MMPFPP_INTERNAL_OBJECT_ADAPTER_H_INCLUDED

#include "mmpfpp/internal/iplugin.h"
#include <memepp/string.hpp>

#include <functional>
#include <type_traits>

namespace mmpfpp {
namespace internal {

	struct iobject_adapter
	{

		virtual ~iobject_adapter() {}

		virtual struct iplugin * create_adapt(void * _object, const std::function<mmpf_destroy_func_t> & _dfp) = 0;

		virtual memepp::string app_type() const = 0;

		inline virtual MemeInteger_t destroy_adapt(iplugin * _p)
		{
			if (_p)
				delete _p;
			return 0;
		}

	};

	template<typename T, typename U>
	struct object_adapter : public iobject_adapter
	{
        typedef T derive_adapter_t;

		virtual struct iplugin * create_adapt(void * _object, const std::function<mmpf_destroy_func_t> & _dfp)
		{
			return new T((U *)_object, _dfp);
		}
	};

	//! @brief Compile-time contract of an object factory: it must expose
	//! `static Factory& instance()`, and that instance is the only factory
	//! manager::create_object() accepts.
	template<typename _Ty, typename = void>
	struct factory_instance_traits : std::false_type {};

	template<typename _Ty>
	struct factory_instance_traits<_Ty, std::void_t<decltype(_Ty::instance())>>
		: std::is_same<decltype(_Ty::instance()), _Ty&> {};

	//! @brief Optional helper that provides the required instance() member.
	template<typename _Derived>
	struct singleton_factory
	{
		static _Derived& instance() noexcept
		{
			static _Derived value;
			return value;
		}
	};

}; // namespace internal
}; // namespace mmpfpp

#define MMPF_ADAPTERCLASS_MEMBER(ADAPTER, SRC) \
public: \
	ADAPTER(SRC* _obj, const std::function<mmpf_destroy_func_t>& _fn): \
		obj_(_obj), \
		func_(_fn) \
	{} \
	\
	virtual ~ADAPTER() { \
		if (func_) \
			func_(obj_); \
	} \
private: \
	SRC* obj_; \
	std::function<mmpf_destroy_func_t> func_;

#endif // !MMPFPP_INTERNAL_OBJECT_ADAPTER_H_INCLUDED
