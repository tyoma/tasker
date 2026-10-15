#include <tasker/thread_queue.h>

using namespace std;

namespace tasker
{
	thread_queue::thread_queue(const clock &clock_)
		: _underlying(clock_), _stop_requested(false), _thread([this] {	run();	})
	{	}

	thread_queue::~thread_queue()
	{
		_underlying.schedule([this] {	_stop_requested = true;	});
		_thread.join();
	}

	void thread_queue::schedule(function<void ()> &&task, mt::milliseconds defer_by)
	{	_underlying.schedule(std::move(task), defer_by);	}

	void thread_queue::run()
	{
		while (!_stop_requested)
		{
			_underlying.wait();
			_underlying.execute_ready(mt::milliseconds(10));
		}
	}
}
