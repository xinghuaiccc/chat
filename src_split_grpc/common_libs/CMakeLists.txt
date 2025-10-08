# a. 数据库模型库
add_library(chatt_model STATIC
    model/friendmodel.cpp
    model/groupmodel.cpp
    model/offlinemessagemodel.cpp
    model/usermodel.cpp
)
target_include_directories(chatt_model PUBLIC ${PROJECT_SOURCE_DIR}/include_split_grpc/server/model ${PROJECT_SOURCE_DIR}/include_split_grpc/server/dbpool)

# b. 数据库连接池库
add_library(chatt_db STATIC
    dbpool/commconnectpool.cpp
    dbpool/connection.cpp
)
target_include_directories(chatt_db PUBLIC ${PROJECT_SOURCE_DIR}/include_split_grpc/server/dbpool )
target_link_libraries(chatt_db PUBLIC mysqlclient)

# c. Redis 库
add_library(chatt_redis STATIC
    redis/redis.cpp
)
target_include_directories(chatt_redis PUBLIC ${PROJECT_SOURCE_DIR}/include_split_grpc/server/redis)
target_link_libraries(chatt_redis PUBLIC hiredis)