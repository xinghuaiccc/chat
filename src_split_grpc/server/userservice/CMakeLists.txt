add_executable(userservice
    main.cpp
    userservice.cpp
    ../../zookeeperunit.cc
)

target_link_libraries(userservice
    chatt_proto_grpc
    chatt_model
    chatt_db
    chatt_redis
    gRPC::grpc++
    protobuf::libprotobuf
    Threads::Threads
    zookeeper_mt
)

target_include_directories(userservice PUBLIC
    ${PROJECT_SOURCE_DIR}/include_split_grpc
    ${PROJECT_SOURCE_DIR}/include_split_grpc/server
    ${PROJECT_SOURCE_DIR}/include_split_grpc/server/model
    ${PROJECT_SOURCE_DIR}/include_split_grpc/server/dbpool
    ${PROJECT_SOURCE_DIR}/include_split_grpc/server/redis 
)