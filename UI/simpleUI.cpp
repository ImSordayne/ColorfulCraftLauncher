/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\UI\simpleUI.cpp
 */
#include "simpleUI.h"
#include <Util/Downloader.h>
#include <GameLauncher/Login.h>
#include <GameLauncher/Java.h>

std::string getCleanStr(std::string str) {
	int b = 0, e = 0;
	for(char c : str) {
		if(c == ' ')b++;
		else break;
	}
	for(int i = str.size() - 1; i>=0; i--) {
		if(str[i] == ' ')e++;
		else break;
	}
	return str.substr(b, str.size() - b - e);
}

std::vector<std::string> parserCommand(std::string command) {
	std::vector<int> dots;
	std::vector<std::string> res;
	for(int i = 0; i < command.size(); i++){
		if(command[i] == ' '){
			for(; i < command.size() && command[i] == ' '; i++);
			dots.push_back(i-1);
		}
	}
	dots.push_back(command.size());
	int last = 0;
	for(int i:dots) {
		res.push_back(getCleanStr(command.substr(last, i - last)));
		last = i + 1;
	}
	return res;
}

mainWindow::mainWindow(int argc, char* argv[]){

}

void mainWindow::showICON() {
	std::cout << "       \033[32m####                                                                                                       \n ";
	std::cout << "     \033[32m######   \033[00m###       #             #      #     ###             #        #                       #            \n";
	std::cout << " \033[31m####  \033[32m####   \033[00m#   #  ##  #   ##   #   #       #    #   #  #   ##   #   #     #     ##                #     ##   # \n";
	std::cout << "\033[31m######        \033[00m#     #  # #  #  # # # ### #  # #    #     # # #  # ### ###    #    #  # #  #  ###  ## ###  #### # #\n";
	std::cout << " \033[31m####  \033[34m####   \033[00m#   # #  # #  #  # #    #  #  # #    #   # #   #  #  #   #     #    #  # #  # #  # #   #  # #    #  \n";
	std::cout << "      \033[34m######   \033[00m###   ##   #  ##  #    #   ###  #    ###  #    ###  #    #    ####  ###  ### #  #  ## #  #  ##  #  \n";
	std::cout << "       \033[34m####                                                       \033[00m#                                              \n\033[00m";
}

int mainWindow::show(){
	if(settings.get<bool>("ccl", "showicon")){
		showICON();
	}
	std::cout << "ColorfulCeaftLauncher v1.0.0-";
	#ifdef _WIN32
		std::cout << "Windows-";
	#elif defined(__linux__)
		std::cout << "Linux-";
	#elif defined(__Apple__)
		std::cout << "Apple-";
	#endif
	#if BUILD_MODE == Debug
		std::cout << "Debug\n";
	#else
		std::cout << "Release\n";
	#endif
	std::vector<java::java> javaList;
	while(true){
		std::cout << "> ";
		std::string command;
		std::getline(std::cin, command);
		command = getCleanStr(command);
		if(command == "exit"){
			break;
		} else if(command == "help") {
			std::cout << "Available commands:\n";
			std::cout << " help - Show this help message\n";
			std::cout << " exit - Exit the launcher\n";
			std::cout << " download <url> <outputFile> [<task = 64> <followRedirect = true>] - Download a file\n";
			std::cout << " searchJava <searchDir> <searchDeep> - Search java at searchDir\n";
			std::cout << " login - login with microsoft\n";
		} else if(command == "login"){
			try {
				Login::player p;
				p.refreshToken = Login::getRefreshToken();
				std::string accessToken = Login::getAccessToken(p);
				std::cout << "login sucess! Access token:" << accessToken << ", player name:" << p.name << ", UUID: " << p.uuid << std::endl;
			} catch (const std::exception& e) {
				std::cout << "Login failed: " << e.what() << std::endl;
			}
		} else {
			std::vector<std::string> args = parserCommand(command);
			if(args[0] == "download") {
				#if BUILD_MODE == Debug
					std::cout << "args size: " << args.size() << "\n";
				#endif
				if(args.size() <= 2){
					std::cout << "Usage: download <url> <outputFile> [<task = 64> <followRedirect = true>]\n";
					continue;
				}
				if(args.size() > 2){
					Downloader::downloadInfo info;
					info.url = Downloader::parseUrl(args[1]);
					info.outputFile = args[2];
					if(args.size() > 4){
						try{
							int task = std::stoi(args[3]);
							if(task < 1 || task > 256){
								std::cout << "Invalid task number: " << args[3] << " (must be between 1 and 256)\n";
								continue;
							}
							info.taskNum = task;
						} catch(...){
							std::cout << "Invalid task number: " << args[3] << "\n";
							continue;
						}
					}

					try {
						// if(cli.download([](double progress){
						// 	std::cout << "\r\033[2KDownload progress: [";
						// 	for(int i = 0; i <= progress * 20; i++){
						// 		std::cout << "#";
						// 	}
						// 	for(int i = 0; i < 20 - (progress * 20); i++){
						// 		std::cout << " ";
						// 	}
						// 	std::cout << "] " << progress * 100 << "%";
						// 	std::cout.flush();
						// })) {
						// 	std::cout << "\nDownloaded: " << info.url << " -> " << info.outputFile.string() << "." << std::endl;
						// }
					} catch (std::exception &e){
						std::cout << "\n" << e.what() << std::endl;
					}
				}
			} else if(args[0] == "searchJava"){
				if(args.size() != 3) {
					std::cout << "Usage: searchJava <searchDir> <searchDeep>\n";
				} else {
					std::vector<java::java> jl = java::searchJava(args[1], stoi(args[2]));
					for(auto j : jl) {
						javaList.push_back(j);
					}
					for(auto j : javaList) {
						std::cout << "Java path: " << j.exePath
						          << " java version: " << j.fullVer
								  << " java version num: " << j.ver
								  << " is JDK: " << (j.isJDK ? "True\n" : "False\n");
					}
				}
			} else {
				std::cout << "Unknown command: " << args[0] << std::endl;
			}
		}
	}
	return 0;
}