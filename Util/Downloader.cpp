#include "Downloader.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QEventLoop>
#include <QThread>
#include <QTimer>
#include <QtGlobal>

namespace Downloader {

// CallbackData 实现
CallbackData::CallbackData(int connectNum, qint64 total, qint64 received)
    : total(total), received(received), connectNum(connectNum)
{
}

// DownloadTask 实现
DownloadTask::DownloadTask(int chunkId, std::shared_ptr<QFile> file,
                           const DownloadInfo& info, std::vector<ChunkInfo>* pool,
                           QMutex* poolMutex, QMutex* fileMutex,
                           QAtomicInt* activeThreads, QAtomicInt* totalReceived,
                           QAtomicInt* shouldStop, qint64 totalSize)
    : chunkId(chunkId), file(file), info(info), chunkInfoPool(pool),
      poolMutex(poolMutex), fileMutex(fileMutex), activeThreads(activeThreads),
      totalReceived(totalReceived), shouldStop(shouldStop),
      totalSize(totalSize)
{
    setAutoDelete(true);
    moveToThread(QThread::currentThread());  // 确保信号能正确发送
}

bool DownloadTask::downloadRange(qint64 start, qint64 end, bool isFirstAttempt) {
    QNetworkRequest request(info.url);
    
    QString rangeHeader = QString("bytes=%1-%2").arg(start).arg(end);
    request.setRawHeader("Range", rangeHeader.toUtf8());
    request.setTransferTimeout(30000);  // 30秒超时
    
    QNetworkReply* reply = nullptr;
    
    // 获取当前块信息
    ChunkInfo* currentChunk = nullptr;
    {
        QMutexLocker locker(poolMutex);
        if (chunkId >= static_cast<int>(chunkInfoPool->size())) {
            return false;
        }
        currentChunk = &(*chunkInfoPool)[chunkId];
    }
    
    QEventLoop loop;
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    
    // 创建临时的网络管理器
    QNetworkAccessManager tempManager;
    reply = tempManager.get(request);
    
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timeoutTimer, &QTimer::timeout, [&]() {
        if (reply && reply->isRunning()) {
            reply->abort();
            loop.quit();
        }
    });
    
    timeoutTimer.start(30000);  // 30秒超时
    loop.exec();
    
    bool success = false;
    if (reply->error() == QNetworkReply::NoError) {
        int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (statusCode == 200 || statusCode == 206) {
            QByteArray data = reply->readAll();
            
            {
                QMutexLocker fileLocker(fileMutex);
                if (file && file->isOpen()) {
                    file->seek(start);
                    qint64 written = file->write(data);
                    if (written == data.size()) {
                        {
                            QMutexLocker poolLocker(poolMutex);
                            if (chunkId < static_cast<int>(chunkInfoPool->size())) {
                                (*chunkInfoPool)[chunkId].received += written;
                            }
                        }
                        totalReceived->fetchAndAddRelaxed(static_cast<int>(written));
                        
                        // 发送进度信号
                        emit progressUpdated(activeThreads->loadRelaxed(), totalSize, totalReceived->loadRelaxed());
                        success = true;
                    }
                }
            }
        }
    }
    
    timeoutTimer.stop();
    reply->deleteLater();
    
    if (!success && isFirstAttempt && shouldStop->loadRelaxed() == 0) {
        QThread::msleep(1000);  // 等待1秒后重试
        return downloadRange(start, end, false);
    }
    
    return success;
}

void DownloadTask::downloadChunk(ChunkInfo& chunk) {
    qint64 remaining = (chunk.end - chunk.start + 1) - chunk.received;
    qint64 pos = chunk.start + chunk.received;
    
    while (remaining > 0 && shouldStop->loadRelaxed() == 0) {
        // 如果剩余大小大于最小块大小（128KB），尝试分割
        if (remaining > 128 * 1024) {
            bool chunkSplit = false;
            
            {
                QMutexLocker locker(poolMutex);
                // 确保块还没有被分割过，并且足够大可以分割
                if (chunk.id < static_cast<int>(chunkInfoPool->size())) {
                    ChunkInfo& currentChunk = (*chunkInfoPool)[chunk.id];
                    qint64 currentChunkSize = currentChunk.end - currentChunk.start + 1;
                    
                    // 如果当前块大小大于256KB，分割成两个
                    if (currentChunkSize > 256 * 1024) {
                        qint64 mid = currentChunk.start + (currentChunkSize / 2);
                        // 对齐到1KB
                        mid = ((mid + 1023) / 1024) * 1024;
                        
                        if (mid > currentChunk.start && mid < currentChunk.end) {
                            ChunkInfo newChunk;
                            newChunk.id = static_cast<int>(chunkInfoPool->size());
                            newChunk.start = mid;
                            newChunk.end = currentChunk.end;
                            newChunk.received = 0;
                            newChunk.completed = false;
                            newChunk.inProgress = false;
                            
                            // 更新当前块的范围
                            currentChunk.end = mid - 1;
                            
                            chunkInfoPool->push_back(newChunk);
                            chunkSplit = true;
                            
                            // 更新当前chunk对象的引用
                            chunk = currentChunk;
                        }
                    }
                }
            }
            
            if (chunkSplit) {
                // 重新计算剩余大小
                remaining = (chunk.end - chunk.start + 1) - chunk.received;
                pos = chunk.start + chunk.received;
                continue;
            }
        }
        
        // 正常下载小块数据（每次1KB）
        qint64 requestSize = qMin(remaining, static_cast<qint64>(1024));
        qint64 requestEnd = pos + requestSize - 1;
        
        if (!downloadRange(pos, requestEnd, true)) {
            shouldStop->fetchAndStoreRelaxed(1);
            break;
        }
        
        // 更新块进度
        {
            QMutexLocker locker(poolMutex);
            if (chunk.id < static_cast<int>(chunkInfoPool->size())) {
                (*chunkInfoPool)[chunk.id].received += requestSize;
                chunk.received = (*chunkInfoPool)[chunk.id].received;
            }
        }
        
        remaining -= requestSize;
        pos += requestSize;
    }
}

void DownloadTask::run() {
    activeThreads->fetchAndAddRelaxed(1);
    
    // 持续工作直到所有块完成或收到停止信号
    while (shouldStop->loadRelaxed() == 0) {
        ChunkInfo currentChunk;
        bool hasChunk = false;
        
        // 获取一个未完成的块
        {
            QMutexLocker locker(poolMutex);
            for (size_t i = 0; i < chunkInfoPool->size(); i++) {
                auto& chunk = (*chunkInfoPool)[i];
                if (!chunk.completed && !chunk.inProgress) {
                    chunk.inProgress = true;
                    currentChunk = chunk;
                    hasChunk = true;
                    break;
                }
            }
        }
        
        if (!hasChunk) {
            break;  // 没有更多块了
        }
        
        // 下载这个块
        downloadChunk(currentChunk);
        
        // 标记块完成
        {
            QMutexLocker locker(poolMutex);
            if (currentChunk.id < static_cast<int>(chunkInfoPool->size())) {
                auto& chunk = (*chunkInfoPool)[currentChunk.id];
                chunk.completed = true;
                chunk.inProgress = false;
                
                // 验证是否完整下载
                if (chunk.received >= (chunk.end - chunk.start + 1)) {
                    chunk.completed = true;
                }
            }
        }
    }
    
    activeThreads->fetchAndAddRelaxed(-1);
}

// DownloadClient 实现
DownloadClient::DownloadClient(const DownloadInfo& info, QObject* parent)
    : QObject(parent), info(info)
{
    threadPool.setMaxThreadCount(info.maxTaskNum);
}

DownloadClient::~DownloadClient() {
    stop();
    threadPool.waitForDone();
}

void DownloadClient::stop() {
    shouldStop.fetchAndStoreRelaxed(1);
}

DownloadClient::FileInfoResult DownloadClient::getFileInfo() {
    FileInfoResult result;
    
    QNetworkRequest request(info.url);
    request.setTransferTimeout(30000);
    
    QNetworkReply* reply = networkManager.head(request);
    
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    
    if (reply->error() != QNetworkReply::NoError) {
        QString error = QString("Network error: %1").arg(reply->errorString());
        emit errorOccurred(error);
        reply->deleteLater();
        return result;
    }
    
    int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (statusCode != 200 && statusCode != 206) {
        QString error = QString("Server returned status code %1").arg(statusCode);
        emit errorOccurred(error);
        reply->deleteLater();
        return result;
    }
    
    // 获取文件大小
    QVariant contentLength = reply->header(QNetworkRequest::ContentLengthHeader);
    if (contentLength.isValid()) {
        result.size = contentLength.toLongLong();
    }
    
    // 检查是否支持断点续传
    QByteArray acceptRanges = reply->rawHeader("Accept-Ranges");
    if (acceptRanges == "bytes") {
        result.supportsRanges = true;
    }
    
    reply->deleteLater();
    return result;
}

void DownloadClient::downloadSingleThread() {
    QNetworkRequest request(info.url);
    request.setTransferTimeout(300000);  // 3分钟超时
    
    QFile file(info.outputFile);
    if (!file.open(QIODevice::WriteOnly)) {
        emit errorOccurred("Cannot open output file: " + info.outputFile);
        return;
    }
    
    QNetworkReply* reply = networkManager.get(request);
    
    qint64 received = 0;
    qint64 total = 0;
    
    QObject::connect(reply, &QNetworkReply::downloadProgress, [&](qint64 bytesReceived, qint64 bytesTotal) {
        received = bytesReceived;
        total = bytesTotal;
        emit progressUpdated(1, total, received);
    });
    
    QObject::connect(reply, &QNetworkReply::readyRead, [&]() {
        file.write(reply->readAll());
    });
    
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    
    if (reply->error() != QNetworkReply::NoError) {
        emit errorOccurred(QString("Download error: %1").arg(reply->errorString()));
        reply->deleteLater();
        file.close();
        return;
    }
    
    file.close();
    reply->deleteLater();
    
    emit finished(true);
}

bool DownloadClient::trySplitChunk(int& targetChunkId, qint64& newStart) {
    QMutexLocker locker(&poolMutex);
    
    for (size_t i = 0; i < chunkInfoPool.size(); i++) {
        if (!chunkInfoPool[i].completed && 
            (chunkInfoPool[i].end - chunkInfoPool[i].start) > 2048) {  // 大于2KB
            
            qint64 chunkSize = chunkInfoPool[i].end - chunkInfoPool[i].start;
            qint64 splitPoint = chunkInfoPool[i].start + (chunkSize / 2);
            // 对齐到1KB
            splitPoint = ((splitPoint + 1023) / 1024) * 1024;
            
            if (splitPoint > chunkInfoPool[i].start && splitPoint <= chunkInfoPool[i].end) {
                qint64 originalEnd = chunkInfoPool[i].end;
                
                ChunkInfo newChunk;
                newChunk.id = static_cast<int>(chunkInfoPool.size());
                newChunk.start = splitPoint;
                newChunk.end = originalEnd;
                newChunk.received = 0;
                newChunk.completed = false;
                newChunk.inProgress = false;
                
                chunkInfoPool[i].end = splitPoint - 1;
                
                targetChunkId = newChunk.id;
                newStart = newChunk.start;
                chunkInfoPool.push_back(newChunk);
                return true;
            }
        }
    }
    return false;
}

void DownloadClient::downloadMultiThread(qint64 totalSize) {
    auto file = std::make_shared<QFile>(info.outputFile);
    if (!file->open(QIODevice::ReadWrite)) {
        emit errorOccurred("Cannot open output file: " + info.outputFile);
        return;
    }
    
    // 预分配文件空间
    if (totalSize > 0) {
        file->resize(totalSize);
    }
    
    // 计算初始分块大小
    int targetChunks = info.maxTaskNum * 4;  // 初始块数是线程数的4倍
    qint64 chunkSize = totalSize / targetChunks;
    
    // 限制块大小范围：最小128KB，最大5MB
    if (chunkSize < 128 * 1024) {
        chunkSize = 128 * 1024;
    }
    if (chunkSize > 5 * 1024 * 1024) {
        chunkSize = 5 * 1024 * 1024;
    }
    
    // 对齐到1MB边界
    chunkSize = (chunkSize / (1024 * 1024)) * 1024 * 1024;
    if (chunkSize < 1024 * 1024) {
        chunkSize = 1024 * 1024;  // 最小1MB
    }
    
    chunkInfoPool.clear();
    for (qint64 i = 0; i < totalSize; i += chunkSize) {
        ChunkInfo info;
        info.id = static_cast<int>(chunkInfoPool.size());
        info.start = i;
        info.end = qMin(i + chunkSize - 1, totalSize - 1);
        info.received = 0;
        info.completed = false;
        info.inProgress = false;
        chunkInfoPool.push_back(info);
    }
    
    totalReceived.fetchAndStoreRelaxed(0);
    activeThreads.fetchAndStoreRelaxed(0);
    shouldStop.fetchAndStoreRelaxed(0);
    
    int numThreads = qMin(static_cast<int>(chunkInfoPool.size()), info.maxTaskNum);
    if (numThreads < 1) numThreads = 1;
    
    QVector<DownloadTask*> tasks;
    for (int i = 0; i < numThreads; i++) {
        DownloadTask* task = new DownloadTask(i, file, this->info, &chunkInfoPool, 
                                               &poolMutex, &fileMutex, &activeThreads,
                                               &totalReceived, &shouldStop, totalSize);
        
        // 连接任务的信号到客户端的信号
        connect(task, &DownloadTask::progressUpdated, this, &DownloadClient::progressUpdated);
        connect(task, &DownloadTask::errorOccurred, this, &DownloadClient::errorOccurred);
        
        tasks.append(task);
        threadPool.start(task);
    }
    
    threadPool.waitForDone();
    
    file->close();
    
    bool allCompleted = true;
    {
        QMutexLocker locker(&poolMutex);
        for (auto& chunk : chunkInfoPool) {
            if (!chunk.completed) {
                allCompleted = false;
                break;
            }
        }
    }
    
    emit finished(allCompleted && shouldStop.loadRelaxed() == 0);
}

void DownloadClient::download() {
    // 获取文件信息
    FileInfoResult fileInfo = getFileInfo();
    
    if (fileInfo.size == 0) {
        emit errorOccurred("Cannot get file size or file is empty");
        return;
    }
    
    // 如果不支持断点续传或文件太小，使用单线程下载
    if (!fileInfo.supportsRanges || fileInfo.size < 1024 * 1024) {  // 小于1MB用单线程
        downloadSingleThread();
    } else {
        downloadMultiThread(fileInfo.size);
    }
}

}