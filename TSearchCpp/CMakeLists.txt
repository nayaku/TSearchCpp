# CMakeList.txt: TSearchCpp 的 CMake 项目，在此处包括源代码并定义
# 项目特定的逻辑。
#

if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(LibArchive REQUIRED)
find_package(indicators REQUIRED)
find_package(cxxopts REQUIRED)


# 将源代码添加到此项目的可执行文件。
add_executable (TSearchCpp "TSearchCpp.cpp"  "Processer.h" "Processer.cpp" "OutputWriter.h" "OutputWriter.cpp" "ThreadPool.h" "ThreadPool.cpp")
target_link_libraries(TSearchCpp PRIVATE LibArchive::LibArchive)
target_link_libraries(TSearchCpp PRIVATE indicators::indicators)
target_link_libraries(TSearchCpp PRIVATE cxxopts::cxxopts)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET TSearchCpp PROPERTY CXX_STANDARD 20)
endif()

# target_link_options(TSearchCpp PRIVATE /MAP)
# TODO: 如有需要，请添加测试并安装目标。
