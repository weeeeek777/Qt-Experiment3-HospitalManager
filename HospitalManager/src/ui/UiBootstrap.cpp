#include "ui/UiBootstrap.h"

#include <QApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QTranslator>

namespace UiBootstrap {

void installChineseTranslations(QApplication& app)
{
    // qtbase_zh_CN.qm 随 Qt 安装包提供；找不到时静默跳过，不影响程序功能
    const QString translationsPath = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    auto* translator = new QTranslator(&app);
    if (translator->load(QStringLiteral("qtbase_zh_CN"), translationsPath)) {
        app.installTranslator(translator);
    } else {
        // 部署目录里可能把翻译文件放在 exe 旁边的 translations/ 下
        const QString localPath = QDir(QCoreApplication::applicationDirPath())
                                          .filePath(QStringLiteral("translations"));
        if (translator->load(QStringLiteral("qtbase_zh_CN"), localPath))
            app.installTranslator(translator);
        else
            delete translator;
    }
}

} // namespace UiBootstrap
