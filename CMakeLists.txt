# cmake_minimum_required(VERSION 3.5)
# project(main) #工程名


# # 配置编译选项
# set(CMAKE_CXX_FLAGS ${CMAKE_CXX_FLAGS} -g)
# set(CMAKE_CXX_STANDARD 17)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)      # 当前项目必须严格使用指定的 C++ 标准版本
# set(CMAKE_EXPORT_COMPILE_COMMANDS ON)    # 让 VSCode 使用 CMake 的编译数据库
# # set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -fsanitize=address")
# # set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address")

# # 配置最终的可执行文件输出的路径
# set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

# # # 配置 头文件 搜索路径----旧版
# # include_directories(${PROJECT_SOURCE_DIR}/include)
# # include_directories(${PROJECT_SOURCE_DIR}/include/server)
# # include_directories(${PROJECT_SOURCE_DIR}/thirdparty) 
# # include_directories(${PROJECT_SOURCE_DIR}/include/server/dbpool) #数据层头文件
# # include_directories(${PROJECT_SOURCE_DIR}/include/server/model) #数据层头文件
# # include_directories(${PROJECT_SOURCE_DIR}/include/server/protobuf) #数据层头文件
# # include_directories(${PROJECT_SOURCE_DIR}/include/server/redis) #redis服务头文件
# # add_subdirectory(src)

# # grpc版
# list(APPEND CMAKE_PREFIX_PATH 
#     "$ENV{HOME}/rpclocal/lib/cmake"
# )

# find_package(Protobuf CONFIG REQUIRED)
# find_package(gRPC CONFIG REQUIRED)
# find_package(absl CONFIG REQUIRED)


# # 加载子目录  src   既然进去, 就有 CMakeLists.txt
# add_subdirectory(src_grpc)

cmake_minimum_required(VERSION 3.10)
project(ChatProject)

# zookeeper要定义多线程
add_definitions(-DTHREADED)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置可执行文件输出路径
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

# 调用源码根目录的 CMake
add_subdirectory(src_split_grpc)