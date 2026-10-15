#pragma once

#include <functional>
#include <memory>
#include <mt/chrono.h>
#include <stdexcept>

namespace tasker
{
	struct queue
	{
		typedef std::function<mt::milliseconds ()> clock;

		virtual void schedule(std::function<void ()> &&task, mt::milliseconds defer_by = mt::milliseconds(0)) = 0;

	protected:
		virtual ~queue() {	}
	};

	struct serial_queue : queue
	{
	};


	static struct : queue
	{
		virtual void schedule(std::function<void ()> &&task, mt::milliseconds defer_by)
		{
			if (defer_by.count()) 
				throw std::logic_error("cannot execute a deferred task immediately");
			task();
		}
	} immediate;
}
