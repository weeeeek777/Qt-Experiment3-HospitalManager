#pragma once

#include <QString>

/**
 * 开发者信息与应用程序常量。
 *
 * 实验要求“需要在界面的某个位置添加开发者的学号和姓名信息”，
 * 全部身份信息集中在本文件，只需修改此处即可全局生效：
 * 登录页底部、主窗口标题、状态栏、关于对话框均读取这里。
 */
namespace AppInfo {

inline const QString kAppTitle   = QStringLiteral("医院诊疗系统");
inline const QString kStudentId  = QStringLiteral("2024414290324");
inline const QString kStudentName = QStringLiteral("罗彬");
inline const QString kClassName  = QStringLiteral("软件三班");
inline const QString kCourseName = QStringLiteral("Qt应用程序开发");

/** 形如 “学号：2024414290324   姓名：罗彬” */
inline QString developerTag()
{
    return QStringLiteral("学号：%1    姓名：%2").arg(kStudentId, kStudentName);
}

/** 形如 “罗彬 2024414290324 软件三班” */
inline QString developerBrief()
{
    return QStringLiteral("%1  %2  %3").arg(kStudentName, kStudentId, kClassName);
}

} // namespace AppInfo
