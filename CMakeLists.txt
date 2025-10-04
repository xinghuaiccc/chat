cmake_minimum_required(VERSION 3.0)
project(main) #工程名

# 配置编译选项
set(CMAKE_CXX_FLAGS ${CMAKE_CXX_FLAGS} -g)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -fsanitize=address")
# set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address")

# 配置最终的可执行文件输出的路径
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

# 配置 头文件 搜索路径----旧版
# include_directories(${PROJECT_SOURCE_DIR}/include)
# include_directories(${PROJECT_SOURCE_DIR}/include/server)
# include_directories(${PROJECT_SOURCE_DIR}/thirdparty) 
# include_directories(${PROJECT_SOURCE_DIR}/include/server/dbpool) #数据层头文件
# include_directories(${PROJECT_SOURCE_DIR}/include/server/model) #数据层头文件
# include_directories(${PROJECT_SOURCE_DIR}/include/server/protobuf) #数据层头文件
# include_directories(${PROJECT_SOURCE_DIR}/include/server/redis) #redis服务头文件

# grpc版
list(APPEND CMAKE_PREFIX_PATH 
    "$ENV{HOME}/rpclocal/lib/cmake"
)

find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

include_directories(${PROJECT_SOURCE_DIR}/include_grpc)
include_directories(${PROJECT_SOURCE_DIR}/include_grpc/server)
include_directories(${PROJECT_SOURCE_DIR}/thirdparty) 
include_directories(${PROJECT_SOURCE_DIR}/include_grpc/server/dbpool) #数据层头文件
include_directories(${PROJECT_SOURCE_DIR}/include_grpc/server/model) #数据层头文件
include_directories(${PROJECT_SOURCE_DIR}/src_grpc/server/protobuf) #数据层头文件
include_directories(${PROJECT_SOURCE_DIR}/include_grpc/server/redis) #redis服务头文件

# 加载子目录  src   既然进去, 就有 CMakeLists.txt
add_subdirectory(src_grpc)

