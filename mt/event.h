#pragma once

#include "chrono.h"

#include <memory>

namespace mt
{
	class event
	{
	public:
		event(bool initial = false, bool auto_reset = true);
		event(event &&other);
		~event();

		void wait();
		bool wait(milliseconds timeout);
		void set();
		void reset();

	private:
		class impl;

	private:
		std::unique_ptr<impl> _impl;
	};
}
