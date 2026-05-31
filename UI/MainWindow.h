/*
 * @Author: Sordayne 455248805@qq.com
 * @FilePath: \ColorfulCraftLauncher\UI\mainWindow.h
 */

#include <QHBoxLayout>
#include <QWidget>
#include <QButtonGroup>
#include <QLabel>
#include <Util/Log.h>
#include <ColorfulCraftLauncher/settings.h>
#ifdef _WIN32
#include <ColorfulCraftLauncher/exclusion.h>
#endif

class MainWindow : public QWidget{
    Q_OBJECT
    QHBoxLayout  *mainLayout;
    enum Level {
        Info,
        Warning,
        Error
    };
public:
    MainWindow();

    void popDialog(Level level, QString title, QString text, QButtonGroup *buttonGroup);
    void printInfo(Level level, QString info);
};