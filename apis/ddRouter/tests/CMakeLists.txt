## Copyright (C) 2026 Advanced Micro Devices, Inc. All rights reserved. ##

cmake_minimum_required(VERSION 3.21)
project(RouterCoreRegression LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "This standalone regression target currently requires Windows and MSVC.")
endif()

get_filename_component(devdriver "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(router "${devdriver}/apis/ddRouter/src")
set(legacy "${devdriver}/shared/legacy")
set(core "${legacy}/core")

enable_testing()
foreach(mode IN ITEMS asserts no_asserts)
    set(target "router_core_${mode}")
    add_executable(${target}
        routerCoreTests.cpp
        "${legacy}/src/protocols/systemProtocols.cpp"
        "${core}/src/ddcPlatform.cpp"
        "${core}/src/ddcMemory.cpp"
        "${core}/src/platforms/ddcWinPlatform.cpp"
        "${devdriver}/third_party/stb_sprintf/src/stb_sprintf.cpp")
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_include_directories(${target} PRIVATE
        "${router}" "${legacy}" "${legacy}/inc" "${core}/inc"
        "${devdriver}/third_party/stb_sprintf/inc"
        "${devdriver}/third_party/dd_crc32/inc"
        "${devdriver}/third_party/metrohash/src")
    target_compile_definitions(${target} PRIVATE
        GPUOPEN_CLIENT_INTERFACE_MAJOR_VERSION=43
        DD_PLATFORM_WINDOWS_UM=1 DD_PLATFORM_IS_UM=1
        WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
    target_compile_options(${target} PRIVATE /EHsc /W3)
    if(mode STREQUAL "asserts")
        target_compile_options(${target} PRIVATE /UNDEBUG)
        target_compile_definitions(${target} PRIVATE DD_OPT_ASSERTS_ENABLE DD_OPT_ASSERTS_DEBUGBREAK)
    else()
        target_compile_definitions(${target} PRIVATE NDEBUG)
    endif()
    target_link_libraries(${target} PRIVATE advapi32 tdh psapi)
    foreach(case IN ITEMS first_info existing_info connected_then_info removed_transport)
        add_test(NAME "${mode}_${case}" COMMAND ${target} "${case}")
        set_tests_properties("${mode}_${case}" PROPERTIES TIMEOUT 60)
    endforeach()
endforeach()
