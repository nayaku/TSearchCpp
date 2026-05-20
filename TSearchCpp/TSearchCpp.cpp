// TSearchCpp.cpp: 定义应用程序的入口点。
//

#include "TSearchCpp.h"
#include <cxxopts.hpp>

using namespace std;

int main(int argc, char* argv[])
{
	cxxopts::Options options("TSearchCpp", "A C++ implementation of TSearch");

	options.add_options()
		("h,help", "Print help")
		("d,directory", "Directory to search for .tgz files.")
		("o,output", "Output file path.", cxxopts::value<string>()->default_value("result.txt"))
		("f,file", "File search pattern.", cxxopts::value<string>()->default_value("*.tgz"))
		("s,search", "Search pattern inside .tgz files.", cxxopts::value<string>()->default_value(""))
		;

	auto result = options.parse(argc, argv);

	if (result.count("h"))
	{
		cout << options.help() << endl;
		return 0;
	}

	return 0;
}
