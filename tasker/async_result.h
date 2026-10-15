#pragma once

#include <functional>
#include <stdexcept>

namespace tasker
{
	enum async_state {	async_in_progress, async_completed, async_faulted,	};

	template <typename T>
	class async_result
	{
	public:
		async_result();
		~async_result();

		async_state state() const;

		void operator =(const async_result &rhs);
		void operator =(async_result &&rhs);

		void set(T &&from);
		void fail(std::exception_ptr &&exception);

		const T &operator *() const;
		T &&operator *();

	protected:
		void assert_empty() const;
		void assert_readable() const;

	private:
		async_result(const async_result &other);

		template <typename U>
		const U &as() const;

		template <typename U>
		U &as();

	private:
		char _buffer[sizeof(T) > sizeof(std::exception_ptr) ? sizeof(T) : sizeof(std::exception_ptr)];

	protected:
		async_state _state;
	};

	template <>
	class async_result<void> : async_result<short>
	{
	public:
		using async_result<short>::state;
		void set();
		using async_result<short>::fail;

		void operator *() const;
	};



	template <typename T>
	inline async_result<T>::async_result()
		: _state(async_in_progress)
	{	}

	template <typename T>
	inline async_result<T>::~async_result()
	{
		if (async_completed == _state)
			as<T>().~T();
		else if (async_faulted == _state)
			as<std::exception_ptr>().~exception_ptr();
	}

	template <typename T>
	inline async_state async_result<T>::state() const
	{	return _state;	}

	template <typename T>
	inline void async_result<T>::operator =(const async_result &rhs)
	{
		assert_empty();
		if (async_completed == rhs._state)
			new(_buffer) T(*rhs);
		else if (async_faulted == rhs._state)
			new(_buffer) std::exception_ptr(rhs.as<std::exception_ptr>());
		_state = rhs._state;
	}

	template <typename T>
	inline void async_result<T>::operator =(async_result &&rhs)
	{
		assert_empty();
		if (async_completed == rhs._state)
			new(_buffer) T(std::move(*rhs));
		else if (async_faulted == rhs._state)
			new(_buffer) std::exception_ptr(std::move(rhs.as<std::exception_ptr>()));
		_state = rhs._state;
	}

	template <typename T>
	inline void async_result<T>::set(T &&from)
	{
		assert_empty();
		new(_buffer) T(std::forward<T>(from));
		_state = async_completed;
	}

	template <typename T>
	inline void async_result<T>::fail(std::exception_ptr &&exception)
	{
		assert_empty();
		new(_buffer) std::exception_ptr(std::forward<std::exception_ptr>(exception));
		_state = async_faulted;
	}

	template <typename T>
	inline const T &async_result<T>::operator *() const
	{
		assert_readable();
		return as<T>();
	}

	template <typename T>
	inline T &&async_result<T>::operator *()
	{
		assert_readable();
		return std::move(as<T>());
	}

	template <typename T>
	inline void async_result<T>::assert_empty() const
	{
		if (async_in_progress != _state)
			throw std::logic_error("a value/exception has already been set");
	}

	template <typename T>
	inline void async_result<T>::assert_readable() const
	{
		if (async_in_progress == _state)
			throw std::logic_error("cannot dereference as no value has been set");
		else if (async_faulted == _state)
			std::rethrow_exception(*static_cast<const std::exception_ptr *>(static_cast<const void *>(_buffer)));
	}

	template <typename T>
	template <typename U>
	inline const U &async_result<T>::as() const
	{	return *static_cast<const U *>(static_cast<const void *>(_buffer));	}

	template <typename T>
	template <typename U>
	inline U &async_result<T>::as()
	{	return *static_cast<U *>(static_cast<void *>(_buffer));	}



	inline void async_result<void>::set()
	{	
		assert_empty();
		_state = async_completed;
	}

	inline void async_result<void>::operator *() const
	{	assert_readable();	}
}
