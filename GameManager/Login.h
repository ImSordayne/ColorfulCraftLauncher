#pragma once

#include <ColorfulCraftLauncher/settings.h>
#include <QFileInfo>
#include <QString>
#include <QObject>
#include <vector>
#include <chrono>

namespace fs = std::filesystem;

namespace Login{
    extern QFileInfo playerJson;
    
    struct player{
        QString name, uuid, refreshToken, accessToken;
        int loginMode;  // 0:离线, 1:正版
        std::chrono::system_clock::time_point expiredTime;
    };
    
    extern std::vector<player> playerList;

    bool loadPlayers(QFileInfo playerJson);
    void savePlayers();
    player newOfflinePlayer(QString name);
    QString getRefreshTokenImplicit();  // 授权码流程
    QString getRefreshTokenDevice();    // 设备授权流程
    QString getAccessToken(player &p);
    
    bool refreshAccessTokenIfNeeded(player &p);
    bool isTokenValid(const player &p);
}