/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\Util\Utility.cpp
 */
#include "Utility.h"
#include <chrono>
#include <regex>
#include <string>
#include <map>
#include <iomanip>
#include <sstream>
#include <QFile>
#include "log.h" 
#include <ColorfulCraftLauncher/settings.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/md5.h>

std::string getNowTimeCut(std::string format) {
    auto now = std::chrono::system_clock::now();
    auto now_time_t = std::chrono::system_clock::to_time_t(now);
    auto now_tm = std::localtime(&now_time_t);
    
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::map<std::string, std::string> timeValues;
    
    char buffer[100];
    
    std::strftime(buffer, sizeof(buffer), "%Y", now_tm);
    timeValues["%Y"] = buffer;
    
    std::strftime(buffer, sizeof(buffer), "%m", now_tm);
    timeValues["%m"] = buffer;
    
    std::strftime(buffer, sizeof(buffer), "%d", now_tm);
    timeValues["%d"] = buffer;
    
    std::strftime(buffer, sizeof(buffer), "%H", now_tm);
    timeValues["%H"] = buffer;
    
    std::strftime(buffer, sizeof(buffer), "%M", now_tm);
    timeValues["%M"] = buffer;
    
    std::strftime(buffer, sizeof(buffer), "%S", now_tm);
    timeValues["%S"] = buffer;
    
    std::stringstream ms_ss;
    ms_ss << std::setfill('0') << std::setw(3) << ms.count();
    timeValues["%ms"] = ms_ss.str();
    timeValues["%datetime"] = buffer;
    
    std::string result = format;
    for (const auto& [key, value] : timeValues) {
        size_t pos = 0;
        while ((pos = result.find(key, pos)) != std::string::npos) {
            result.replace(pos, key.length(), value);
            pos += value.length();
        }
    }
    
    return result;
}

std::string enc(const std::string& s, const std::string& p) {
    std::string r(48 + s.size(), 0);
    int l, m;
    RAND_bytes((unsigned char*)r.data(), 24);
    PKCS5_PBKDF2_HMAC(p.data(), p.size(), (unsigned char*)r.data(), 8, 10000, EVP_sha256(), 32, (unsigned char*)r.data() + 48);
    EVP_CIPHER_CTX* c = EVP_CIPHER_CTX_new();
    EVP_EncryptInit_ex(c, EVP_aes_256_cbc(), 0, (unsigned char*)r.data() + 48, (unsigned char*)r.data() + 8);
    EVP_EncryptUpdate(c, (unsigned char*)r.data() + 24, &l, (unsigned char*)s.data(), s.size());
    EVP_EncryptFinal_ex(c, (unsigned char*)r.data() + 24 + l, &m);
    EVP_CIPHER_CTX_free(c);
    return r.substr(0, 24 + l + m);
}

std::string dec(const std::string& s, const std::string& p) {
    if (s.size() < 24) return "";
    unsigned char k[32];
    PKCS5_PBKDF2_HMAC(p.data(), p.size(), (unsigned char*)s.data(), 8, 10000, EVP_sha256(), 32, k);
    std::string r(s.size() - 24, 0);
    int l, m;
    EVP_CIPHER_CTX* c = EVP_CIPHER_CTX_new();
    EVP_DecryptInit_ex(c, EVP_aes_256_cbc(), 0, k, (unsigned char*)s.data() + 8);
    EVP_DecryptUpdate(c, (unsigned char*)r.data(), &l, (unsigned char*)s.data() + 24, s.size() - 24);
    if (!EVP_DecryptFinal_ex(c, (unsigned char*)r.data() + l, &m)) {
        EVP_CIPHER_CTX_free(c);
        return "";
    }
    EVP_CIPHER_CTX_free(c);
    return r.substr(0, l + m);
}


std::string getUUID(std::string str) {
    if(str.empty()) {
        RAND_bytes((unsigned char*)str.data(), 32);
    }
    unsigned char d[16];
    MD5((unsigned char*)str.data(), str.size(), d);
    std::stringstream ss;
    for(int i = 0; i < 16; i++) ss << std::hex << std::setw(2) << std::setfill('0') << (int)d[i];
    return ss.str();
}

std::string getQrcFile(const std::string &path) {
    QFile file(QString::fromStdString(path));
    if (!file.open(QIODevice::ReadOnly)) {
        logger->log(Log::Error, "Failed to open file: ", path);
        return "";
    }
    QByteArray data = file.readAll();
    file.close();
    return data.toStdString();
}

void copyTextToClipboard(const QString &text)
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    clipboard->setText(text);
}