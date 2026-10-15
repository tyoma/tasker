#pragma once

#include "continuation_callback.h"

#include <utility>

namespace tasker
{
	template <typename T>
	class task
	{
	public:
		template <typename PtrT>
		task(PtrT &&node);
		task(task &&other) = default;

		template <typename F>
		detail::continuation_task_t<F, T> then(F &&continuation_cb, queue &continue_on) &&;
		task<detail::unwrapped_result_t<T>> unwrap() &&;
		shared_task<T> share() &&;

	private:
		typename task_node<T>::ptr _node;
	};



	template <typename T>
	template <typename PtrT>
	inline task<T>::task(PtrT &&node)
		: _node(std::forward<PtrT>(node))
	{	}

	template <typename T>
	template <typename F>
	inline detail::continuation_task_t<F, T> task<T>::then(F &&continuation_cb, queue &continue_on) &&
	{
		auto c = std::make_shared<continuation_callback<F, async_result<T>>>(std::forward<F>(continuation_cb), continue_on);
		auto antecedent = std::move(_node);

		antecedent->then(c);
		return c;
	}

	template <typename T>
	inline task<detail::unwrapped_result_t<T>> task<T>::unwrap() &&
	{
		using U = detail::unwrapped_result_t<T>;

		auto c = std::make_shared<task_node<U>>();

		std::move(*this).then([c] (async_result<T> &&rr) {
			trap_exception(*c, [&c, &rr] {
				std::move(*rr).then([c] (async_result<U> &&r) {
					forward_result<tasker::task_node>(*c, [&] {	return *std::move(r);	});
				}, immediate);
			});
		}, immediate);
		return c;
	}


	template <typename F>
	inline task<detail::invoke_result_t<F>> schedule_task(F &&task_callback, queue &run_on)
	{
		struct task_root : task_node<detail::invoke_result_t<F>>
		{
			task_root(F &&from)
				: callback(std::forward<F>(from))
			{	}

			F callback;
		};

		auto r = std::make_shared<task_root>(std::forward<F>(task_callback));

		run_on.schedule([r] {	forward_result<tasker::task_node>(*r, r->callback);	});
		return r;
	}
}
