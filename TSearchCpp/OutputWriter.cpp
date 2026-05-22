#include "OutputWriter.h"

void OutputWriter::ConsumerLoop()
{
	std::ofstream ofs(_filepath);
	if (!ofs.is_open()) {
		std::cerr << "Failed to open file: " << _filepath << std::endl;
		return;
	}

	while (true)
	{
		std::string data;
		{
			std::unique_lock<std::mutex> lock(_mutex);
			// 阻塞等待：直到缓冲区有数据，或者接收到停止信号
			_not_empty_cv.wait(lock, [this]() { return _count > 0 || _stop; });

			// 如果收到停止信号且缓冲区已经被排空，则退出循环
			if (_stop && _count == 0)
			{
				break;
			}

			// 从环形缓冲区取出数据
			data = std::move(_buffers[_head]);
			_head = (_head + 1) % _buffers.size(); // 更新读取位置
			_count--;

		}// 离开作用域，自动释放 mtx_ 锁

		// 通知生产者缓冲区已经腾出空位了
		_not_full_cv.notify_one();

		// 文件 IO 耗时较长，必须放在锁的范围之外，否则会严重阻塞生产者
		ofs << data << "\n";

	}
	ofs.flush();
}

OutputWriter::OutputWriter(const size_t bufferSize, std::string filepath)
	:_buffers(bufferSize), _filepath(std::move(filepath))
{
	_consumerThread = std::thread(&OutputWriter::ConsumerLoop, this);
}

OutputWriter::~OutputWriter()
{
	WaitForCompletion(); // 确保消费者线程已经退出
}

void OutputWriter::Push(std::string output)
{
	std::unique_lock<std::mutex> lock(_mutex);
	_not_full_cv.wait(lock, [this]() { return _count < _buffers.size(); }); // 等待缓冲区有空位

	_buffers[_tail] = std::move(output); // 写入数据
	_tail = (_tail + 1) % _buffers.size(); // 更新写入位置
	_count++;

	lock.unlock();
	_not_empty_cv.notify_one(); // 通知消费者有新数据
}

void OutputWriter::WaitForCompletion()
{
	{
		// 获取锁并设置停止标志
		std::lock_guard<std::mutex> lock(_mutex);
		if (_stop) {
			return; // 防止重复调用
		}
		_stop = true;
	}

	// 唤醒可能正在因“缓冲区为空”而休眠的消费者线程
	_not_empty_cv.notify_all();

	// 阻塞等待消费者线程彻底把字串写完、退出循环并关闭文件
	if (_consumerThread.joinable()) {
		_consumerThread.join();
	}

}
