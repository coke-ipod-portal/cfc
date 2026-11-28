#include "thread_pool.h"
#include <atomic>
#include <cassert>
#include <chrono>
#include <future>
#include <thread>

using namespace std::chrono_literals;

int main()
{
	// Work submitted before start must not depend on a later notification.
	{
		turbo::thread_pool pool(1);
		std::promise<void> done;
		auto future = done.get_future();
		pool.execute([&] { done.set_value(); });
		assert(pool.start());
		assert(future.wait_for(2s) == std::future_status::ready);
	}
	// Isolated submissions repeatedly exercise the transition to idle.
	{
		turbo::thread_pool pool(2);
		assert(pool.start());
		for (int i = 0; i < 1000; ++i)
		{
			std::promise<void> done;
			auto future = done.get_future();
			pool.execute([&] { done.set_value(); });
			assert(future.wait_for(2s) == std::future_status::ready);
		}
		assert(pool.queued() == 0);
	}
	// Stopping waits for in-flight work but discards queued work on restart.
	{
		turbo::thread_pool pool(1);
		std::promise<void> entered, release;
		auto enteredFuture = entered.get_future();
		auto releaseFuture = release.get_future();
		std::atomic<bool> stale{false};
		pool.start();
		pool.execute([&] { entered.set_value(); releaseFuture.wait(); });
		assert(enteredFuture.wait_for(2s) == std::future_status::ready);
		pool.execute([&] { stale = true; });
		std::thread stopper([&] { pool.stop(); });
		// The task may race with stop, but must not execute after a restart.
		release.set_value();
		stopper.join();
		bool ranBeforeRestart = stale.load();
		pool.start();
		std::promise<void> done;
		auto future = done.get_future();
		pool.execute([&] { done.set_value(); });
		assert(future.wait_for(2s) == std::future_status::ready);
		assert(stale.load() == ranBeforeRestart);
	}
	// hardware_concurrency is permitted to return zero.
	{
		turbo::thread_pool pool(0);
		std::promise<void> done;
		auto future = done.get_future();
		pool.start();
		pool.execute([&] { done.set_value(); });
		assert(future.wait_for(2s) == std::future_status::ready);
	}
}
