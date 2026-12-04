#include "AppInfo.h"
#include "db/DatabaseManager.h"
#include "ui/MainWindow.h"
#include "ui/UiBootstrap.h"

#include <QApplication>
#include <QFont>
#include <QMessageBox>
#include <QTimer>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(AppInfo::kAppTitle);
    QApplication::setApplicationDisplayName(AppInfo::kAppTitle);
    QApplication::setOrganizationName(QStringLiteral("DGUT-CST"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    UiBootstrap::installChineseTranslations(app);

    QFont font = app.font();
    font.setPointSize(10);
    app.setFont(font);

    // 数据库连接：失败不退出程序，而是把明确原因同时显示在登录页横幅和对话框里
    QString error;
    const bool databaseReady = DatabaseManager::instance().openDefault(&error);

    MainWindow window;
    window.show();

    if (!databaseReady) {
        QMessageBox::critical(
                &window, QStringLiteral("数据库连接失败"),
                QStringLiteral("无法连接数据库，程序将以“不可登录”状态运行。\n\n"
                               "原因：%1\n\n"
                               "数据库文件路径：%2\n"
                               "请检查该路径是否有写权限，或通过环境变量 HOSPITAL_DB_PATH 指定其他路径。")
                        .arg(error, DatabaseManager::instance().databasePath()));
    }

    return app.exec();
}
