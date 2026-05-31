/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\GameLauncher\Java.h
 */
#include <filesystem>

namespace fs = std::filesystem;

namespace java {
    struct java {
        fs::path exePath = "";
        std::string fullVer = "";
        int ver = 0;
        bool isJDK = false;
    };

    java getJavaInfo(fs::path exePath);
    std::vector<java> searchJava(fs::path searchDir, int deep);
}