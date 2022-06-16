cmake_minimum_required(VERSION 3.12)

project(person_zoom C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
#set(GCC_CXX_FLAGS ${GCC_CXX_FLAGS} "-static-libgcc -static-libstdc++ -static")

if(NOT CMAKE_BUILD_TYPE)
	message(STATUS "Setting build type to Debug, for debug builds use"
		"'-DCMAKE_BUILD_TYPE=Debug'.")
	set(CMAKE_BUILD_TYPE "Release")
endif()

set(OpenCV_STATIC ON)
find_package(OpenCV REQUIRED)
find_package(Boost REQUIRED)
include_directories(
	${OpenCV_INCLUDE_DIRS}
	${Boost_INCLUDE_DIRS}
)

message(STATUS "opencv include directory: ${OpenCV_INCLUDE_DIRS}")
message(STATUS "opencv library directory: ${OpenCV_LIBS}")

add_executable(person_zoom)

target_include_directories(person_zoom
  PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}/cpp_channel/include
  ${CMAKE_CURRENT_LIST_DIR}/../tensorflow
  ${CMAKE_CURRENT_LIST_DIR}/../tensorflow/tensorflow/lite/build/flatbuffers/include/
)

target_sources(person_zoom
  PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}/main.cpp
  ${CMAKE_CURRENT_LIST_DIR}/inference.cpp
  ${CMAKE_CURRENT_LIST_DIR}/util.cpp
  ${CMAKE_CURRENT_LIST_DIR}/nms.h
  ${CMAKE_CURRENT_LIST_DIR}/nms.cpp
  ${CMAKE_CURRENT_LIST_DIR}/smooth_zoom.cpp
)

target_link_directories(
  person_zoom
  PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}/libs
)

target_link_libraries(
  person_zoom
  tensorflow-lite
  dl
  pthread
  flatbuffers
  XNNPACK
  cpuinfo
  pthreadpool
  clog
  fft2d_fftsg
  fft2d_fftsg2d
  farmhash
  ruy
  # opencv_bioinspired
  ${OpenCV_LIBS}
  ${Boost_PROGRAM_OPTIONS_LIBRARY}
)
