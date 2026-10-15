#pragma once

#include <cstddef>

namespace tasker
{
	template <typename T>
	class async_result;

	template <typename T>
	class shared_task;

	template <typename T>
	class task;

	namespace detail
	{
		template <typename T>
		struct decay
		{	typedef T type;	};

		template <typename T>
		struct decay<T&>
		{	typedef typename decay<T>::type type;	};

		template <typename T>
		struct decay<T&&>
		{	typedef typename decay<T>::type type;	};

		template <typename T>
		struct decay<const T>
		{	typedef typename decay<T>::type type;	};

		template <typename T>
		using decay_t = typename decay<T>::type;


		template <typename T>
		struct unwrapped_result
		{	typedef void type;	};

		template <typename T>
		struct unwrapped_result< shared_task<T> >
		{	typedef T type;	};

		template <typename T>
		struct unwrapped_result< task<T> >
		{	typedef T type;	};

		template <class T>
		using unwrapped_result_t = typename unwrapped_result<T>::type;


		template <typename TaskT>
		struct task_arg;

		template <typename T>
		struct task_arg<task<T>>
		{	typedef async_result<T> &&type;	};

		template <typename T>
		struct task_arg<shared_task<T>>
		{	typedef const async_result<T> &type;	};

		template <typename TaskT>
		using task_arg_t = typename task_arg<TaskT>::type;

		template <typename TaskT>
		using decayed_task_arg_t = typename task_arg<decay_t<TaskT>>::type;


		template <typename TaskT>
		struct task_type;

		template <typename T>
		struct task_type<task<T>>
		{	typedef T type;	};

		template <typename T>
		struct task_type<shared_task<T>>
		{	typedef T type;	};

		template <typename TaskT>
		using task_type_t = typename task_type<TaskT>::type;


		template <std::size_t... I>
		struct index_sequence
		{	};

		template <std::size_t N, std::size_t... I>
		struct make_index_sequence : make_index_sequence<N - 1, N - 1, I...>
		{	};

		template <std::size_t... I>
		struct make_index_sequence<0, I...>
		{	typedef index_sequence<I...> type;	};


		template <typename F, typename... ArgT>
		struct invoke_result
		{
			template <typename U>
			static U declval();

			typedef decltype(declval<F>()(declval<ArgT>()...)) type;
		};

		template <class F, class... ArgTypes>
		using invoke_result_t = typename invoke_result<F, ArgTypes...>::type;


		template <typename F, typename T>
		using continuation_task_t = task<invoke_result_t<F, async_result<T> &&>>;

		template <typename F, typename T>
		using sharing_continuation_task_t = task<invoke_result_t<F, const async_result<T> &>>;
	}
}
