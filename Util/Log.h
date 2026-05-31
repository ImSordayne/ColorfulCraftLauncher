#pragma once
#include <QString>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QMutex>
#include <QDir>
#include <type_traits>  // 新增，用于类型判断
#include "Utility.h"

extern QMutex logMtx;

namespace Log {
    enum Level {
        Log,
        Info,
        Debug,
        Warning,
        Error
    };
    
    class Logger {
        QString logFile = "";
    public:
        Logger();
        Logger(const QString& logFile);
    
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;
        Logger(Logger&&) = default;
        Logger& operator=(Logger&&) = default;
    
        bool open(const QString& logFile);
    
        template<typename... Args>
        void log(Level level, Args&&... args) {
            QMutexLocker locker(&logMtx);
            
            QString buffer;
            buffer += "[" + getNowTimeCut() + "] ";
            
            switch(level) {
                case Log:     break;
                case Info:    buffer += "[INFO] "; break;
                case Debug:
                #if BUILD_MODE==Debug
                    buffer += "[DEBUG] "; break;
                #else
                    return;
                #endif
                case Warning: buffer += "[WARNING] "; break;
                case Error:   buffer += "[ERROR] "; break;
            }

            // 将每个参数转换为 QString 并追加到 buffer
            auto append = [&buffer](auto&& arg) {
                using T = std::decay_t<decltype(arg)>;
                if constexpr (std::is_same_v<T, QString>) {
                    buffer += arg;
                } else if constexpr (std::is_same_v<T, std::string>) {
                    buffer += QString::fromStdString(arg);
                } else if constexpr (std::is_convertible_v<T, const char*>) {
                    buffer += QString::fromUtf8(arg);
                } else if constexpr (std::is_same_v<T, QByteArray>) {
                    buffer += QString::fromUtf8(arg);
                } else if constexpr (std::is_arithmetic_v<T>) {
                    buffer += QString::number(arg);
                } else {
                    buffer += QString::fromUtf8(QByteArray::fromRawData(reinterpret_cast<const char*>(&arg), sizeof(arg)));
                }
            };
            (append(std::forward<Args>(args)), ...);

            QFile file(logFile);
            if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
                QTextStream out(&file);
                out << buffer << Qt::endl;
                file.close();
            }
        }
    };
}

extern Log::Logger *logger;