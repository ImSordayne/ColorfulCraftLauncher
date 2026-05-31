#include "Login.h"
#include <Util/Log.h>
#include <Util/Utility.h>
#include <QOAuth2AuthorizationCodeFlow>
#include <QOAuth2DeviceAuthorizationFlow>
#include <QUrl>
#include <QUrlQuery>
#include <QNetworkReply>
#include <QNetworkAccessManager>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QFile>
#include <QByteArray>
#include <QThread>
#include <QRegularExpression>

// 全局变量声明
extern Log::Logger* logger;
extern Settings settings;  // Settings继承自QJsonObject

std::vector<Login::player> Login::playerList;
QFileInfo Login::playerJson;

std::string getLogingHtml() {
    QFile file(":/loging.html");
    if (file.open(QIODevice::ReadOnly)) {
        QByteArray data = file.readAll();
        return std::string(reinterpret_cast<const char*>(data.constData()), data.size());
    }
    return "";
}

bool Login::loadPlayers(QFileInfo playerJsonPath) {
    if (fs::exists(playerJsonPath.path().toStdString())) {
        QFile file(playerJsonPath.path());
        if (!file.open(QIODevice::ReadOnly)) {
            logger->log(Log::Error, "Failed to open config file: ", playerJsonPath.path().toStdString());
            return false;
        }
        
        QByteArray data = file.readAll();
        
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(data, &error);
        if(error.error != QJsonParseError::NoError) {
            logger->log(Log::Error, "Failed to parse config file: ", playerJsonPath.path().toStdString());
            file.close();
            return false;
        }

        QJsonObject j = doc.object();
        if(j.contains("offline")) {
            QJsonArray offlineArray = j["offline"].toArray();
            for (int i = 0; i < offlineArray.size(); i++) {
                QJsonObject pj = offlineArray[i].toObject();
                if (pj.contains("name") && pj.contains("uuid")) {
                    player p;
                    p.name = pj["name"].toString();
                    p.uuid = pj["uuid"].toString();
                    p.accessToken = pj["uuid"].toString();
                    p.loginMode = 0;
                    playerList.push_back(p);
                } else {
                    logger->log(Log::Warning, "Invalid offline player");
                }
            }
        }
        if(j.contains("online")) {
            QJsonArray onlineArray = j["online"].toArray();
            for (int i = 0; i < onlineArray.size(); i++) {
                QJsonObject pj = onlineArray[i].toObject();
                if (pj.contains("name") && pj.contains("uuid") && pj.contains("refresh_token_cyphertext")) {
                    player p;
                    p.name = pj["name"].toString();
                    p.uuid = pj["uuid"].toString();
                    // Settings继承自QJsonObject，可以直接使用[]操作符
                    QString password = settings["ccl"].toObject()["pwd"].toString();
                    p.refreshToken = QString::fromStdString(
                        dec(password.toStdString(), pj["refresh_token_cyphertext"].toString().toStdString())
                    );
                    p.loginMode = 1;
                    playerList.push_back(p);
                } else {
                    logger->log(Log::Warning, "Invalid online player");
                }
            }
        }
        file.close();
        return true;
    }
    logger->log(Log::Info, "Player json not exists.");
    return false;
}

void Login::savePlayers() {
    QJsonArray offline, online;
    for(player &p : playerList) {
        if(p.loginMode == 0) {
            QJsonObject pj;
            pj["name"] = p.name;
            pj["uuid"] = p.uuid;
            offline.push_back(pj);
        } else if(p.loginMode == 1) {
            QJsonObject pj;
            pj["name"] = p.name;
            pj["uuid"] = p.uuid;
            // Settings继承自QJsonObject，可以直接使用[]操作符
            QString password = settings["ccl"].toObject()["pwd"].toString();
            pj["refresh_token_cyphertext"] = QString::fromStdString(
                enc(p.refreshToken.toStdString(), password.toStdString())
            );
            online.push_back(pj);
        }
    }
    QJsonObject j;
    j["online"] = online;
    j["offline"] = offline;

    QJsonDocument doc(j);
    QFile file(playerJson.path());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        logger->log(Log::Error, "Failed to open config file: ", playerJson.path().toStdString());
        return;
    }
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
}

Login::player Login::newOfflinePlayer(QString name) {
    Login::player p;
    p.loginMode = 0;
    p.name = name;
    p.uuid = QString::fromStdString(getUUID(name.toStdString()));
    p.accessToken = p.uuid;
    return p;
}

// 全局OAuth2对象
static QOAuth2AuthorizationCodeFlow* oauth2Flow = nullptr;
static QOAuth2DeviceAuthorizationFlow* deviceFlow = nullptr;
static QTcpServer* localServer = nullptr;
static QNetworkAccessManager* networkManager = nullptr;

// 初始化网络管理器
static void initNetworkManager() {
    if (!networkManager) {
        networkManager = new QNetworkAccessManager();
    }
}

// 打开浏览器进行授权
void openBrowser(QString url) {
    std::string command = "";
    #ifdef _WIN32
        command += "start \"\" \"";
    #elif defined(__APPLE__)
        command += "open \"";
    #else
        command += "xdg-open \"";
    #endif
    command += url.toStdString();
    command += "\"";
    system(command.c_str());
}

// 获取授权码流程的refreshToken
QString Login::getRefreshTokenImplicit() {
    initNetworkManager();
    
    if (!oauth2Flow) {
        oauth2Flow = new QOAuth2AuthorizationCodeFlow();
        
        oauth2Flow->setClientIdentifier("11ec89de-5842-40d9-bb6b-57b37cb01f80");
        oauth2Flow->setAuthorizationUrl(QUrl("https://login.live.com/oauth20_authorize.srf"));
        oauth2Flow->setAccessTokenUrl(QUrl("https://login.live.com/oauth20_token.srf"));
        oauth2Flow->setScope("XboxLive.signin offline_access");
        
        // Qt6中可能不需要setModifyParametersFunction，直接设置redirect_uri即可
        // 如果必须设置，使用简单的方式
        
        // 启动本地服务器接收回调
        localServer = new QTcpServer();
        if (localServer->listen(QHostAddress::LocalHost, 6410)) {
            QObject::connect(localServer, &QTcpServer::newConnection, [=]() {
                QTcpSocket* socket = localServer->nextPendingConnection();
                QByteArray requestData = socket->readAll();
                
                // 解析请求获取code参数
                QString requestStr = QString::fromUtf8(requestData);
                QRegularExpression re("code=([^&\\s]+)");
                QRegularExpressionMatch match = re.match(requestStr);
                if (match.hasMatch()) {
                    QString code = match.captured(1);
                    
                    // 发送成功响应页面
                    QFile loggingHtml(":/logging.html");
                    QString response;
                    if (loggingHtml.open(QIODevice::ReadOnly)) {
                        response = QString::fromUtf8(loggingHtml.readAll());
                    } else {
                        response = "<html><body><h1>Authorization successful!</h1><p>You can close this window and return to the launcher.</p></body></html>";
                    }
                    
                    QByteArray responseData = response.toUtf8();
                    socket->write("HTTP/1.1 200 OK\r\n");
                    socket->write("Content-Type: text/html\r\n");
                    socket->write("Content-Length: " + QByteArray::number(responseData.size()) + "\r\n");
                    socket->write("\r\n");
                    socket->write(responseData);
                    socket->flush();
                    socket->disconnectFromHost();
                    
                    // 用code换取token
                    QUrlQuery query;
                    query.addQueryItem("client_id", oauth2Flow->clientIdentifier());
                    query.addQueryItem("code", code);
                    query.addQueryItem("grant_type", "authorization_code");
                    query.addQueryItem("redirect_uri", "http://localhost:6410/");
                    
                    QNetworkRequest tokenRequest(oauth2Flow->accessTokenUrl());
                    tokenRequest.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
                    
                    QNetworkReply* reply = networkManager->post(tokenRequest, query.toString(QUrl::FullyEncoded).toUtf8());
                    QObject::connect(reply, &QNetworkReply::finished, [=]() {
                        if (reply->error() == QNetworkReply::NoError) {
                            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
                            QVariantMap map = doc.object().toVariantMap();
                            oauth2Flow->setToken(map["access_token"].toString());
                            oauth2Flow->setRefreshToken(map["refresh_token"].toString());
                            // 发射granted信号
                            oauth2Flow->granted();
                        } else {
                            // 发射error信号，只传递错误字符串
                            oauth2Flow->error(QStringLiteral("network_error"), reply->errorString(), QUrl());
                        }
                        reply->deleteLater();
                    });
                }
                socket->deleteLater();
            });
        }
    }

    // 打开授权页面
    QUrl authUrl = oauth2Flow->authorizationUrl();
    QUrlQuery query(authUrl.query());
    query.addQueryItem("redirect_uri", "http://localhost:6410/");
    authUrl.setQuery(query);
    openBrowser(authUrl.toString());
    
    // 等待token响应
    QEventLoop loop;
    QString refreshToken;
    QObject::connect(oauth2Flow, &QOAuth2AuthorizationCodeFlow::granted, [&]() {
        refreshToken = oauth2Flow->refreshToken();
        loop.quit();
    });
    QObject::connect(oauth2Flow, &QOAuth2AuthorizationCodeFlow::error, [&](const QString& error,const QString& errorDescription, const QUrl &uri) {
        logger->log(Log::Error,
                    QString("OAuth2 error: %1, description: %2, uri: %3")
                    .arg(error, errorDescription, uri.toString()));
        loop.quit();
    });
    
    loop.exec();
    
    return refreshToken;
}

// 获取设备授权流程的refreshToken
QString Login::getRefreshTokenDevice() {
    initNetworkManager();
    
    if (!deviceFlow) {
        deviceFlow = new QOAuth2DeviceAuthorizationFlow();
        
        deviceFlow->setClientIdentifier("11ec89de-5842-40d9-bb6b-57b37cb01f80");
        deviceFlow->setScope("XboxLive.signin offline_access");
        deviceFlow->setAuthorizationUrl(QUrl("https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode"));
        deviceFlow->setTokenUrl(QUrl("https://login.microsoftonline.com/consumers/oauth2/v2.0/token"));
    }
    
    QEventLoop loop;
    QString refreshToken;
    
    // Qt6中设备授权流程的信号
    QObject::connect(deviceFlow, &QOAuth2DeviceAuthorizationFlow::authorizeWithUserCode, 
        [](const QUrl& verificationUrl, const QString& userCode, const QUrl &completeVerificationUrl) {
            copyTextToClipboard(userCode);
            logger->log(Log::Info, "请在浏览器中打开: ", verificationUrl.toString().toStdString());
            logger->log(Log::Info, "并输入验证码: ", userCode.toStdString());
            openBrowser(verificationUrl.toString());
        }
    );

    QObject::connect(deviceFlow, &QOAuth2DeviceAuthorizationFlow::granted, [&]() {
        refreshToken = deviceFlow->refreshToken();
        loop.quit();
    });
    
    QObject::connect(deviceFlow, &QOAuth2AuthorizationCodeFlow::error, [&](const QString& error,const QString& errorDescription, const QUrl &uri) {
        logger->log(Log::Error,
                    QString("OAuth2 error: %1, description: %2, uri: %3")
                    .arg(error, errorDescription, uri.toString()));
        loop.quit();
    });
    
    deviceFlow->grant();
    loop.exec();
    
    return refreshToken;
}

// 完成Xbox和Minecraft认证
static QString completeMinecraftAuth(const QString& msAccessToken, Login::player& p) {
    initNetworkManager();
    QEventLoop loop;
    
    // 1. XBL认证
    QJsonObject xblRequest;
    QJsonObject properties;
    properties["AuthMethod"] = "RPS";
    properties["SiteName"] = "user.auth.xboxlive.com";
    properties["RpsTicket"] = "d=" + msAccessToken;
    xblRequest["Properties"] = properties;
    xblRequest["RelyingParty"] = "http://auth.xboxlive.com";
    xblRequest["TokenType"] = "JWT";
    
    QNetworkRequest xblReq(QUrl("https://user.auth.xboxlive.com/user/authenticate"));
    xblReq.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    QNetworkReply* xblReply = networkManager->post(xblReq, QJsonDocument(xblRequest).toJson());
    QObject::connect(xblReply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    
    if (xblReply->error() != QNetworkReply::NoError) {
        xblReply->deleteLater();
        throw std::runtime_error("XBL auth failed");
    }
    
    QJsonDocument xblDoc = QJsonDocument::fromJson(xblReply->readAll());
    QString xblToken = xblDoc.object()["Token"].toString();
    QString uhs = xblDoc.object()["DisplayClaims"].toObject()["xui"].toArray()[0].toObject()["uhs"].toString();
    xblReply->deleteLater();
    
    // 2. XSTS认证
    QJsonObject xstsRequest;
    QJsonObject xstsProperties;
    xstsProperties["SandboxId"] = "RETAIL";
    QJsonArray userTokens;
    userTokens.append(xblToken);
    xstsProperties["UserTokens"] = userTokens;
    xstsRequest["Properties"] = xstsProperties;
    xstsRequest["RelyingParty"] = "rp://api.minecraftservices.com/";
    xstsRequest["TokenType"] = "JWT";
    
    QNetworkRequest xstsReq(QUrl("https://xsts.auth.xboxlive.com/xsts/authorize"));
    xstsReq.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    QNetworkReply* xstsReply = networkManager->post(xstsReq, QJsonDocument(xstsRequest).toJson());
    QObject::connect(xstsReply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    
    if (xstsReply->error() != QNetworkReply::NoError) {
        xstsReply->deleteLater();
        throw std::runtime_error("XSTS auth failed");
    }
    
    QJsonDocument xstsDoc = QJsonDocument::fromJson(xstsReply->readAll());
    QString xstsToken = xstsDoc.object()["Token"].toString();
    xstsReply->deleteLater();
    
    // 3. Minecraft认证
    QJsonObject mcRequest;
    mcRequest["identityToken"] = "XBL3.0 x=" + uhs + ";" + xstsToken;
    
    QNetworkRequest mcReq(QUrl("https://api.minecraftservices.com/authentication/login_with_xbox"));
    mcReq.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    QNetworkReply* mcReply = networkManager->post(mcReq, QJsonDocument(mcRequest).toJson());
    QObject::connect(mcReply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    
    if (mcReply->error() != QNetworkReply::NoError) {
        mcReply->deleteLater();
        throw std::runtime_error("Minecraft auth failed");
    }
    
    QJsonDocument mcDoc = QJsonDocument::fromJson(mcReply->readAll());
    QString mcAccessToken = mcDoc.object()["access_token"].toString();
    mcReply->deleteLater();
    
    // 4. 获取玩家信息
    QNetworkRequest profileReq(QUrl("https://api.minecraftservices.com/minecraft/profile"));
    profileReq.setRawHeader("Authorization", ("Bearer " + mcAccessToken).toUtf8());
    
    QNetworkReply* profileReply = networkManager->get(profileReq);
    QObject::connect(profileReply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    
    if (profileReply->error() != QNetworkReply::NoError) {
        profileReply->deleteLater();
        throw std::runtime_error("Profile fetch failed");
    }
    
    QJsonDocument profileDoc = QJsonDocument::fromJson(profileReply->readAll());
    p.uuid = profileDoc.object()["id"].toString();
    p.name = profileDoc.object()["name"].toString();
    p.accessToken = mcAccessToken;
    p.expiredTime = std::chrono::system_clock::now() + std::chrono::seconds(86340);
    profileReply->deleteLater();
    
    return p.accessToken;
}

// 获取accessToken
QString Login::getAccessToken(player &p) {
    initNetworkManager();
    
    if (!oauth2Flow) {
        oauth2Flow = new QOAuth2AuthorizationCodeFlow();
        oauth2Flow->setClientIdentifier("11ec89de-5842-40d9-bb6b-57b37cb01f80");
        oauth2Flow->setAccessTokenUrl(QUrl("https://login.live.com/oauth20_token.srf"));
    }
    
    oauth2Flow->setRefreshToken(p.refreshToken);
    
    QEventLoop loop;
    QString accessToken;
    bool needReauth = false;
    
    QObject::connect(oauth2Flow, &QOAuth2AuthorizationCodeFlow::granted, [&]() {
        // 获取新的MS access token
        QString newAccessToken = oauth2Flow->token();
        
        // 更新refresh token
        QString newRefreshToken = oauth2Flow->refreshToken();
        if (!newRefreshToken.isEmpty()) {
            p.refreshToken = newRefreshToken;
        }
        
        // 完成Minecraft认证
        try {
            accessToken = completeMinecraftAuth(newAccessToken, p);
            loop.quit();
        } catch (const std::exception& e) {
            logger->log(Log::Error, "Minecraft auth error: ", e.what());
            loop.quit();
        }
    });
    
    QObject::connect(oauth2Flow, &QOAuth2AuthorizationCodeFlow::error, [&](const QString& errorString) {
        if (errorString.contains("invalid_grant") || errorString.contains("AADSTS700082") ||
            errorString.contains("AADSTS70008") || errorString.contains("AADSTS50173")) {
            // 需要重新授权
            needReauth = true;
        }
        loop.quit();
    });
    
    // Qt6中使用refreshAccessToken
    oauth2Flow->refreshAccessToken();
    loop.exec();
    
    if (needReauth) {
        QString newRefreshToken = getRefreshTokenImplicit();
        if (!newRefreshToken.isEmpty()) {
            p.refreshToken = newRefreshToken;
            return getAccessToken(p);
        }
    }
    
    return accessToken;
}

// 检查token是否有效
bool Login::isTokenValid(const player &p) {
    auto now = std::chrono::system_clock::now();
    return !p.accessToken.isEmpty() && now < p.expiredTime;
}

// 如果需要则刷新token
bool Login::refreshAccessTokenIfNeeded(player &p) {
    if (!isTokenValid(p)) {
        QString newToken = getAccessToken(p);
        return !newToken.isEmpty();
    }
    return true;
}