#pragma once

#include "scheduler.h"
#include "task_queue.h"

#include <mt/thread.h>

namespace tasker
{
	class thread_queue : public serial_queue
	{
	public:
		thread_queue(const clock &clock_);
		~thread_queue();

		virtual void schedule(std::function<void ()> &&task, mt::milliseconds defer_by) override;

	private:
		void run();

	private:
		task_queue _underlying;
		bool _stop_requested;
		mt::thread _thread;
	};
}
