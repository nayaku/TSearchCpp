#pragma once
#include<string>
#include "OutputWriter.h"
class Processer
{
private:
	std::atomic<int> _completeCount{ 0 };
	OutputWriter _outputWriter;
public:
	Processer(const std::string& outputFilePath);
	void ProcessFold(const std::string& directoryPath, const std::string& targetString, size_t numThreads);
	void ProcessArchive(const std::string& filePath, const std::string& targetString);
};
