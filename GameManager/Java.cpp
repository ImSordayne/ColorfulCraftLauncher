#include "Java.h"
#include <fstream>
#include <regex>
#include <memory>
#include <array>
#include <cstdio>
#include <queue>

#ifdef _WIN32
    #define POPEN _popen
    #define PCLOSE _pclose
    #define JAVA_EXE "java.exe"
    #define JAVAC_EXE "javac.exe"
#else
    #define POPEN popen
    #define PCLOSE pclose
    #define JAVA_EXE "java"
    #define JAVAC_EXE "javac"
#endif

int getJavaVersionAsInteger(const std::string& versionStr) {
    std::string cleanVersion = versionStr;
    
    std::regex oldFormatRegex(R"(1\.([0-9]+)\.([0-9]+)_([0-9]+))");
    std::smatch matches;
    
    if (std::regex_match(versionStr, matches, oldFormatRegex)) {
        return std::stoi(matches[1].str());
    }
    
    std::regex newFormatRegex(R"(([0-9]+)\.[0-9]+\.[0-9]+)");
    if (std::regex_match(versionStr, matches, newFormatRegex)) {
        return std::stoi(matches[1].str());
    }
    
    return 0;
}

java::java java::getJavaInfo(fs::path exePath) {
    std::string command = exePath.string() + " -version 2>&1";
    std::array<char, 128> buffer;
    std::string output;
    
    FILE* pipe = POPEN(command.c_str(), "r");
    if (!pipe) {
        return java();
    }
    
    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        output += buffer.data();
    }
    
    int status = PCLOSE(pipe);
    if (status == -1) {
        return java();
    }
    
    std::regex pattern(R"(version\s*\"([^\"]+)\")", std::regex::icase);
    std::smatch matches;
    java info;
    
    if (std::regex_search(output, matches, pattern) && matches.size() > 1) {
        info.fullVer = matches.str(1);
        info.ver = getJavaVersionAsInteger(info.fullVer);
        if (info.ver == 0) {
            return java();
        }
    } else {
        return java();
    }
    
    fs::path javaPath = exePath.parent_path();
    if (fs::exists(javaPath / JAVAC_EXE)) {
        info.isJDK = true;
    }
    
    return info;
}

std::vector<java::java> java::searchJava(fs::path searchDir, int deep){
    if(!fs::exists(searchDir) || fs::is_regular_file(searchDir)) {
        return {};
    }
    std::vector<java> javaList;
    std::queue<std::pair<fs::path, int> > q;
    q.push({searchDir, 0});
    while(!q.empty()) {
        fs::path nowPath = q.front().first;
        int nowDeep = q.front().second;
        q.pop();
        if(nowDeep == deep) {
            continue;
        }
        for(auto e : fs::directory_iterator(nowPath)) {
            try {
                if(fs::is_directory(e)) {
                    if(nowDeep + 1 <= deep) {
                        q.push({e.path(), nowDeep + 1});
                    } else {
                        continue;
                    }
                } else if(fs::is_regular_file(e)){
                    if(e.path().filename().string() == JAVA_EXE) {
                        java j = getJavaInfo(e.path());
                        if(!j.fullVer.empty()) {
                            j.exePath = e.path();
                            javaList.push_back(j);
                        }
                    }
                }
            } catch(...) {
                continue;
            }
        }
    }
    return javaList;
}