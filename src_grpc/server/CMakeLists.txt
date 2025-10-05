# 第一步：自动、递归地查找你的 include 目录下的所有头文件 (.h 和 .hpp)
file(GLOB_RECURSE ALL_HEADER_FILES
    "${PROJECT_SOURCE_DIR}/include_grpc/*.h"
    "${PROJECT_SOURCE_DIR}/include_grpc/*.hpp"
)

# 第二步：从找到的文件列表中，提取出所有不重复的目录路径
set(INCLUDE_DIRECTORIES "")
foreach(HEADER_FILE ${ALL_HEADER_FILES})
    get_filename_component(HEADER_DIR ${HEADER_FILE} DIRECTORY)
    list(APPEND INCLUDE_DIRECTORIES ${HEADER_DIR})
endforeach()
list(REMOVE_DUPLICATES INCLUDE_DIRECTORIES)




set(SERVER_SOURCES
    main.cpp
    chatservice_impl.cpp
    dbpool/commconnectpool.cpp
    dbpool/connection.cpp
    model/friendmodel.cpp
    model/groupmodel.cpp
    model/offlinemessagemodel.cpp
    model/usermodel.cpp
    redis/redis.cpp
    
    # Add the generated gRPC and Protobuf source files
    protobuf/chatproto.pb.cc
    protobuf/chatproto.grpc.pb.cc
)

# 定义可执行文件
add_executable(Chatserver ${SERVER_SOURCES})

# 第三步：将自动找到的目录列表添加到目标中
target_include_directories(Chatserver PUBLIC
    # 添加 protobuf 生成的头文件所在的目录
    ${CMAKE_CURRENT_SOURCE_DIR}/protobuf

    # 添加上面我们自动扫描到的所有包含头文件的目录
    ${INCLUDE_DIRECTORIES}
)

# 链接外部库
target_link_libraries(Chatserver
    # External libraries
    muduo_net
    muduo_base
    pthread
    mysqlclient
    hiredis

    # gRPC and Protobuf libraries using their modern imported targets
    gRPC::grpc++
    protobuf::libprotobuf
    
    absl::synchronization
    absl::strings
    absl::status
)