#include <tasker/shared_task_node.h>

#include "../test-helpers/helpers.h"

#include <ut/assert.h>
#include <ut/test.h>

using namespace std;

namespace tasker
{
	namespace tests
	{
		namespace
		{
			template <typename T, typename F>
			struct continuation_impl : continuation<const T>, F
			{
				continuation_impl(F &&from)
					: F(std::forward<F>(from))
				{	}

				virtual void begin(const shared_ptr<const T> &antecedent) override
				{	(*this)(*antecedent);	}
			};

			template <typename T, typename F>
			typename continuation<const T>::ptr make_continuation(F &&f)
			{	return make_shared<continuation_impl<T, F>>(std::forward<F>(f));	}
		}

		begin_test_suite( SharedTaskNodeTests )
			test( ContinuationsAttachedToIncompleteNodeAreHeld )
			{
				// INIT / ACT
				auto n1 = make_shared<shared_task_node<int>>();
				auto n2 = make_shared<shared_task_node<string>>();
				auto p1 = make_shared<bool>();
				auto p2 = make_shared<bool>();
				auto p3 = make_shared<bool>();

				// ACT
				n1->then(make_continuation<int>([p1] (const int &) {	}));
				n2->then(make_continuation<string>([p2] (const string &) {	}));
				n2->then(make_continuation<string>([p3] (const string &) {	}));

				// ASSERT
				assert_equal(2, p1.use_count());
				assert_equal(2, p2.use_count());
				assert_equal(2, p3.use_count());
			}


			test( MultipleContinuationsAreInvokedOnBegin )
			{
				// INIT
				auto n1 = make_shared<shared_task_node<int>>();
				continuation<int> &cn1 = *n1;
				auto n2 = make_shared<shared_task_node<string>>();
				continuation<string> &cn2 = *n2;
				vector<int> ilog;
				vector<string> slog;

				n1->then(make_continuation<int>([&] (const int &v) {	ilog.push_back(v);	}));
				n1->then(make_continuation<int>([&] (const int &v) {	ilog.push_back(v * 2);	}));
				n1->then(make_continuation<int>([&] (const int &v) {	ilog.push_back(v * 3);	}));
				n2->then(make_continuation<string>([&] (const string &v) {	slog.push_back(v);	}));

				// ACT
				cn1.begin(make_shared<int>(123));
				cn2.begin(make_shared<string>("lorem IPSUM amet DOLOR"));

				// ASSERT
				assert_equivalent(plural + 123 + 246 + 369, ilog);
				assert_equivalent(plural + string("lorem IPSUM amet DOLOR"), slog);
			}


			test( StoredContinuationIsReleasedAfterInvocation )
			{
				// INIT
				auto n = make_shared<shared_task_node<int>>();
				continuation<int> &cn = *n;
				auto p = make_shared<bool>();

				n->then(make_continuation<int>([p] (const int &) {	assert_equal(2, p.use_count());	}));

				// ACT
				cn.begin(make_shared<int>(123));

				// ASSERT
				assert_equal(1, p.use_count());
			}


			test( ContinuationIsInvokedImmediatelyIfResultWasSet )
			{
				// INIT
				auto n1 = make_shared<shared_task_node<int>>();
				continuation<int> &cn1 = *n1;
				auto n2 = make_shared<shared_task_node<int>>();
				continuation<int> &cn2 = *n2;
				vector<int> ilog;
				auto p = make_shared<bool>();

				cn1.begin(make_shared<int>(123));
				cn2.begin(make_shared<int>(17));

				// ACT
				n1->then(make_continuation<int>([&, p] (const int& v) {	ilog.push_back(v);	}));

				// ASSERT
				assert_equivalent(plural + 123, ilog);

				// ACT
				n1->then(make_continuation<int>([&, p] (const int& v) {	ilog.push_back(v);	}));
				n2->then(make_continuation<int>([&, p] (const int& v) {	ilog.push_back(v);	}));

				// ASSERT
				assert_equivalent(plural + 123 + 123 + 17, ilog);
				assert_equal(1, p.use_count());
			}
		end_test_suite
	}
}
