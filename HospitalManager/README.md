# 医院诊疗系统（实验三：QtSQL 数据库模块与 View-Model 结构的使用）

东莞理工学院计算机科学与技术学院 · 课程《Qt 应用程序开发》2026 年秋季

- **开发者**：罗彬
- **学号**：2024414290324
- **班级**：软件三班

一个基于 Qt 6 Widgets + QtSQL 的桌面端医院诊疗信息管理系统，采用 MVC（Model / View / Controller）
结构把数据访问、表格数据模型和界面完全分离。

---

## 1. 功能与本实验要求的对应关系

| 实验要求 | 实现位置 | 说明 |
| --- | --- | --- |
| 采用 MVC 模式实现数据处理与界面分离 | `src/db/`、`src/model/`、`src/ui/` | 视图层不出现任何 SQL；SQL 全部集中在数据访问层和 Model 层 |
| 支持用户登录检测 | `src/ui/LoginWidget.cpp`、`DatabaseManager::authenticate()` | 区分“用户名不存在”“密码错误”“数据库未连接”三种情况 |
| 患者信息列表显示、查询、增删改 | `src/ui/PatientWidget.cpp`、`PatientEditDialog.cpp` | 关键字查询（姓名/身份证/手机号）、新增、修改、删除确认 |
| 开发者学号与姓名 | `src/AppInfo.h`、`MainWindow::showAbout()` | 集中一处定义，显示在“帮助 → 关于本程序”，不占工作界面 |
| 医生信息管理（选做） | `src/ui/DoctorWidget.cpp` | 科室用下拉框绑定，外键由数据库约束兜底 |
| 科室信息管理（选做） | `src/ui/DepartmentWidget.cpp` | 科室下仍有医生时拒绝删除并说明原因 |
| 用户操作记录保存与查询（选做） | `src/ui/HistoryWidget.cpp`、`History` 表 | 登录/退出/增删改都会写日志，日志页可查询 |
| 自定义代理完成数据编辑 | `src/delegate/ItemDelegates.cpp` | 性别下拉、日期日历、数值 SpinBox、正则文本、只读列共 6 类代理 |
| 工具栏定制、代码化添加控件 | `src/ui/MainWindow.cpp`、各管理页 | `QToolBar::addAction()` 加命令，`addWidget()` 塞查询框/标题/当前用户 |
| 利用 QSqlQuery 实现通用查询 | `src/ui/QueryDialog.cpp` | “条件查询”按表/字段/运算符拼参数化 SQL；“SQL 查询”只放行单条 SELECT |
| QStackedWidget 页面切换 | `src/ui/MainWindow.cpp` | 登录 → 欢迎 → 各功能页，工具栏“返回/首页”联动 |

数据完整性方面额外做了：

- 数据库连接失败：登录页顶部红色横幅 + 启动时 `QMessageBox::critical`，并禁用登录按钮；
- 新增/修改：姓名、身份证（18 位）、手机号（`1[3-9]\d{9}`）、身高体重范围、出生日期不晚于今天，
  校验规则统一放在 `PatientTableModel::validate()`，界面与 Model 共用同一套规则；
- 重复身份证/工号：先做一次友好查重，给出中文提示，数据库的 `UNIQUE` 约束作为最后一道防线；
- 修改后刷新：`setData()`/`updatePatient()` 成功后发出 `dataChanged`，视图立即显示新值，
  同时界面上再按主键重新定位选中行，不会丢选中状态；
- 查询无结果：表格上覆盖一层“没有匹配的患者记录”提示，汇总区显示 0 条；
- 删除确认：`QMessageBox::question` 明确列出姓名和身份证，默认按钮是“否”；
- 操作闭环：每次写操作成功后立即以数据库为准刷新列表，保证界面与库内数据一致。

---

## 2. 目录结构

```
HospitalManager/
├─ CMakeLists.txt              # 构建脚本（主程序 + 自测程序 + 截图程序）
├─ src/
│  ├─ main.cpp                 # 程序入口：连接数据库、显示主窗口
│  ├─ AppInfo.h                # 应用标题、学号/姓名/班级等常量，集中一处定义
│  ├─ db/
│  │  └─ DatabaseManager.*     # 数据库访问层：连接、建表、演示数据、登录校验、操作日志
│  ├─ model/
│  │  ├─ PatientTableModel.*   # 患者 Model：查询/新增/修改/删除 + 字段校验
│  │  ├─ DoctorTableModel.*    # 医生 Model：JOIN 科室名称
│  │  ├─ DepartmentTableModel.*# 科室 Model：删除前检查是否仍有医生
│  │  └─ HistoryTableModel.*   # 操作日志 Model（只读）
│  ├─ delegate/
│  │  └─ ItemDelegates.*       # 6 个自定义代理
│  └─ ui/
│     ├─ MainWindow.*          # QStackedWidget + 工具栏 + 菜单 + 状态栏
│     ├─ LoginWidget.*         # 登录页
│     ├─ RegisterDialog.*      # 注册对话框
│     ├─ WelcomeWidget.*       # 欢迎页（四个功能入口）
│     ├─ PatientWidget.*       # 患者管理页
│     ├─ PatientEditDialog.*   # 患者新增/修改对话框
│     ├─ DoctorWidget.* / DoctorEditDialog.*
│     ├─ DepartmentWidget.* / DepartmentEditDialog.*
│     ├─ HistoryWidget.*       # 操作记录页
│     ├─ QueryDialog.*         # 通用查询
│     └─ UiBootstrap.*         # 安装 Qt 中文翻译（让消息框按钮显示“是/否”）
├─ tests/selftest_main.cpp     # 数据层自测：9 个场景、53 项检查
├─ tools/screenshot_main.cpp   # 用真实窗口渲染报告插图
├─ sql/
│  ├─ hospital_sqlite.sql      # 建表 + 演示数据（SQLite，实际使用的结构）
│  └─ hospital_mysql.sql       # 等价 MySQL 脚本（便于用 Navicat 建同名库对照）
└─ docs/screenshots/           # 运行截图（实验报告插图）
```

---

## 3. 数据库设计

严格按实验讲义给出的 ER 图建表，主键统一为 32 位文本（UUID 去掉连字符）：

| 表 | 字段 | 说明 |
| --- | --- | --- |
| `Patient` | ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP | 患者；`ID_CARD` 唯一，`AGE` 由出生日期推导 |
| `User` | ID, FULLNAME, USERNAME, PASSWORD | 登录用户；`USERNAME` 唯一 |
| `History` | ID, USER_ID, EVENT, TIMESTAMP | 操作日志；`USER_ID` 外键关联 `User`，登录失败等匿名操作为 NULL |
| `Department` | ID, NAME | 科室；`NAME` 唯一 |
| `Doctor` | ID, EMPLOYEENO, NAME, DEPARTMENT_ID | 医生；`EMPLOYEENO` 唯一，`DEPARTMENT_ID` 外键关联 `Department` |

外键使用 SQLite 的 `PRAGMA foreign_keys = ON` 生效（QtSQL 默认不打开，程序在每次连接后显式打开）。

**为什么用 SQLite 而不是 MySQL**：本机 Qt 6.11.2 的 MinGW/MSVC 套件都没有编译 MySQL 驱动
（`plugins/sqldrivers` 里只有 `qsqlite`、`qsqlodbc` 等），也没有本地 MySQL 服务，
因此选用 Qt 自带的 `QSQLITE` 驱动。表结构、字段、约束与讲义 ER 图保持一致，
`sql/hospital_mysql.sql` 给出了等价的 MySQL DDL，换库时只需替换 `DatabaseManager::open()`
里的驱动名和连接参数。

数据库文件位置：`<可执行文件目录>/data/hospital.db`，首次运行自动创建并写入演示数据；
可用环境变量 `HOSPITAL_DB_PATH` 指定其他路径。用 Navicat / DB Browser for SQLite 直接打开该文件即可查看。

演示账号：`admin / 123456`（另有一个 `luobin / 123456`）。界面本身不显示这行提示，登录页只保留用户名与密码两栏。

---

## 4. 构建与运行

### 4.1 环境

- Qt 6.5 以上（本机验证版本：Qt 6.11.2，MSVC 2022 64bit 套件）
- CMake 3.19 以上
- Visual Studio 2022（或 Qt Creator 自带的构建环境）

### 4.2 用 Qt Creator

1. `文件 → 打开文件或项目`，选择 `HospitalManager/CMakeLists.txt`；
2. 选择 **Desktop Qt 6.x.x MSVC2022 64bit** 套件（推荐），直接构建运行；
3. 若要单独跑数据层自测，把构建目标切换为 `HospitalSelfTest` 后运行。

> **中文路径提示**：本机实测 MinGW 的 `mingw32-make` 与 `ninja` 在含中文的路径
> （如 `D:\qt应用\实验三`）下会报
> `No rule to make target ...` 或直接挂起，这是构建工具对非 ASCII 路径的限制，与工程代码无关。
> 解决办法二选一：① 用 MSVC 套件（`MSBuild` 支持 Unicode 路径）；② 把工程放到纯英文路径再构建。

### 4.3 命令行

```bat
:: 在 HospitalManager 目录下
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH="D:\Qt\6.11.2\msvc2022_64"
cmake --build build --config Debug
build\Debug\HospitalManager.exe
```

运行前需要 Qt 的 DLL 在 `PATH` 中，或执行一次部署：

```bat
windeployqt --debug build\Debug\HospitalManager.exe
```

`scripts\build.bat` 与 `scripts\run.bat` 把上面两步包好了（可用 Qt 安装路径作为第一个参数）。

### 4.4 自测（对应报告“测试结果”一节）

```bat
build\Debug\HospitalSelfTest.exe
```

程序会在全新的 `data/selftest.db` 上跑 9 个场景共 53 项检查，逐条打印 `[PASS]/[FAIL]`，
并把结果写到 `selftest_report.txt`。退出码 0 表示全部通过。

### 4.5 重新生成报告插图

```bat
set QT_QPA_PLATFORM=offscreen
set QT_QPA_FONTDIR=C:\Windows\Fonts
build\Debug\HospitalScreenshots.exe docs\screenshots
```

`QT_QPA_FONTDIR` 是必须的：离屏平台默认找不到字体，缺了它会画出“方块字”。

---

## 5. 已知限制

1. 密码以明文保存在 `User` 表，仅用于课程演示；真实系统应存加盐哈希（如 PBKDF2/Argon2）。
2. 登录校验只做了“用户名存在 + 密码匹配”，没有失败次数限制、验证码、会话超时。
3. `History` 表只记录操作结果，不记录操作前的旧值，无法做审计回滚。
4. 患者表未做分页，数据量大时应改为 `QSqlTableModel` + `fetchMore` 或服务端分页。
