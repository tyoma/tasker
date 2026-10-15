#pragma once

#include <functional>

namespace mt
{
	struct thread_callbacks
	{
		typedef std::function<void () /*throw()*/> atexit_t;

		virtual void at_thread_exit(const atexit_t &handler) = 0;
	};



	thread_callbacks &get_thread_callbacks();
}
