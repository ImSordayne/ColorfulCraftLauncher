#include "Downloader.h"
#define CPPHTTPLIB_OPENSSL_SUPPORT
#define CPPHTTPLIB_ZLIB_SUPPORT
#include <httplib.h>
#include <thread>
#include <mutex>
#include <vector>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <memory>

using namespace Downloader;

callbackData::callbackData() {}

callbackData::callbackData(int connectNum, size_t total, size_t received) {
    this->connectNum = connectNum;
    this->total = total;
    this->received = received;
}

downloadUrl::downloadUrl() {}

downloadUrl::downloadUrl(std::string url) {
    if(url.find("://") != std::string::npos) {
        int dot = -1;
        for(size_t i = url.find("://") + 3; i < url.size(); i++) {
            if(url[i] == '/'){
                dot = i;
                break;
            }
        }

        if(dot == -1) {
            throw std::runtime_error("ERROR: URL is invalid");
        }
        std::string protocol = url.substr(0, url.find("://"));
        if(protocol == "https") this->isHttps = true;
        else if(protocol == "http") this->isHttps = false;
        else throw std::runtime_error("Unknown network Connection Protocol: " + protocol);
        this->domainName = url.substr(url.find("://") + 3, dot - url.find("://") - 3);
        this->path = url.substr(dot, url.size() - dot);
        if(this->path.empty()) this->path = "/";
    } else {
        throw std::runtime_error("Unknown network Connection Protocol");
    }
}

downloadInfo::downloadInfo() {}

DownloadClient::chunkInfo::chunkInfo() : id(0), start(0), end(0), received(0), completed(false) {}

DownloadClient::DownloadClient(downloadInfo info) {
    this->info = info;
}

DownloadClient::~DownloadClient() {
    stop();
    // 等待所有线程结束
    for(auto& threadPtr : threads) {
        if(threadPtr && threadPtr->joinable()) {
            threadPtr->join();
        }
    }
}

void DownloadClient::stop() {
    shouldStop = true;
}

std::pair<bool, size_t> getFileInfo(downloadInfo info) {
    httplib::Result res;
    
    try {
        if(info.url.isHttps) {
            httplib::SSLClient cli(info.url.domainName);
            cli.set_connection_timeout(30);
            cli.set_read_timeout(300);
            cli.set_follow_location(true);
            res = cli.Head(info.url.path);
        } else {
            httplib::Client cli(info.url.domainName);
            cli.set_connection_timeout(30);
            cli.set_read_timeout(300);
            cli.set_follow_location(true);
            res = cli.Head(info.url.path);
        }

        if(!res) {
            if(res.error() == httplib::Error::ConnectionTimeout)
                throw std::runtime_error("Timeout when connecting");
            else if(res.error() == httplib::Error::Read)
                throw std::runtime_error("Timeout when reading");
            else 
                throw std::runtime_error(std::string("Httplib error code: " + std::to_string(int(res.error()))));
        } else {
            if (res->status != 200 && res->status != 206) {
                throw std::runtime_error("Server returned status code " + std::to_string(res->status));
            }
        }

        if(res->has_header("Content-Length")){
            if(res->has_header("Accept-Ranges") && res->get_header_value("Accept-Ranges") == "bytes") {
                return {true, std::stoull(res->get_header_value("Content-Length"))};
            }
            return {false, std::stoull(res->get_header_value("Content-Length"))};
        }
        return {false, 0};
    } catch (std::exception &e) {
        throw e;
    }
}

// 二次分块：将大块分割成两个小块
bool trySplitChunk(std::vector<DownloadClient::chunkInfo>& pool, std::mutex& poolMtx, 
                   int& targetChunkId, size_t& newStart) {
    std::lock_guard<std::mutex> lock(poolMtx);
    
    for(size_t i = 0; i < pool.size(); i++) {
        if(!pool[i].completed && (pool[i].end - pool[i].start) > 2048) {  // 大于2kb
            size_t chunkSize = pool[i].end - pool[i].start;
            size_t splitPoint = pool[i].start + (chunkSize / 2);
            // 对齐到1kb
            splitPoint = ((splitPoint + 1023) / 1024) * 1024;
            
            // 确保分割点有效
            if(splitPoint > pool[i].start && splitPoint <= pool[i].end) {
                size_t originalEnd = pool[i].end;  // 保存原始end
                
                DownloadClient::chunkInfo newChunk;
                newChunk.id = static_cast<int>(pool.size());
                newChunk.start = splitPoint;
                newChunk.end = originalEnd;  // 使用原始end
                newChunk.received = 0;
                newChunk.completed = false;
                
                pool[i].end = splitPoint - 1;
                
                targetChunkId = newChunk.id;
                newStart = newChunk.start;
                pool.push_back(newChunk);
                return true;
            }
        }
    }
    return false;
}

void DownloadClient::downloadChunk(int chunkId, std::shared_ptr<std::ofstream> out, 
                                    void (*callback)(callbackData), size_t totalSize) {
    chunkInfo* currentChunk = nullptr;
    {
        std::lock_guard<std::mutex> lock(poolMtx);
        if(chunkId >= static_cast<int>(chunkInfoPool.size())) return;
        currentChunk = &chunkInfoPool[chunkId];
    }
    
    activeThreads++;
    
    std::function<bool(size_t, size_t, bool)> downloadRange;
    downloadRange = [&](size_t start, size_t end, bool isFirstAttempt) -> bool {
        httplib::Result res;
        std::string rangeHeader = "bytes=" + std::to_string(start) + "-" + std::to_string(end);
        
        if(info.url.isHttps) {
            httplib::SSLClient cli(info.url.domainName);
            cli.set_connection_timeout(30);
            cli.set_read_timeout(300);
            cli.set_follow_location(true);
            
            size_t received = 0;
            httplib::Headers headers = {{"Range", rangeHeader}};
            res = cli.Get(info.url.path, headers, [&](const char* data, size_t data_len) {
                std::lock_guard<std::mutex> fileLock(fileMtx);
                if(out && out->is_open()) {
                    out->seekp(start + received);
                    out->write(data, data_len);
                    received += data_len;
                    currentChunk->received = received;
                    totalReceived += data_len;
                    
                    if(callback) {
                        callback({activeThreads, totalSize, totalReceived});
                    }
                }
                return true;
            });
        } else {
            httplib::Client cli(info.url.domainName);
            cli.set_connection_timeout(30);
            cli.set_read_timeout(300);
            cli.set_follow_location(true);
            
            size_t received = 0;
            httplib::Headers headers = {{"Range", rangeHeader}};
            res = cli.Get(info.url.path, headers, [&](const char* data, size_t data_len) {
                std::lock_guard<std::mutex> fileLock(fileMtx);
                if(out && out->is_open()) {
                    out->seekp(start + received);
                    out->write(data, data_len);
                    received += data_len;
                    currentChunk->received = received;
                    totalReceived += data_len;
                    
                    if(callback) {
                        callback({activeThreads, totalSize, totalReceived});
                    }
                }
                return true;
            });
        }
        
        if(!res) {
            if(isFirstAttempt && !shouldStop) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
                return downloadRange(start, end, false);
            }
            return false;
        }
        return res->status == 200 || res->status == 206;
    };
    
    // 下载当前块，每次请求1024字节
    size_t remaining = currentChunk->end - currentChunk->start - currentChunk->received;
    size_t pos = currentChunk->start + currentChunk->received;
    
    while(remaining > 0 && !shouldStop) {
        size_t requestSize = std::min(remaining, static_cast<size_t>(1024));
        size_t requestEnd = pos + requestSize - 1;
        
        if(!downloadRange(pos, requestEnd, true)) {
            shouldStop = true;
            break;
        }
        
        remaining -= requestSize;
        pos += requestSize;
    }
    
    if(!shouldStop) {
        std::lock_guard<std::mutex> lock(poolMtx);
        if(currentChunk->received >= (currentChunk->end - currentChunk->start)) {
            currentChunk->completed = true;
        }
    }
    
    int currentActive = --activeThreads;
    
    // 二次分块：当前块完成后，寻找可分割的块
    while(!shouldStop && currentActive > 0) {
        int newChunkId = static_cast<int>(chunkInfoPool.size());
        size_t newStart = 0;
        
        if(trySplitChunk(chunkInfoPool, poolMtx, newChunkId, newStart)) {
            // 创建新线程并管理
            auto newThread = std::make_shared<std::thread>([this, newChunkId, out, callback, totalSize]() {
                downloadChunk(newChunkId, out, callback, totalSize);
            });
            
            std::lock_guard<std::mutex> lock(poolMtx);
            threads.push_back(newThread);
            currentActive = activeThreads;  // 更新当前活跃线程数
        } else {
            break; // 无块可分割
        }
    }
}

bool DownloadClient::download(void (*callback)(callbackData)) {
    if(callback != nullptr) callback({0, 0, 0});
    
    size_t totalSize;
    std::pair<bool, size_t> fileInfo;
    try {
        fileInfo = getFileInfo(info);
    } catch (std::exception &e) {
        if(callback != nullptr) callback({-2, 0, 0});
        throw e;
    }
    
    if(callback != nullptr) callback({0, fileInfo.second, 0});
    
    auto out = std::make_shared<std::ofstream>(info.outputFile, std::ios::binary);
    if(!out->is_open()) {
        throw std::runtime_error("Cannot open output file");
    }
    
    // 预分配文件空间
    if(fileInfo.second > 0) {
        out->seekp(fileInfo.second - 1);
        out->write("\0", 1);  // 写入一个空字符
        out->seekp(0);
        out->flush();
    }
    
    if(fileInfo.second == 0 || !fileInfo.first) {
        // 退回到单线程下载
        info.maxTaskNum = 1;
        httplib::Result res;
        if(info.url.isHttps) {
            httplib::SSLClient cli(info.url.domainName);
            cli.set_connection_timeout(30);
            cli.set_read_timeout(300);
            cli.set_follow_location(true);
            size_t received = 0;
            res = cli.Get(info.url.path, [&](const char* data, size_t data_len) {
                out->write(data, data_len);
                received += data_len;
                if(callback != nullptr) callback({1, fileInfo.second, received});
                return true;
            });
        } else {
            httplib::Client cli(info.url.domainName);
            cli.set_connection_timeout(30);
            cli.set_read_timeout(300);
            cli.set_follow_location(true);
            size_t received = 0;
            res = cli.Get(info.url.path, [&](const char* data, size_t data_len) {
                out->write(data, data_len);
                received += data_len;
                if(callback != nullptr) callback({1, fileInfo.second, received});
                return true;
            });
        }
        
        if(!res) {
            if(res.error() == httplib::Error::ConnectionTimeout)
                throw std::runtime_error("Timeout when connecting");
            else if(res.error() == httplib::Error::Read)
                throw std::runtime_error("Timeout when reading");
            else 
                throw std::runtime_error(std::string("Httplib error code: " + std::to_string(int(res.error()))));
        } else {
            if (res->status != 200) {
                throw std::runtime_error("Server returned status code " + std::to_string(res->status));
            }
        }
        out->close();
        if(callback != nullptr) callback({0, fileInfo.second, fileInfo.second});
        return true;
    }
    
    // 第一次分块：分为大小相等的块（对齐到1MB）
    size_t chunkSize = std::max(static_cast<size_t>(1), (fileInfo.second / info.maxTaskNum / 1024 / 1024)) * 1024 * 1024;
    
    for(size_t i = 0; i < fileInfo.second; i += chunkSize) {
        chunkInfo info;
        info.id = static_cast<int>(chunkInfoPool.size());
        info.start = i;
        info.end = std::min(i + chunkSize - 1, fileInfo.second - 1);
        info.received = 0;
        info.completed = false;
        chunkInfoPool.push_back(info);
    }
    
    totalReceived = 0;
    activeThreads = 0;
    shouldStop = false;
    
    // 启动线程池
    int numThreads = std::min(static_cast<int>(chunkInfoPool.size()), info.maxTaskNum);
    
    for(int i = 0; i < numThreads; i++) {
        auto thread = std::make_shared<std::thread>([this, i, out, callback, fileInfo]() {
            downloadChunk(i, out, callback, fileInfo.second);
        });
        threads.push_back(thread);
    }
    
    // 等待所有线程完成
    for(auto& threadPtr : threads) {
        if(threadPtr && threadPtr->joinable()) {
            threadPtr->join();
        }
    }
    
    out->close();
    
    // 验证下载完整性
    bool allCompleted = true;
    {
        std::lock_guard<std::mutex> lock(poolMtx);
        for(auto& chunk : chunkInfoPool) {
            if(!chunk.completed) {
                allCompleted = false;
                break;
            }
        }
    }
    
    if(callback != nullptr) callback({0, fileInfo.second, totalReceived});
    
    return allCompleted && !shouldStop;
}