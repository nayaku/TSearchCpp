// TSearchCpp.cpp: 定义应用程序的入口点。
//

#include <cxxopts.hpp>
#include "Processer.h"

using namespace std;

int main(int argc, char* argv[])
{
	cxxopts::Options options("TSearchCpp", "A C++ implementation of TSearch");

	options.add_options()
		("h,help", "Print help")
		("d,directory", "Directory to search for .tgz files.", cxxopts::value<string>())
		("o,output", "Output file path.", cxxopts::value<string>()->default_value("result.txt"))
		("f,file", "File search pattern.", cxxopts::value<string>()->default_value("*.tgz"))
		("s,search", "Search pattern inside .tgz files.", cxxopts::value<string>()->default_value(""))
		("t,threads", "Number of threads to use for processing.", cxxopts::value<int>()->default_value("-1"))
		;

	auto result = options.parse(argc, argv);

	if (result.count("h") || !result.count("d"))
	{
		cout << options.help() << endl;
		return result.count("h") ? 0 : 1;
	}

	string directory = result["d"].as<string>();
	string output = result["o"].as<string>();
	string filePattern = result["f"].as<string>();
	string searchPattern = result["s"].as<string>();
	int numThreads = result["t"].as<int>();

	if (numThreads <= 0) {
		numThreads = std::thread::hardware_concurrency();
	}

	// 记录开始时间
	auto start = std::chrono::high_resolution_clock::now();
	Processer processer(output);
	processer.ProcessFold(directory, searchPattern, numThreads);
	// 记录结束时间
	auto end = std::chrono::high_resolution_clock::now();
	auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
	std::cout << "Total time taken: " << duration_ms << " ms" << std::endl;

	return 0;
}
