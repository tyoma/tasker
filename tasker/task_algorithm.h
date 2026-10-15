#pragma once

#include "shared_task.h"

#include <mt/atomic.h>
#include <tuple>

namespace tasker
{
	namespace detail
	{
		template <typename ResultT, typename CallbackT, typename... TaskT>
		class when_all_completion : public task_node<ResultT>
		{
		public:
			when_all_completion(CallbackT &&callback, queue &continue_on)
				: _callback(std::forward<CallbackT>(callback)), _continue_on(continue_on), _remaining(sizeof...(TaskT))
			{	}

			template <std::size_t I, typename T2>
			void set_result(T2 &&result)
			{
				std::get<I>(_result) = std::forward<T2>(result);
				if (1 == _remaining.fetch_add(-1, mt::memory_order_acq_rel))
				{
					auto self = std::static_pointer_cast<when_all_completion>(this->shared_from_this());

					_continue_on.schedule([self] { self->complete(); });
				}
			}

		private:
			void complete()
			{
				auto callback = [this] {
					return invoke(typename make_index_sequence<sizeof...(TaskT)>::type());
				};

				forward_result<tasker::task_node>(*this, callback);
			}

			template <std::size_t... I>
			ResultT invoke(index_sequence<I...>)
			{	return _callback(std::move(std::get<I>(_result))...);	}

		private:
			CallbackT _callback;
			queue &_continue_on;
			std::tuple<async_result<task_type_t<decay_t<TaskT>>>...> _result;
			mt::atomic<int> _remaining;
		};

		template <typename StateT, typename... TaskT, std::size_t... I>
		inline void subscribe_when_all(const std::shared_ptr<StateT> &state, index_sequence<I...>,
			TaskT &&...tasks)
		{
			int unused[] = { 0, (std::forward<TaskT>(tasks).then([state] (decayed_task_arg_t<TaskT> result) {
				state->template set_result<I>(std::forward<decayed_task_arg_t<TaskT>>(result));
			}, immediate), 0)... };

			(void)unused;
		}
	}

	template <typename F, typename... TaskT>
	inline task<typename detail::invoke_result_t<F, detail::decayed_task_arg_t<TaskT>...>> when_all(F &&callback,
		queue &queue_, TaskT &&...tasks)
	{
		typedef detail::invoke_result_t<F, detail::decayed_task_arg_t<TaskT>...> result_type;
		typedef detail::when_all_completion<result_type, F, TaskT...> state_type;

		auto completion = std::make_shared<state_type>(std::forward<F>(callback), queue_);

		detail::subscribe_when_all(completion, typename detail::make_index_sequence<sizeof...(TaskT)>::type(),
			std::forward<TaskT>(tasks)...);
		return completion;
	}
}
