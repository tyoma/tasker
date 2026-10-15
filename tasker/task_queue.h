#pragma once

#include <functional>
#include <mt/event.h>
#include <mt/mutex.h>
#include <queue>
#include <utility>

namespace tasker
{
	class task_queue
	{
	public:
		typedef std::function<mt::milliseconds ()> clock;
		typedef std::pair<mt::milliseconds /*execute in*/, bool /*valid*/> wake_up;

	public:
		task_queue(const clock &clock_);

		wake_up schedule(std::function<void ()> &&task, mt::milliseconds defer_by = mt::milliseconds(0));
		wake_up execute_ready(mt::milliseconds max_duration);
		void wait();
		void stop();

	private:
		struct deadlined_task
		{
			std::function<void ()> task;
			mt::milliseconds deadline;
			unsigned long long order;

			bool operator <(const deadlined_task &rhs) const;
		};

	private:
		std::priority_queue<deadlined_task> _tasks;
		clock _clock;
		mt::event _ready;
		mt::mutex _mutex;
		unsigned long long _order;
		bool _omit_notify, _stopped;
	};
}
