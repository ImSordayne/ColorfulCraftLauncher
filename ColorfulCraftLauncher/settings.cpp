/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\ColorfulCraftLauncher\settings.cpp
 */
/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\ColorfulCraftLauncher\settings.cpp
 */
#include "settings.h"
#include <Util/Utility.h>
#include <Util/Log.h>
#include <QString>
#include <string>
#include <QFile>
#include <QByteArray>
#include <QJsonDocument>
#include <stdexcept>

Settings settings;

Settings::Settings() {}

bool Settings::load(QFileInfo file) {
    logger->open(file.path() + "/Logs/CCL-" + getNowTimeCut("%Y-%m-%d-%H-%M-%S").c_str() + ".log");
    try {
        QFile f(file.path());
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            throw std::runtime_error("Failed to open config file: " + file.path().toStdString());
        }
        QByteArray data = f.readAll();
        f.close();
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(data, &error);
        if(error.error != QJsonParseError::NoError) {
            throw std::runtime_error("Failed to parse config file: " + file.path().toStdString());
        }

        static_cast<QJsonObject&>(*this) = doc.object();
        configFile = file;
    } catch(...) {
        return false;
    }
    return true;
}

bool Settings::save() {
    try {
        QFile f(configFile.path());
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            throw std::runtime_error("Failed to open config file: " + configFile.path().toStdString());
        }
        QJsonDocument doc(*this);
        f.write(doc.toJson(QJsonDocument::Indented));
        f.close();
    } catch(...) {
        return false;
    }
    return true;
}