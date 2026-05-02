#include <QApplication>
#include <QDir>
#include "ui/MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("P400BurnerControl");
    app.setApplicationVersion(APP_VERSION);
    app.setOrganizationName("ALIENTEK");

    // 切换工作目录到可执行文件所在目录，便于找到 config/ 和样式文件
    QDir::setCurrent(QCoreApplication::applicationDirPath());

    MainWindow w;
    w.show();

    return app.exec();
}
