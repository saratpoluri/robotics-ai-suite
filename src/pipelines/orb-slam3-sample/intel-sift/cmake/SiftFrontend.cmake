# SPDX-License-Identifier: GPL-3.0-or-later
# Optional Intel sift-extractor front-end for ORB-SLAM3.
# Include from ORB_SLAM3/CMakeLists.txt when WITH_SIFT_EXTRACTOR=ON.

option(WITH_SIFT_EXTRACTOR "Build Intel SIFT front-end (sift_extractor)" OFF)

if(NOT WITH_SIFT_EXTRACTOR)
  return()
endif()

find_package(sift_extractor REQUIRED)
find_package(OpenCV REQUIRED COMPONENTS core imgproc)

set(ORB_SLAM3_SIFT_SOURCES
  ${CMAKE_CURRENT_LIST_DIR}/../src/SIFTextractor.cc
  ${CMAKE_CURRENT_LIST_DIR}/../src/SIFTmatcher.cc
)

# Expect caller to add these to the ORB_SLAM3 library target, e.g.:
#   include(${CMAKE_SOURCE_DIR}/../intel-sift/cmake/SiftFrontend.cmake)
#   target_sources(${PROJECT_NAME} PRIVATE ${ORB_SLAM3_SIFT_SOURCES})
#   target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_SOURCE_DIR}/../intel-sift/include)
#   target_link_libraries(${PROJECT_NAME} PUBLIC sift_extractor::sift_extractor)
#   if(TARGET sift_extractor::sift_opencv_adapter)
#     target_link_libraries(${PROJECT_NAME} PUBLIC sift_extractor::sift_opencv_adapter)
#   endif()
#   target_compile_definitions(${PROJECT_NAME} PUBLIC WITH_SIFT_EXTRACTOR=1)

message(STATUS "WITH_SIFT_EXTRACTOR: sources ready under intel-sift/")
