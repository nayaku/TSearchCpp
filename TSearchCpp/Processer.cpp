#include <indicators/progress_bar.hpp>
#include "Processer.h"
#include "ThreadPool.h"
#include <iostream>
#include <vector>
#include <filesystem>
#include <clocale>
#include <archive.h>
#include <archive_entry.h>

namespace fs = std::filesystem;

Processer::Processer(const std::string& outputFilePath)
	:_outputWriter(4090, outputFilePath)
{

}

void Processer::ProcessFold(const std::string& directoryPath, const std::string& targetString, size_t numThreads)
{
	if (!fs::exists(directoryPath) || !fs::is_directory(directoryPath))
	{
		std::cerr << "Directory does not exist: " << directoryPath << std::endl;
		return;
	}

	ThreadPool pool(numThreads);
	int totalFiles = 0;

	// 遍历目录中的所有文件
	for (const auto& entry : fs::recursive_directory_iterator(directoryPath))
	{
		if (entry.is_regular_file() && entry.path().extension() == ".tgz")
		{
			pool.submit(&Processer::ProcessArchive, this, entry.path().string(), targetString);
			totalFiles++;
		}
	}

	// 创建进度条
	indicators::ProgressBar bar{
		indicators::option::BarWidth{50},
		indicators::option::Start{"["},
		indicators::option::Fill{"="},
		indicators::option::Lead{">"},
		indicators::option::Remainder{" "},
		indicators::option::End{"]"},
		//indicators::option::ShowElapsedTime{true},
		//indicators::option::ShowRemainingTime{true}
	};

	// 等待所有任务完成
	int current = 0;
	while (current < totalFiles) {
		current = _completeCount.load();
		bar.set_progress(static_cast<double>(current) / totalFiles * 100);
		std::this_thread::sleep_for(std::chrono::milliseconds(100)); // 等待一段时间后再次检查
	}
	std::cout << "\nAll files processed!" << std::endl;
}

void Processer::ProcessArchive(const std::string& filePath, const std::string& targetString)
{
	// 1. 设置本地化以支持中文路径
	std::setlocale(LC_ALL, "");

	struct archive* a = archive_read_new();
	// 2. 启用对 gzip 过滤和 tar 格式的支持
	archive_read_support_filter_gzip(a);
	archive_read_support_format_tar(a);

	// 3. 打开文件
	if (archive_read_open_filename(a, filePath.c_str(), 10240) != ARCHIVE_OK) {
		std::cerr << "Fail to open file: " << archive_error_string(a) << std::endl;
		return;
	}

	struct archive_entry* entry;
	std::vector<char> buffer(4096);

	// 4. 遍历压缩包内的每一个条目
	while (archive_read_next_header(a, &entry) == ARCHIVE_OK) {
		const char* current_file = archive_entry_pathname(entry);
		__LA_MODE_T type = archive_entry_filetype(entry);

		// 过滤掉目录，只处理普通文件
		if (archive_entry_filetype(entry) != AE_IFREG) {
			continue;
		}

		// 5. 读取文件内容到内存
		//la_ssize_t size;
		//while ((size = archive_read_data(a, buffer.data(), buffer.size())) > 0) {
		//    // 处理读取到的数据 (例如：写入磁盘或写入内存流)
		//    std::cout.write(buffer.data(), size);
		//}
		const void* buff;
		size_t size;
		la_int64_t offset;

		std::string leftover = ""; // 用于保存跨块的不完整文本行

		while (archive_read_data_block(a, &buff, &size, &offset) == ARCHIVE_OK) {
			// 将读取到的二进制块转为字符串并拼接到上次剩余的文本后
			std::string currentChunk(static_cast<const char*>(buff), size);
			leftover += currentChunk;

			size_t pos = 0;
			size_t newline_pos = 0;

			// 6. 按换行符分割并检查字符串
			while ((newline_pos = leftover.find('\n', pos)) != std::string::npos) {
				// 提取单行数据
				std::string line = leftover.substr(pos, newline_pos - pos);

				// 处理 Windows 风格的换行符 (\r\n)
				if (!line.empty() && line.back() == '\r') {
					line.pop_back();
				}

				// 筛选包含目标字符串的行
				if (line.find(targetString) != std::string::npos) {
					//std::cout << "[" << current_file << "] " << line;
					_outputWriter.Push(line);
				}

				pos = newline_pos + 1; // 移动到下一行的开头
			}

			// 7. 保留最后未闭合的半行，留到下一次循环处理
			leftover = leftover.substr(pos);
		}

		// 8. 文件读取结束后，检查 leftover 中是否还有最后一行（可能该文件末尾没有换行符）
		if (!leftover.empty()) {
			if (!leftover.empty() && leftover.back() == '\r') leftover.pop_back();
			if (leftover.find(targetString) != std::string::npos) {
				//std::cout << "[" << current_file << "] " << leftover;
				_outputWriter.Push(leftover);
			}
		}
	}

	// 9. 清理资源
	archive_read_close(a);
	archive_read_free(a);

	// 10. 处理完成后增加完成计数
	_completeCount++;
}
