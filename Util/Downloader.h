#pragma once

#include <QObject>
#include <QUrl>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QMutex>
#include <QThreadPool>
#include <QAtomicInt>
#include <QThread>
#include <memory>
#include <vector>

namespace Downloader {

    class CallbackData {
    public:
        CallbackData() = default;
        CallbackData(int connectNum, qint64 total, qint64 received);
        
        qint64 total = 0;
        qint64 received = 0;
        int connectNum = 0;
    };

    class DownloadInfo {
    public:
        QUrl url;
        QString outputFile;
        int maxTaskNum = 4;  // 默认4线程
    };

    // 分块信息
    struct ChunkInfo {
        int id = 0;
        qint64 start = 0;
        qint64 end = 0;
        qint64 received = 0;
        bool completed = false;
        bool inProgress = false;  // 标记是否正在被处理
    };

    // 下载任务 - 继承QObject和QRunnable以支持信号
    class DownloadTask : public QObject, public QRunnable {
        Q_OBJECT

    public:
        DownloadTask(int chunkId, std::shared_ptr<QFile> file, 
                    const DownloadInfo& info, std::vector<ChunkInfo>* pool,
                    QMutex* poolMutex, QMutex* fileMutex,
                    QAtomicInt* activeThreads, QAtomicInt* totalReceived,
                    QAtomicInt* shouldStop, qint64 totalSize);
        
        void run() override;

    signals:
        void progressUpdated(int connectNum, qint64 total, qint64 received);
        void errorOccurred(const QString& error);

    private:
        bool downloadRange(qint64 start, qint64 end, bool isFirstAttempt);
        void downloadChunk(ChunkInfo& chunk);  // 下载单个块（支持动态分割）
        
        int chunkId;
        std::shared_ptr<QFile> file;
        DownloadInfo info;
        std::vector<ChunkInfo>* chunkInfoPool;
        QMutex* poolMutex;
        QMutex* fileMutex;
        QAtomicInt* activeThreads;
        QAtomicInt* totalReceived;
        QAtomicInt* shouldStop;
        qint64 totalSize;
    };

    // 下载客户端
    class DownloadClient : public QObject {
        Q_OBJECT

    public:
        explicit DownloadClient(const DownloadInfo& info, QObject* parent = nullptr);
        ~DownloadClient();

        void download();
        void stop();

    signals:
        void progressUpdated(int activeThreads, qint64 total, qint64 received);
        void finished(bool success);
        void errorOccurred(const QString& error);

    private:
        struct FileInfoResult {
            bool supportsRanges = false;
            qint64 size = 0;
        };
        
        FileInfoResult getFileInfo();
        void downloadSingleThread();
        void downloadMultiThread(qint64 totalSize);
        bool trySplitChunk(int& targetChunkId, qint64& newStart);
        
        DownloadInfo info;
        std::vector<ChunkInfo> chunkInfoPool;
        QMutex poolMutex;
        QMutex fileMutex;
        QAtomicInt totalReceived{0};
        QAtomicInt activeThreads{0};
        QAtomicInt shouldStop{0};
        QThreadPool threadPool;
        QNetworkAccessManager networkManager;
    };

}