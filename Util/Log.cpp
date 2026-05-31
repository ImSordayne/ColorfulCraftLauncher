/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\Util\Log.cpp
 */
#include "Log.h"
#include "Utility.h"
#include <QDir>

QMutex logMtx;

using Logger = Log::Logger;

Logger::Logger(const QString& logFile) {
    this->open(logFile);
}

Logger::Logger() {}

bool Logger::open(const QString& logFile) {
    QMutexLocker locker(&logMtx);
    this->logFile = logFile;
    bool ret = true;

    QFileInfo fileInfo(logFile);
    QString parentDir = fileInfo.absolutePath();
    
    if(!parentDir.isEmpty()) {
        QDir dir;
        if(!dir.exists(parentDir)) {
            ret = ret && dir.mkpath(parentDir);
        }
    }
    
    QFile file(logFile);
    bool isOpen = file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
    if(isOpen) {
        file.close();
    }
    
    return ret && isOpen;
}

Log::Logger *logger;