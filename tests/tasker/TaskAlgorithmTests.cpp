#include <tasker/task_algorithm.h>

#include "mocks.h"

#include <ut/assert.h>
#include <ut/test.h>

using namespace std;

namespace tasker
{
	namespace tests
	{
		begin_test_suite( TaskAlgorithmWhenAllTests )
			template <typename T>
			static task<T> from_node(const shared_ptr<task_node<T>> &from)
			{	return task<T>(from);	}

			test( ContinuationIsScheduledImmediatellyForSingleAntecedent )
			{
				// INIT
				mocks::queue q;
				const auto t_void = make_shared<task_node<void>>();
				const auto t_int = make_shared<task_node<int>>();
				const auto t_string = make_shared<task_node<string>>();
				auto invoked = false;

				// INIT / ACT
				task<string> t1 = when_all([&] (async_result<void> &&/*r*/) {
					invoked = true;
					return string();
				}, q, from_node(t_void));
				task<void> t2 = when_all([&] (async_result<int> &&/*r*/) {
					invoked = true;
				}, q, from_node(t_int));
				task<int> t3 = when_all([&] (async_result<string> &&/*r*/) {
					invoked = true;
					return 123;
				}, q, from_node(t_string));

				// ACT
				t_void->set();

				// ASSERT
				assert_equal(1u, q.tasks.size());

				// ACT
				t_int->set(3141);
				t_string->set("lorem ipsum");

				// ASSERT
				assert_equal(3u, q.tasks.size());
				assert_is_false(invoked);
			}


			test( ContinuationIsExecutedWithExpectedResult )
			{
				// INIT
				mocks::queue q;
				const auto t_int = make_shared<task_node<int>>();
				const auto t_string = make_shared<task_node<string>>();
				int iresult = 0;
				string sresult;

				auto t1 = when_all([&] (async_result<int> &&r) {
					iresult = *r;
				}, q, from_node(t_int));
				auto t2 = when_all([&] (async_result<string> &&r) {
					sresult = *r;
					return 123;
				}, q, from_node(t_string));
				t_int->set(314159);
				t_string->set("lorem ipsum");

				// ACT
				q.run_one();
				q.run_one();

				// ASSERT
				assert_equal(314159, iresult);
				assert_equal("lorem ipsum", sresult);
				assert_equal(0u, q.tasks.size());

				// ACT
				std::move(t2).then([&] (const async_result<int> &r) {	iresult = *r;	}, immediate);

				// ASSERT
				assert_equal(123, iresult);
			}


			test( ContinuationIsOnlyScheduledWhenAllAntecedentTasksAreComplete )
			{
				// INIT
				mocks::queue q;
				const auto t_void = make_shared<task_node<void>>();
				const auto t_int = make_shared<task_node<unique_ptr<int>>>();
				const auto t_string = make_shared<task_node<string>>();
				auto invoked = false;
				unique_ptr<int> iresult;
				string sresult;

				// INIT / ACT
				task<string> t1 = when_all([&] (async_result<void> &&r1, async_result<unique_ptr<int>> &&r2, async_result<string> &&r3) {
					invoked = true;
					*r1;
					iresult = std::move(*r2);
					sresult = *r3;
					return string("lorem ipsum amet dolor");
				}, q, from_node(t_void), from_node(t_int), from_node(t_string));

				// ACT
				t_void->set();
				t_string->set("Lorem ipsum");

				// ASSERT
				assert_equal(0u, q.tasks.size());

				// ACT
				t_int->set(unique_ptr<int>(new int(314)));

				// ASSERT
				assert_equal(1u, q.tasks.size());
				assert_is_false(invoked);

				// ACT
				q.run_one();

				// ASSERT
				assert_is_empty(q.tasks);
				assert_is_true(invoked);
				assert_equal(314, *iresult);
				assert_equal("Lorem ipsum", sresult);
			}


			test( SharedTasksCanBeMixedWithMoveOnlyTasks )
			{
				// INIT
				mocks::queue q;
				const auto t_shared_int = make_shared<task_node<int>>();
				const auto t_unique_ptr = make_shared<task_node<unique_ptr<int>>>();
				const auto t_shared_void = make_shared<task_node<void>>();
				const auto t_string = make_shared<task_node<string>>();
				auto s1 = from_node(t_shared_int).share();
				auto s2 = from_node(t_shared_void).share();
				auto u1 = from_node(t_unique_ptr);
				auto invoked = false;
				int shared_iresult = 0;
				int other_shared_iresult = 0;
				unique_ptr<int> moved_iresult;
				string sresult;

				// INIT / ACT
				task<string> t = when_all([&] (const async_result<int> &r1, async_result<unique_ptr<int>> &&r2,
					const async_result<void> &r3, async_result<string> &&r4) {
					invoked = true;
					shared_iresult = *r1;
					moved_iresult = std::move(*r2);
					*r3;
					sresult = std::move(*r4);
					return string("mixed");
				}, q, s1, std::move(u1), s2, from_node(t_string));

				s1.then([&] (const async_result<int> &r) {	other_shared_iresult = *r;	}, immediate);

				// ACT
				t_shared_int->set(42);
				t_shared_void->set();
				t_string->set("lorem ipsum");

				// ASSERT
				assert_equal(0u, q.tasks.size());
				assert_equal(42, other_shared_iresult);

				// ACT
				t_unique_ptr->set(unique_ptr<int>(new int(314)));

				// ASSERT
				assert_equal(1u, q.tasks.size());
				assert_is_false(invoked);

				// ACT
				q.run_one();

				// ASSERT
				assert_is_empty(q.tasks);
				assert_is_true(invoked);
				assert_equal(42, shared_iresult);
				assert_equal(314, *moved_iresult);
				assert_equal("lorem ipsum", sresult);
			}
		end_test_suite
	}
}