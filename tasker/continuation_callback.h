#pragma once

#include "task_node.h"
#include "type_traits.h"
#include "scheduler.h"

namespace tasker
{
	template <typename CallbackT, typename ArgT>
	struct continuation_callback : task_node<detail::invoke_result_t<CallbackT, ArgT &&>>, continuation<ArgT>
	{
		template <typename F>
		continuation_callback(F &&callback, queue &continue_on)
			: _callback(std::forward<F>(callback)), _continue_on(continue_on)
		{	}

	private:
		virtual void begin(const std::shared_ptr<ArgT> &antecedent_result) override
		{
			auto self = std::static_pointer_cast<continuation_callback>(this->shared_from_this());

			_continue_on.schedule([antecedent_result, self] {
				forward_result<tasker::task_node>(*self, self->_callback, std::move(*antecedent_result));
			});
		}

	private:
		CallbackT _callback;
		queue &_continue_on;
	};
}
