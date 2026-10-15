#include <tasker/private_queue.h>

#include <tasker/scheduler.h>

using namespace std;

namespace tasker
{
	private_queue::private_queue(queue &apartment_queue)
		: _apartment_queue(apartment_queue), _lifetime(make_lifetime())
	{	}

	private_queue::~private_queue()
	{	_lifetime->end();	}

	void private_queue::schedule(function<void ()> &&task, mt::milliseconds defer_by)
	{
		auto l = _lifetime;
		function<void ()> captured([task, l] {
			l->try_if_alive(task);
		});

		task = function<void ()>();
		_apartment_queue.schedule(std::move(captured), defer_by);
	}
}
