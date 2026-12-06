# Copyright (C) 2025 Intel Corporation
#
# SPDX-License-Identifier: Apache-2.0

if (USE_GPU_LEVEL_ZERO)
    target_sources(${PROJECT_NAME}
               PRIVATE
               ${CMAKE_CURRENT_SOURCE_DIR}/orb_params.cc)
elseif (USE_SIFT_EXTRACTOR)
    target_sources(${PROJECT_NAME}
               PRIVATE
               ${CMAKE_CURRENT_SOURCE_DIR}/orb_params.h
               ${CMAKE_CURRENT_SOURCE_DIR}/orb_params.cc
               ${CMAKE_CURRENT_SOURCE_DIR}/sift/sift_orb_compat.h
               ${CMAKE_CURRENT_SOURCE_DIR}/sift/sift_orb_compat.cc
               ${CMAKE_CURRENT_SOURCE_DIR}/sift/FSIFT.h
               ${CMAKE_CURRENT_SOURCE_DIR}/sift/FSIFT.cpp)
    find_package(sift_extractor REQUIRED)
    # Parent univloc_slam uses plain target_link_libraries; keep the same form.
    # CMP0079 NEW allows linking the parent target from this subdirectory.
    cmake_policy(SET CMP0079 NEW)
    target_link_libraries(${PROJECT_NAME}
                          sift_extractor::sift_extractor)
    if(TARGET sift_extractor::sift_opencv_adapter)
      target_link_libraries(${PROJECT_NAME}
                            sift_extractor::sift_opencv_adapter)
    endif()
    target_compile_definitions(${PROJECT_NAME} PUBLIC USE_SIFT_FEATURES)
    install(FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/sift/sift_orb_compat.h
        ${CMAKE_CURRENT_SOURCE_DIR}/sift/FSIFT.h
        DESTINATION ${OPENVSLAM_INCLUDE_INSTALL_DIR}/feature/sift)
else()
    target_sources(${PROJECT_NAME}
               PRIVATE
               ${CMAKE_CURRENT_SOURCE_DIR}/orb_params.h
               ${CMAKE_CURRENT_SOURCE_DIR}/default/orb_extractor.h
               ${CMAKE_CURRENT_SOURCE_DIR}/default/orb_extractor_node.h
               ${CMAKE_CURRENT_SOURCE_DIR}/orb_params.cc
               ${CMAKE_CURRENT_SOURCE_DIR}/default/orb_extractor.cc)
    # Install headers
    file(GLOB HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/default/*.h")
    install(FILES ${HEADERS}
        DESTINATION ${OPENVSLAM_INCLUDE_INSTALL_DIR}/feature)
endif()
