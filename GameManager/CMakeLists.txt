add_library(GameManager STATIC
    ClientLauncher.cpp
    ServerLauncher.cpp
    Login.cpp
    Java.cpp
)

target_compile_definitions(GameManager PRIVATE
    CURSEFORGE_APIKEY=${CCL_CURSEFORGE_APIKEY}
)

target_link_libraries(GameManager PUBLIC
    Util
    Qt6::NetworkAuth
    Qt6::Network
)