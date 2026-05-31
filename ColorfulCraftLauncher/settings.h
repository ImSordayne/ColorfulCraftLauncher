/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\ColorfulCraftLauncher\settings.h
 */
#pragma once

#include <QJsonObject>
#include <filesystem>
#include <QFileInfo>

namespace fs = std::filesystem;

struct Settings : public QJsonObject {
public:
    QFileInfo configFile;
    bool isMobileMode = false;
    bool load(QFileInfo file);
    bool save();
    Settings();
};
extern Settings settings;