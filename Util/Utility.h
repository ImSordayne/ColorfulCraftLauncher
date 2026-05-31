/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\Util\Utility.h
 */
#pragma once
#include <string>
#include <QGuiApplication>
#include <QClipboard>

std::string getNowTimeCut(std::string format = "%Y-%m-%d %H:%M:%S.%ms");

std::string enc(const std::string& s, const std::string& p);
std::string dec(const std::string& s, const std::string& p);

std::string getUUID(std::string str = "");

std::string getQrcFile(const std::string &path);

void copyTextToClipboard(const QString &text);