add_library(Util STATIC
    Log.cpp
    Downloader.cpp
    Utility.cpp
    ZipReader.cpp
    ZipWriter.cpp
)

target_link_libraries(Util PUBLIC
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    OpenSSL::SSL
    OpenSSL::Crypto
    ZLIB::ZLIB
    MINIZIP::minizip-ng
)