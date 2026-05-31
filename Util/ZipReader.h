#pragma once
#include <QObject>
#include <QString>
#include <QDir>
#include <QList>

struct fileInfo {
    QString dir;
    bool isDirectory, isEncrypted;
    size_t size;
};

class ZipReader : public QObject {
    Q_OBJECT
    QDir file;
    QString password;
    QList<fileInfo> files;
    int openErrorCode = 0;
signals:
    void finish(int code);
public:
    ZipReader(QDir file,QString password = "");
    void open(QDir file, QString password = "");
    int getOpenErrorCode();

    QList<fileInfo> getFiles(QString path = "/");
    void unZip(QString filePath, QDir outputPath);
    void setPassword(QString password);
};