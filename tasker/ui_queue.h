#pragma once

#include "scheduler.h"
#include "task_queue.h"

namespace tasker
{
	class ui_queue : public serial_queue
	{
	public:
		ui_queue(const clock &clock_);
		~ui_queue();

		virtual void schedule(std::function<void ()> &&task, mt::milliseconds defer_by) override;

		void stop();

	private:
		struct impl;

	private:
		std::shared_ptr<task_queue> _tasks;
		std::shared_ptr<impl> _impl;
	};
}
