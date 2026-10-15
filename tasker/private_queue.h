#pragma once

#include "lifetime.h"

#include <functional>
#include <mt/chrono.h>

namespace tasker
{
	struct queue;

	class private_queue
	{
	public:
		explicit private_queue(queue &apartment_queue);
		~private_queue();

		void schedule(std::function<void ()> &&task, mt::milliseconds defer_by = mt::milliseconds(0));

	private:
		private_queue(const private_queue &other);
		void operator =(const private_queue &rhs);

	private:
		queue &_apartment_queue;
		const std::shared_ptr<lifetime> _lifetime;
	};
}
