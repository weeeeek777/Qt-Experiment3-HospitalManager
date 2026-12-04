#pragma once

class QApplication;

/**
 * 启动期的一些小工具：目前只有“安装 Qt 中文翻译”一件事。
 *
 * 安装后 QMessageBox 的标准按钮会显示为“是/否/确定/取消”，
 * 而不是英文的 Yes / No —— 实验截图和实际使用都更统一。
 */
namespace UiBootstrap {

void installChineseTranslations(QApplication& app);

} // namespace UiBootstrap
