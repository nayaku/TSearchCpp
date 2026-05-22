#include "ThreadPool.h"

inline std::size_t default_thread_pool_size() noexcept
{
	std::size_t num_threads = std::thread::hardware_concurrency();
	num_threads = num_threads == 0 ? 1 : num_threads;
	return num_threads;
}

ThreadPool::ThreadPool(std::size_t numThreads)
	:_numThreads(numThreads)
{
	Start();
}

ThreadPool::~ThreadPool()
{
	WaitForCompletion();
}



void ThreadPool::Start()
{
	for (std::size_t i = 0; i < _numThreads; ++i)
	{
		_pool.emplace_back([this]()
			{
				while (true)
				{
					std::function<void()> task;
					{
						std::unique_lock<std::mutex> lock(_mutex);
						_cv.wait(lock, [this]() { return _stop || !_tasks.empty(); });
						if (_stop && _tasks.empty())
						{
							return; // 线程池已停止且没有任务，退出线程
						}
						task = std::move(_tasks.front());
						_tasks.pop();
					}
					task();
				}
			});
	}
}

void ThreadPool::WaitForCompletion()
{
	{
		std::unique_lock<std::mutex> lock(_mutex);
		_stop = true; // 设置停止标志，通知所有线程退出
	}
	_cv.notify_all();
	for (std::thread& thread : _pool)
	{
		if (thread.joinable())
		{
			thread.join();
		}
	}
	_pool.clear();
}
