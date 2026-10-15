#include <tasker/shared_task.h>

#include "mocks.h"

#include <ut/assert.h>
#include <ut/test.h>

using namespace std;

namespace tasker
{
	namespace tests
	{
		begin_test_suite( TaskSharingTests )
			mocks::queue queues[2];

			test( SharingATaskAllowsForMultipleContinuationsToBeAttached )
			{
				// INIT / ACT
				auto shared1 = schedule_task([] {	return 17;	}, queues[0]).share();
				auto shared2 = schedule_task([] {	return string("lorem ipsum");	}, queues[1]).share();

				// ACT / ASSERT (no exceptions / compiler errors)
				shared1
					.then([] (const async_result<int> &) {	}, queues[0])
					.then([] (async_result<void> &&) {	}, queues[0]);
				shared1.then([] (const async_result<int> &) {	}, queues[0]);
				shared2.then([] (const async_result<string>	&) {	}, queues[1]);
				shared2.then([] (const async_result<string>	&) {	}, queues[1]);
				shared2
					.then([] (const async_result<string>	&) {	return 17.1;	}, queues[1])
					.then([] (async_result<double> &&) {	}, queues[1]);
			}


			test( ContinuationIsScheduledOnItsQueueWhenNodeCompletes )
			{
				// INIT
				auto node = make_shared<task_node<int>>();
				auto shared = task<int>(node).share();
				auto obtained = 0;

				shared.then([&] (const async_result<int> &r) {	obtained = *r;	}, queues[1]);

				// ASSERT
				assert_is_empty(queues[0].tasks);
				assert_is_empty(queues[1].tasks);
				assert_equal(0, obtained);

				// ACT
				node->set(31);

				// ASSERT
				assert_is_empty(queues[0].tasks);
				assert_equal(1u, queues[1].tasks.size());
				assert_equal(0, obtained);

				// ACT
				queues[1].run_one();

				// ASSERT
				assert_equal(31, obtained);
				assert_is_empty(queues[1].tasks);
			}


			test( ContinuationRegisteredAfterCompletionIsScheduled )
			{
				// INIT
				auto node = make_shared<task_node<int>>();
				auto shared = task<int>(node).share();
				auto obtained = 0;

				node->set(47);

				// ACT
				shared.then([&] (const async_result<int> &r) {	obtained = *r;	}, queues[0]);

				// ASSERT
				assert_equal(1u, queues[0].tasks.size());
				assert_equal(0, obtained);

				// ACT
				queues[0].run_one();

				// ASSERT
				assert_equal(47, obtained);
				assert_is_empty(queues[0].tasks);
			}


			test( MultipleContinuationsReceiveTheSameMoveOnlyValue )
			{
				// INIT
				auto node = make_shared<task_node<unique_ptr<int>>>();
				const auto shared = task<unique_ptr<int>>(node).share();
				const int *first = nullptr, *second = nullptr;

				shared.then([&] (const async_result<unique_ptr<int>> &r) {	first = (*r).get();	}, queues[0]);
				shared.then([&] (const async_result<unique_ptr<int>> &r) {	second = (*r).get();	}, queues[1]);

				// ACT
				node->set(unique_ptr<int>(new int(73)));

				// ASSERT
				assert_equal(1u, queues[0].tasks.size());
				assert_equal(1u, queues[1].tasks.size());

				// ACT
				queues[1].run_one();
				queues[0].run_one();

				// ASSERT
				assert_is_true(first != nullptr);
				assert_is_true(first == second);
				assert_equal(73, *first);
			}


			test( CopiesKeepTheNodeAliveAndAcceptContinuations )
			{
				// INIT
				auto shared = [&] {
					auto node = make_shared<task_node<int>>();
					auto original = task<int>(node).share();
					shared_task<int> copy(original);

					node->set(53);
					return copy;
				}();
				auto obtained = 0;

				// ACT
				shared.then([&] (const async_result<int> &r) {	obtained = *r;	}, queues[0]);

				// ASSERT
				assert_equal(1u, queues[0].tasks.size());

				// ACT
				queues[0].run_one();

				// ASSERT
				assert_equal(53, obtained);
			}


			test( AntecedentExceptionIsDeliveredToContinuation )
			{
				// INIT
				auto node = make_shared<task_node<int>>();
				auto shared = task<int>(node).share();
				auto caught = 0;

				shared.then([&] (const async_result<int> &r) {
					try
					{
						*r;
					}
					catch (int value)
					{
						caught = value;
					}
				}, queues[0]);

				// ACT
				node->fail(19);

				// ASSERT
				assert_equal(1u, queues[0].tasks.size());

				// ACT
				queues[0].run_one();

				// ASSERT
				assert_equal(19, caught);
			}


			test( VoidResultIsDeliveredToContinuation )
			{
				// INIT
				auto node = make_shared<task_node<void>>();
				auto shared = task<void>(node).share();
				auto called = false;

				shared.then([&] (const async_result<void> &r) {	*r; called = true;	}, queues[0]);

				// ACT
				node->set();

				// ASSERT
				assert_equal(1u, queues[0].tasks.size());

				// ACT
				queues[0].run_one();

				// ASSERT
				assert_is_true(called);
			}


			test( ContinuationReturnsATaskWithItsResult )
			{
				// INIT
				auto node = make_shared<task_node<int>>();
				auto shared = task<int>(node).share();
				auto obtained = 0;

				shared
					.then([] (const async_result<int> &r) {	return *r * 2;	}, queues[0])
					.then([&] (async_result<int> &&r) {	obtained = *r;	}, queues[1]);

				// ACT
				node->set(29);

				// ASSERT
				assert_equal(1u, queues[0].tasks.size());

				// ACT
				queues[0].run_one();

				// ASSERT
				assert_equal(1u, queues[1].tasks.size());
				assert_equal(0, obtained);

				// ACT
				queues[1].run_one();

				// ASSERT
				assert_equal(58, obtained);
			}


			test( ContinuationExceptionIsDeliveredThroughReturnedTask )
			{
				// INIT
				auto node = make_shared<task_node<int>>();
				auto shared = task<int>(node).share();
				auto caught = 0;

				shared
					.then([] (const async_result<int> &) -> int {	throw 23;	}, queues[0])
					.then([&] (async_result<int> &&r) {
						try
						{
							*r;
						}
						catch (int value)
						{
							caught = value;
						}
					}, queues[1]);

				// ACT
				node->set(1);

				// ASSERT
				assert_equal(1u, queues[0].tasks.size());

				// ACT
				queues[0].run_one();

				// ASSERT
				assert_equal(1u, queues[1].tasks.size());

				// ACT
				queues[1].run_one();

				// ASSERT
				assert_equal(23, caught);
			}
		end_test_suite
	}
}
