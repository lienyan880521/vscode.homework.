cmake_minimum_required(VERSION 3.16)
project(shibie_marbles)
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})
add_executable(marble_test1 main1.cpp)
target_link_libraries(marble_test1 ${OpenCV_LIBS})

add_executable(marble_test2 main2.cpp)
target_link_libraries(marble_test2 ${OpenCV_LIBS})

add_executable(marble_test3 main3.cpp)
target_link_libraries(marble_test3 ${OpenCV_LIBS})

add_executable(marble_test4 main4.cpp)
target_link_libraries(marble_test4 ${OpenCV_LIBS})

add_executable(marble_test5 main5.cpp)
target_link_libraries(marble_test5 ${OpenCV_LIBS})
