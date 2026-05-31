#[[
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\CMakeLists.txt
]]
#[[
                          _oo0oo_
                         o8888888o
                         88" . "88
                         (| -_- |)
                         0\  =  /0
                       ___/`---'\___
                     .' \\|     |// '.
                    / \\|||  :  |||// \
                   / _||||| -:- |||||- \
                  |   | \\\  - /// |   |
                  | \_|  ''\---/''  |_/ |
                  \  .-\__  '-'  ___/-. /
                ___'. .'  /--.--\  `. .'___
             ."" '<  `.___\_<|>_/___.' >' "".
            | | :  `- \`.;`\ _ /`;.`/ - ` : | |
            \  \ `_.   \_ __\ /__ _/   .-` /  /
        =====`-.____`.___ \_____/___.-`___.-'=====
                          `=---='
   
   
        ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
   
              佛祖保佑     永不宕机     永无BUG
   
          佛曰:  
                  写字楼里写字间，写字间里程序员；  
                  程序人员写程序，又拿程序换酒钱。  
                  酒醒只在网上坐，酒醉还来网下眠；  
                  酒醉酒醒日复日，网上网下年复年。  
                  但愿老死电脑间，不愿鞠躬老板前；  
                  奔驰宝马贵者趣，公交自行程序员。  
                  别人笑我忒疯癫，我笑自己命太贱；  
                  不见满街漂亮妹，哪个归得程序员？
 
]]

cmake_minimum_required(VERSION 3.28)
project(ColorfulCraftLauncher
    VERSION 1.0.0.0
    DESCRIPTION "ColorfulCraftLauncher"
    HOMEPAGE_URL "https://github.com/ImSordayne/ColorfulCraftLauncher"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CCL_PROTABLE "Use static runtime libraries" OFF)
set(CCL_CURSEFORGE_APIKEY "" CACHE STRING "CurseForge API Key")

# 如果启用便携模式,设置编译器参数
if(CCL_PROTABLE)
    add_compile_definitions(CCL_PROTABLE)
    if(MSVC)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libgcc")
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libstdc++")
    endif()
endif()

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
find_package(Qt6 REQUIRED COMPONENTS Core Widgets SvgWidgets Network NetworkAuth)
find_package(minizip-ng REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)

message("-------------------------------")
message("ColorfucCraftLauncher Build Info:")
message("\tSystem: ${CMAKE_SYSTEM_NAME} ${CMAKE_SYSTEM_VERSION}")
message("\tProcessor: ${CMAKE_SYSTEM_PROCESSOR}")
message("\tUse Static Runtime: ${CCL_PROTABLE}")
message("\tQt6 Version: ${Qt6Core_VERSION}")
message("\tOpenSSL Version: ${OPENSSL_VERSION}")
message("\tminizip-ng Version: ${minizip-ng_VERSION}")
message("\tBuild Path: ${CMAKE_CURRENT_BINARY_DIR}")
message("-------------------------------")

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(BUILD_MODE=Debug)
else()
    add_compile_definitions(BUILD_MODE=Release)
endif()

add_subdirectory(Util)
add_subdirectory(GameManager)
add_subdirectory(UI)
add_subdirectory(ColorfulCraftLauncher)

if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release" AND CCL_Qt_UI)
    # Windows下设置子系统为WINDOWS（无控制台）
    set_target_properties(ColorfulCraftLauncher PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()