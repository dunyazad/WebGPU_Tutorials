cmake_minimum_required(VERSION 3.21...3.25)
project(WebGPU_Tutorials VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/bin/Debug")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/bin/Release")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_CURRENT_SOURCE_DIR}/bin/RelWithDebInfo")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_CURRENT_SOURCE_DIR}/bin/MinSizeRel")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/wd4100 /wd4189)
else()
    add_compile_options(-Wno-unused-parameter -Wno-unused-variable)
endif()

add_subdirectory(webgpu)

file(GLOB ALL_ITEMS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "*")
set(ALL_TUTORIAL_TARGETS "")

foreach(ITEM ${ALL_ITEMS})
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${ITEM}")
        if(NOT "${ITEM}" STREQUAL ".git" AND NOT "${ITEM}" STREQUAL "bin" AND NOT "${ITEM}" STREQUAL "webgpu")
            if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${ITEM}/CMakeLists.txt")
                add_subdirectory("${ITEM}")
                
                # 생성된 타겟 이름을 리스트에 수집합니다.
                string(MAKE_C_IDENTIFIER "${ITEM}" TARGET_NAME)
                list(APPEND ALL_TUTORIAL_TARGETS ${TARGET_NAME})
            endif()
        endif()
    endif()
endforeach()

# --- [전역 DLL 복사 타겟 추가] ---
# 하위 타겟이 하나라도 존재하는 경우, 전역에서 한 번만 DLL을 복사하는 타겟을 생성합니다.
if(MSVC AND ALL_TUTORIAL_TARGETS)
    list(GET ALL_TUTORIAL_TARGETS 0 FIRST_TARGET)

    add_custom_target(CopyWebGPUDLL ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/bin/$<CONFIG>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:${FIRST_TARGET}>
            "${CMAKE_CURRENT_SOURCE_DIR}/bin/$<CONFIG>/"
        COMMAND_EXPAND_LISTS
    )

    # 모든 프로젝트가 실행되기 전에 이 전역 복사 타겟이 먼저 실행되도록 의존성을 설정합니다.
    foreach(TGT ${ALL_TUTORIAL_TARGETS})
        add_dependencies(${TGT} CopyWebGPUDLL)
    endforeach()
endif()
