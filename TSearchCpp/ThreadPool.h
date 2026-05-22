#pragma once
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <atomic>
#include <queue>
#include <vector>
#include <syncstream>
#include <functional>
inline std::size_t default_thread_pool_size() noexcept;
class ThreadPool
{
private:
	std::mutex _mutex;
	std::condition_variable _cv;
	std::atomic<std::size_t> _numThreads;
	std::queue<std::function<void()>> _tasks;
	std::vector<std::thread> _pool;
	bool _stop = false;
public:
	ThreadPool(const ThreadPool&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;

	ThreadPool(std::size_t numThreads = default_thread_pool_size());
	~ThreadPool();

	template<typename F, typename... Args>
	std::future<std::invoke_result_t<std::decay_t<F>, std::decay_t<Args>...>> submit(F&& f, Args&&... args);

	void Start();
	void WaitForCompletion();
};


template<typename F, typename ...Args>
inline std::future<std::invoke_result_t<std::decay_t<F>, std::decay_t<Args>...>> ThreadPool::submit(F&& f, Args && ...args)
{
	using RetType = std::invoke_result_t<std::decay_t<F>, std::decay_t<Args>...>;

	auto task = std::make_shared<std::packaged_task<RetType()>>(
		std::bind(std::forward<F>(f), std::forward<Args>(args)...)
	);
	std::future<RetType> res = task->get_future();
	{
		std::lock_guard<std::mutex> lock(_mutex);
		if (_stop) throw std::runtime_error("Submit on stopped ThreadPool");
		_tasks.emplace([task]() { (*task)(); });
	}
	_cv.notify_one();
	return res;
}