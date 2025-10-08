# protobuf/CMakeLists.txt (改造后)
find_package(Protobuf REQUIRED)
find_package(gRPC REQUIRED)

# 收集你手动生成的 .pb.cc 和 .grpc.pb.cc
file(GLOB PROTO_SRCS "*.pb.cc" "*.grpc.pb.cc")

# 创建静态库
add_library(chatt_proto_grpc STATIC ${PROTO_SRCS})

# 设置头文件路径
target_include_directories(chatt_proto_grpc
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}  # 如果 .pb.h 在源码目录
)

# 链接 protobuf 和 gRPC
target_link_libraries(chatt_proto_grpc
    PUBLIC
    gRPC::grpc++
    protobuf::libprotobuf
)
