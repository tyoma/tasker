#pragma once

#include "exception.h"
#include "lifetime.h"
#include "task.h"
#include "task_algorithm.h"
#include "type_traits.h"

#include <tuple>

namespace tasker
{
	const struct
	{
		template <typename C>
		task<detail::invoke_result_t<C>> operator >>(std::tuple<C &&, queue &> &&continuation) const
		{	return schedule_task(std::forward<C>(std::get<0>(continuation)), std::get<1>(continuation));	}
	} go;

	const struct unwrap_t
	{
	} unwrap;

	template <typename F, typename E>
	struct protected_call
	{
		template <typename... T>
		detail::invoke_result_t<F, T &&...> operator ()(T &&...args)
		{
			return lifetime->if_alive(underlying, [] {
				return callback_dead_exception();
			}, std::forward<T>(args)...);
		}

		F underlying;
		std::shared_ptr<basic_lifetime<E>> lifetime;
	};

	template <typename C>
	inline std::tuple<C &&, queue &> next(C &&callback, queue &execute_on)
	{	return std::tuple<C&&, queue&>(std::forward<C>(callback), execute_on);	}

	template <typename C>
	inline std::tuple<C &&, queue &> operator /(C &&callback, queue &execute_on)
	{	return next(std::forward<C>(callback), execute_on);	}

	template <typename C, typename E>
	inline protected_call<C, E> operator /(C &&callback, const std::shared_ptr<basic_lifetime<E>> &lifetime_)
	{	return protected_call<C, E> {	std::forward<C>(callback), lifetime_ };	}

	template <typename T, typename C>
	inline task<detail::invoke_result_t<C, async_result<T> &&>> operator >>(task<T> &&lhs,
		std::tuple<C &&, queue &> &&continuation)
	{	return std::move(lhs).then(std::forward<C>(std::get<0>(continuation)), std::get<1>(continuation));	}

	template <typename T>
	inline task<T> operator >>(task<task<T>> &&lhs, unwrap_t)
	{	return std::move(lhs).unwrap();	}

	namespace detail
	{
		template <typename C, typename... TaskT, std::size_t... I>
		inline task<invoke_result_t<C, decayed_task_arg_t<TaskT> ...>> when_all(std::tuple<TaskT ...> &&tasks,
			std::tuple<C &&, queue &> &&continuation, index_sequence<I...>)
		{
			return when_all(std::forward<C>(std::get<0>(continuation)), std::get<1>(continuation),
				std::move(std::get<I>(tasks))...);
		}
	}

	template <typename C, typename... TaskT>
	inline task<detail::invoke_result_t<C, detail::decayed_task_arg_t<TaskT> ...>> operator >>(std::tuple<TaskT &&...> &&lhs,
		std::tuple<C &&, queue &> &&continuation)
	{
		return detail::when_all(std::move(lhs), std::move(continuation),
			typename detail::make_index_sequence<sizeof...(TaskT)>::type());
	}

	template <typename T1, typename T2>
	inline std::tuple<task<T1> &&, task<T2> &&> operator &(task<T1> &&lhs, task<T2> &&rhs)
	{	return { std::move(lhs), std::move(rhs) };	}

	template <typename T1, typename... T2>
	inline std::tuple<task<T1> &&, T2 ...> operator &(task<T1> &&lhs, std::tuple<T2 ...> &&rhs)
	{	return std::tuple_cat(std::tuple<task<T1> &&>(std::move(lhs)), std::move(rhs));	}

	template <typename... T1, typename T2>
	inline std::tuple<T1 ..., task<T2> &&> operator &(std::tuple<T1 ...> &&lhs, task<T2> &&rhs)
	{	return std::tuple_cat(std::move(lhs), std::tuple<task<T2> &&>(std::move(rhs)));	}
}
