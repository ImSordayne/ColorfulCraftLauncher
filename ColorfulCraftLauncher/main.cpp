/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\ColorfulCraftLauncher\main.cpp
 */

#include <Util/Log.h>
#include <UI/MainWindow.h>
#include <stdexcept>
#include <QApplication>
#include <filesystem>
#include "settings.h"

namespace fs = std::filesystem;

int main(int argc, char *argv[]){
    QApplication *app = new QApplication(argc, argv);
    settings.load(fs::path(argv[0]).parent_path() / "ccl.json");
    logger = new Log::Logger(settings.logFile);
    try{
        logger->log(Log::Info, "(Main task)", "Starting...");
        logger->log(Log::Info, "(Main task)", "Loaded configs:", settings["ccl"]["showicon"], " ", settings["ccl"]["wintitle"], " ", settings["ccl"]["winw"], " ", settings["ccl"]["winh"], ".");
        MainWindow *window = new MainWindow();
        return window->show();
    }catch(const std::exception &e){
        logger->log(Log::Error, "(Main task)", "Crashes!", e.what());
    }catch(...){
        logger->log(Log::Error, "(Main task)", "Crashes!For unknown reason.");
    }
    return app->exec();
}