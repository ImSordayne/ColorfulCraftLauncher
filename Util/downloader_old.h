/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\Util\Downloader.h
 */
#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <atomic>
#include <mutex>
#include <memory>

namespace fs = std::filesystem;

namespace Downloader {
    class callbackData {
    public:
        callbackData();
        callbackData(int connectNum, size_t total, size_t received);
        size_t total = 0, received = 0;
        int connectNum = 0;
    };

    class downloadUrl {
    public:
        downloadUrl();
        downloadUrl(std::string url);
        std::string domainName, path;
        bool isHttps = false;
    };

    class downloadInfo {
    public:
        downloadInfo();
        downloadUrl url;
        fs::path outputFile;
        int maxTaskNum = 4;  // 默认4线程
    };
        
    class DownloadClient {
    public:
        class chunkInfo {
        public:
            chunkInfo();
            int id;
            size_t start, end, received;
            bool completed = false;
        };
    private:
        downloadInfo info;
        std::vector<chunkInfo> chunkInfoPool;
        std::mutex poolMtx;          // 保护chunkInfoPool
        std::mutex fileMtx;          // 专门保护文件写入
        std::atomic<size_t> totalReceived{0};
        std::atomic<int> activeThreads{0};
        std::atomic<bool> shouldStop{false};
        std::vector<std::shared_ptr<std::thread>> threads;  // 管理所有线程

    public:
        DownloadClient(downloadInfo info);
        ~DownloadClient();  // 析构函数确保线程正确结束
        void downloadChunk(int chunkId, std::shared_ptr<std::ofstream> out, 
                           void (*callback)(callbackData), size_t totalSize);
        bool download(void (*callback)(callbackData));
        void stop();  // 添加停止方法
    };
}