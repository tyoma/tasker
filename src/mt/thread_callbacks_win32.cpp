#include <mt/thread_callbacks.h>

#include <mt/mutex.h>
#include <mt/tls.h>

#include <list>
#include <vector>
#include <windows.h>

using namespace std;

namespace mt
{
	class thread_callbacks_impl : public thread_callbacks
	{
	public:
		void notify_thread_exit() throw();

		virtual void at_thread_exit(const atexit_t &handler);

	private:
		typedef vector<atexit_t> destructors_t;

	private:
		mt::mutex _mutex;
		list<destructors_t> _all_destructors;
		mt::tls<destructors_t> _thread_destructors;
	};



	void thread_callbacks_impl::notify_thread_exit() throw()
	{
		if (destructors_t *destructors = _thread_destructors.get())
		{
			while (!destructors->empty())
			{
				atexit_t d(destructors->back());

				destructors->pop_back();
				d();
			}
		}
	}

	void thread_callbacks_impl::at_thread_exit(const atexit_t &handler)
	{
		destructors_t *destructors = _thread_destructors.get();

		if (!destructors)
		{
			mt::lock_guard<mt::mutex> lock(_mutex);

			destructors = &*_all_destructors.insert(_all_destructors.end(), destructors_t());
			_thread_destructors.set(destructors);
		}
		destructors->push_back(handler);
	}


	thread_callbacks_impl &get_thread_callbacks_impl()
	{
		static thread_callbacks_impl callbacks;
		return callbacks;
	}

	thread_callbacks &get_thread_callbacks()
	{	return get_thread_callbacks_impl();	}
}

BOOL WINAPI DllMain(HINSTANCE /*hinstance*/, DWORD reason, LPVOID /*reserved*/)
{
	if (DLL_THREAD_DETACH == reason)
		mt::get_thread_callbacks_impl().notify_thread_exit();
	return TRUE;
}
