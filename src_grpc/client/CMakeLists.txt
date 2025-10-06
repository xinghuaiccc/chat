set(CLIENT_SOURCES
    main.cpp

    ./client.cpp
    
    # 客户端需要与服务器相同的生成协议文件
    ../server/protobuf/chatproto.pb.cc
    ../server/protobuf/chatproto.grpc.pb.cc
)

# Create the Chatclient executable
add_executable(Chatclient ${CLIENT_SOURCES})

# Add include directories specific to this target.
# The client needs to find the generated headers located in the server's directory.
target_include_directories(Chatclient PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../server/protobuf
    ${PROJECT_SOURCE_DIR}/include_grpc/client
    ${PROJECT_SOURCE_DIR}/include_grpc/server/model
    ${PROJECT_SOURCE_DIR}/include_grpc/server/redis
)

# Link all the necessary libraries to the Chatclient executable.
target_link_libraries(Chatclient
    pthread

    # gRPC and Protobuf libraries
    gRPC::grpc++
    protobuf::libprotobuf

    absl::synchronization
    absl::strings
    absl::status
)