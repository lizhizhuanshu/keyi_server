cmake_minimum_required(VERSION 3.20)
project(keyi_server)

include(CheckIncludeFileCXX)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/domain)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/infrastructure)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/application)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/3rd/bcrypt/include)


check_include_file_cxx(any HAS_ANY)
check_include_file_cxx(string_view HAS_STRING_VIEW)
check_include_file_cxx(coroutine HAS_COROUTINE)
set(CMAKE_CXX_STANDARD 20)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_definitions(-D_DEBUG)
endif()



if (NOT "${CMAKE_CXX_STANDARD}" STREQUAL "")
    # Do nothing
elseif (HAS_ANY AND HAS_STRING_VIEW AND HAS_COROUTINE)
    set(CMAKE_CXX_STANDARD 20)
elseif (HAS_ANY AND HAS_STRING_VIEW)
    set(CMAKE_CXX_STANDARD 17)
else ()
    set(CMAKE_CXX_STANDARD 14)
endif ()

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/domain DOMAIN_SRC)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/domain/service DOMAIN_SERVICE_SRC)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/infrastructure INFRASTRUCTURE_SRC)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/application APPLICATION_SRC)
add_executable(${PROJECT_NAME} 
    ${DOMAIN_SRC}
    ${DOMAIN_SERVICE_SRC}
    ${INFRASTRUCTURE_SRC}
    ${APPLICATION_SRC}
    ${CMAKE_CURRENT_SOURCE_DIR}/utils.cc
    main.cc)

# ##############################################################################
# If you include the drogon source code locally in your project, use this method
# to add drogon 
# add_subdirectory(drogon) 
# target_link_libraries(${PROJECT_NAME} PRIVATE drogon)
#
# and comment out the following lines
find_package(Drogon CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Drogon::Drogon)

# ##############################################################################

if (CMAKE_CXX_STANDARD LESS 17)
    message(FATAL_ERROR "c++17 or higher is required")
elseif (CMAKE_CXX_STANDARD LESS 20)
    message(STATUS "use c++17")
else ()
    message(STATUS "use c++20")
endif ()

aux_source_directory(controllers CTL_SRC)
aux_source_directory(filters FILTER_SRC)
aux_source_directory(plugins PLUGIN_SRC)
aux_source_directory(models MODEL_SRC)

drogon_create_views(${PROJECT_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/views
                    ${CMAKE_CURRENT_BINARY_DIR})
# use the following line to create views with namespaces.
# drogon_create_views(${PROJECT_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/views
#                     ${CMAKE_CURRENT_BINARY_DIR} TRUE)
# use the following line to create views with namespace CHANGE_ME prefixed
# and path namespaces.
# drogon_create_views(${PROJECT_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/views
#                     ${CMAKE_CURRENT_BINARY_DIR} TRUE CHANGE_ME)

target_include_directories(${PROJECT_NAME}
                           PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
                                   ${CMAKE_CURRENT_SOURCE_DIR}/models)
target_sources(${PROJECT_NAME}
               PRIVATE
               ${SRC_DIR}
               ${CTL_SRC}
               ${FILTER_SRC}
               ${PLUGIN_SRC}
               ${MODEL_SRC})
# ##############################################################################
# uncomment the following line for dynamically loading views 
# set_property(TARGET ${PROJECT_NAME} PROPERTY ENABLE_EXPORTS ON)

# ##############################################################################

add_subdirectory(3rd/bcrypt)
target_link_libraries(${PROJECT_NAME} PRIVATE bcrypt)

aux_source_directory(3rd/lua LUASRC)
LIST(REMOVE_ITEM LUA_SRC "3rd/lua/lua.c" "3rd/lua/luac.c" "3rd/lua/onelua.c")
add_library(lua STATIC ${LUASRC})
target_include_directories(${PROJECT_NAME} PUBLIC ./3rd/lua)
target_link_libraries(${PROJECT_NAME} PRIVATE lua)
target_compile_definitions(lua PUBLIC -DLUA_DL_DLOPEN -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
set_target_properties(lua PROPERTIES
        LINKER_LANGUAGE CXX
        COMPILE_FLAGS "-x c++"
)
# 这两句话的意思是：

# 1. 将编译生成的目标（可执行文件或库）安装到 /usr/local/keyikami 目录
install(TARGETS ${PROJECT_NAME} DESTINATION /usr/local/keyikami)

# 2. 将项目根目录下的 config.yaml 文件复制到 /usr/local/keyikami 目录
# install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/config.yaml DESTINATION /usr/local/keyikami)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/script/keyi.py DESTINATION /usr/local/keyikami)

# 3. 将项目根目录下的 keyikami.service 文件复制到 /etc/systemd/system 目录
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/keyikami.service DESTINATION /etc/systemd/system)

# 4. 重新加载 systemd 守护进程
install(CODE "execute_process(COMMAND systemctl daemon-reload)")

# 5. 启动 keyikami 服务
install(CODE "execute_process(COMMAND systemctl start keyikami)")
