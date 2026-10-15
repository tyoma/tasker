#pragma once

#include "continuation.h"

#include <mt/mutex.h>
#include <vector>

namespace tasker
{
	template <typename T>
	class shared_task_node : public continuation<T>
	{
	public:
		using continuation_ptr = typename continuation<const T>::ptr;

	public:
		void then(continuation_ptr &&continuation_);

	private:
		virtual void begin(const std::shared_ptr<T> &value) override;

	private:
		mt::mutex _mtx;
		std::shared_ptr<const T> _value;
		std::vector<continuation_ptr> _continuations;
	};



	template <typename T>
	inline void shared_task_node<T>::then(continuation_ptr &&continuation_)
	{
		for (mt::lock_guard<mt::mutex> l(_mtx); !_value; )
			return _continuations.emplace_back(continuation_);
		continuation_->begin(_value);
	}

	template <typename T>
	inline void shared_task_node<T>::begin(const std::shared_ptr<T> &value)
	{
		{
			mt::lock_guard<mt::mutex> l(_mtx);

			_value = value;
		}

		for (auto &c : _continuations)
			c->begin(_value);
		_continuations.clear();
	}
}
