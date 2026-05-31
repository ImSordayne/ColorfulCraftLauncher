// /*
//  * @Author: Sordayne 455248805@qq.com
//  * @FilePath: \ColorfulCraftLauncher\UI\mainWindow.cpp
//  */

#include "MainWindow.h"
#include "sidebar.h"

MainWindow::MainWindow() : QWidget(nullptr) {
    mainLayout = new QHBoxLayout(this);
    Sidebar bar;
    QPixmap icon;
    SidebarItem item(icon, QString("Hello"),QString("this a sidebar item"), QString("hello"), &bar);
    bar.addItem(&item);
}

void MainWindow::popDialog(Level level, QString title, QString text, QButtonGroup *buttonGroup) {

}

void MainWindow::printInfo(Level level, QString info) {

}