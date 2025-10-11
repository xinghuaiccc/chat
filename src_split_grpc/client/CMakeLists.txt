add_executable(Microserviceclient main.cpp client.cpp ../zookeeperunit.cc)
target_link_libraries(Microserviceclient
    chatt_proto_grpc
    Threads::Threads
    zookeeper_mt
)
# 明确添加头文件路径，而不是 GLOB
target_include_directories(Microserviceclient PUBLIC
    ${PROJECT_SOURCE_DIR}/include_split_grpc
    ${PROJECT_SOURCE_DIR}/include_split_grpc/server
    ${PROJECT_SOURCE_DIR}/include_split_grpc/server/model
    ${PROJECT_SOURCE_DIR}/include_split_grpc/server/dbpool
    ${PROJECT_SOURCE_DIR}/include_split_grpc/server/redis 
)