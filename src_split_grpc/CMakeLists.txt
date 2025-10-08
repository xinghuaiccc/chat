# # 加载子目录  src   既然进去, 就有 CMakeLists.txt
# add_subdirectory(server)

# # 加载子目录
# add_subdirectory(client) 


# 查找依赖
list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/rpclocal/lib/cmake")


find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)
find_package(absl CONFIG REQUIRED)

# 创建我们所有的共享库
add_subdirectory(protobuf)
add_subdirectory(common_libs)

# 构建最终的可执行文件
add_subdirectory(client)
add_subdirectory(server)