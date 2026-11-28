/* This code is subject to the terms of the Mozilla Public License, v.2.0. http://mozilla.org/MPL/2.0/. */
#pragma once

#include "concurrentqueue/concurrentqueue.h"
#include <condition_variable>
#include <functional>
#include <list>
#include <mutex>
#include <new>
#include <thread>
#include <utility>

namespace turbo {
class thread_pool
{
public:
	thread_pool(unsigned numThreads = std::thread::hardware_concurrency());
	thread_pool(unsigned numThreads, unsigned producerLimit); // tries to limit size of queue
	~thread_pool();

	// Lifecycle operations must be called by the owning thread, not a worker.
	bool start();
	void stop();

	void execute(std::function<void()> fun);
	bool try_execute(std::function<void()> fun);
	size_t queued() const;

protected:
	void run();

	bool _running;
	unsigned _numThreads;
	std::list<std::thread> _threads;
	mutable std::mutex _mutex;
	std::condition_variable _work;
	size_t _pending;
	moodycamel::ConcurrentQueue< std::function<void()> > _queue;
};

inline thread_pool::thread_pool(unsigned numThreads)
    : _running(false), _numThreads(numThreads ? numThreads : 1), _pending(0), _queue()
{
}
inline thread_pool::thread_pool(unsigned numThreads, unsigned producerLimit)
    : _running(false), _numThreads(numThreads ? numThreads : 1), _pending(0), _queue(1, 0, producerLimit)
{
}

inline thread_pool::~thread_pool()
{
	stop();
}

inline bool thread_pool::start()
{
	{
		std::lock_guard<std::mutex> lock(_mutex);
		if (_running)
			return true;
		_running = true;
	}
	try
	{
		for (unsigned i = 0; i < _numThreads; ++i)
			_threads.emplace_back(&thread_pool::run, this);
	}
	catch (...)
	{
		stop();
		throw;
	}
	return true;
}

inline void thread_pool::stop()
{
	{
		std::lock_guard<std::mutex> lock(_mutex);
		_running = false;
	}
	_work.notify_all();
	for (auto& thread : _threads)
		if (thread.joinable())
			thread.join();
	_threads.clear();

	// stop discards work that has not started, including on a later restart.
	std::lock_guard<std::mutex> lock(_mutex);
	std::function<void()> fun;
	while (_queue.try_dequeue(fun)) {}
	_pending = 0;
}

inline void thread_pool::execute(std::function<void()> fun)
{
	{
		std::lock_guard<std::mutex> lock(_mutex);
		if (!_queue.enqueue(std::move(fun)))
			throw std::bad_alloc();
		++_pending;
	}
	_work.notify_one();
}

inline bool thread_pool::try_execute(std::function<void()> fun)
{
	{
		std::lock_guard<std::mutex> lock(_mutex);
		if (!_queue.try_enqueue(std::move(fun)))
			return false;
		++_pending;
	}
	_work.notify_one();
	return true;
}

inline size_t thread_pool::queued() const
{
	std::lock_guard<std::mutex> lock(_mutex);
	return _pending;
}

inline void thread_pool::run()
{
	for (;;)
	{
		std::function<void()> fun;
		{
			std::unique_lock<std::mutex> lock(_mutex);
			_work.wait(lock, [this] { return !_running || _pending != 0; });
			if (!_running)
				return;
			if (!_queue.try_dequeue(fun))
				continue;
			--_pending;
		}
		fun();
	}
}

} // namespace turbo
