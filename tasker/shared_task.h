#pragma once

#include "shared_task_node.h"
#include "task.h"

namespace tasker
{
	template <typename T>
	class shared_task
	{
	public:
		shared_task(const shared_task &other) = default;
		shared_task(shared_task &&other) = default;

		template <typename F>
		detail::sharing_continuation_task_t<F, T> then(F &&continuation_cb, queue &continue_on) const;

	private:
		shared_task(std::shared_ptr<shared_task_node<async_result<T>>> &&node);

	private:
		std::shared_ptr<shared_task_node<async_result<T>>> _node;

	private:
		friend class task<T>;
	};



	template <typename T>
	inline shared_task<T>::shared_task(std::shared_ptr<shared_task_node<async_result<T>>> &&node)
		: _node(std::move(node))
	{	}

	template <typename T>
	template <typename F>
	inline detail::sharing_continuation_task_t<F, T> shared_task<T>::then(F &&continuation_cb, queue &continue_on) const
	{
		auto c = std::make_shared<continuation_callback<F, const async_result<T>>>(std::forward<F>(continuation_cb),
			continue_on);

		_node->then(c);
		return c;
	}


	template <typename T>
	inline shared_task<T> task<T>::share() &&
	{
		auto shared_node = std::make_shared<shared_task_node<async_result<T>>>();
		auto self = std::move(_node);

		self->then(shared_node);
		return shared_node;
	}
}
