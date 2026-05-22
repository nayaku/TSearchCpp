#pragma once
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <fstream>
#include <iostream>

class OutputWriter
{
private:
	std::vector<std::string> _buffers;
	size_t _head = 0; // 消费者读取位置
	size_t _tail = 0; // 生产者写入位置
	size_t _count = 0; // 当前缓冲区内的元素数量
	std::condition_variable _not_full_cv;
	std::condition_variable _not_empty_cv;
	std::mutex _mutex;

	bool _stop = false; // 生产者停止标志
	std::thread _consumerThread;
	std::string _filepath;

	void ConsumerLoop();
public:
	OutputWriter(const OutputWriter&) = delete;
	OutputWriter& operator=(const OutputWriter&) = delete;

	OutputWriter(const size_t bufferSize, std::string filepath);
	~OutputWriter();
	void Push(std::string output);
	void WaitForCompletion();

};
