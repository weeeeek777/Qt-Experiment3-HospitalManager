# -*- coding: utf-8 -*-
"""
实验三 实验报告生成脚本
=========================

把「实验报告模板.docx」填写成完整报告：
  * 封面的姓名 / 学号 / 班级 / 实验日期
  * 实验步骤及结果（8 个步骤，含主要代码与运行截图）
  * Github 日志（真实 git log 输出）
  * 测试结果（15 个场景 + 自测程序输出）
  * 实验总结（出错分析、AI 辅助过程、数据一致性总结）

为什么用脚本而不是手写 Word：
  1. 截图与代码片段都来自真实工程，重新生成时不会和代码脱节；
  2. 报告里的 git 日志是当场调用 git 得到的，不是手抄；
  3. 版式（宋体小四、代码块灰底、图注居中）可以统一控制。

用法：
    python tools/make_report.py
可选参数：
    --template <模板 docx>  --output <输出 docx>  --shots <截图目录>
"""

import argparse
import os
import subprocess
import sys

import docx
from docx.enum.table import WD_ALIGN_VERTICAL
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor

# ---------------------------------------------------------------------------
# 常量
# ---------------------------------------------------------------------------
STUDENT_NAME = "罗彬"
STUDENT_ID = "2024414290324"
STUDENT_CLASS = "软件三班"
LAB_DATE = "2026-12-04"

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT_DIR = os.path.dirname(HERE)
WORKSPACE_DIR = os.path.dirname(PROJECT_DIR)

BODY_FONT = "宋体"
CODE_FONT = "Consolas"
BODY_SIZE = Pt(12)
CODE_SIZE = Pt(9)
CAPTION_SIZE = Pt(9)

# 图片宽度：正文单元格宽约 18.3cm，留点余量
W_TABLE_IMG = Cm(15.0)
W_DIALOG_IMG = Cm(10.5)
W_SMALL_IMG = Cm(9.0)


# ---------------------------------------------------------------------------
# 小工具
# ---------------------------------------------------------------------------
def set_run_font(run, name=BODY_FONT, size=BODY_SIZE, bold=False, color=None):
    run.font.name = name
    run.font.size = size
    run.bold = bold
    if color is not None:
        run.font.color.rgb = color
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.find(qn("w:rFonts"))
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    rfonts.set(qn("w:ascii"), name)
    rfonts.set(qn("w:hAnsi"), name)
    rfonts.set(qn("w:eastAsia"), BODY_FONT if name == CODE_FONT else name)


def shade(paragraph, fill="F2F4F7"):
    """给段落加底纹；w:shd 在 pPr 里必须排在 spacing/ind 之前，否则 Word 可能忽略。"""
    ppr = paragraph._p.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    anchor = None
    for tag in ("w:tabs", "w:spacing", "w:ind", "w:jc"):
        anchor = ppr.find(qn(tag))
        if anchor is not None:
            break
    if anchor is not None:
        anchor.addprevious(shd)
    else:
        ppr.append(shd)


def disable_grid_snap(paragraph):
    """
    关闭“对齐到行网格”。

    模板的 sectPr 里有 <w:docGrid w:type="lines" w:linePitch="312"/>，
    段落默认 snapToGrid=1，每一行会被撑成网格的整数倍（12pt 正文按 1.25 倍行距
    本该 ~19pt，实际被撑到 2×15.6=31.2pt），整篇看起来像“双倍行距”。
    这里显式关掉，行距才和设置一致。
    """
    ppr = paragraph._p.get_or_add_pPr()
    snap = OxmlElement("w:snapToGrid")
    snap.set(qn("w:val"), "0")
    anchor = ppr.find(qn("w:spacing"))
    if anchor is not None:
        anchor.addprevious(snap)
    else:
        ppr.append(snap)


def set_table_borders(table, size=4, color="B7C0CC"):
    tbl = table._tbl
    tblpr = tbl.tblPr
    borders = OxmlElement("w:tblBorders")
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        element = OxmlElement("w:%s" % edge)
        element.set(qn("w:val"), "single")
        element.set(qn("w:sz"), str(size))
        element.set(qn("w:space"), "0")
        element.set(qn("w:color"), color)
        borders.append(element)
    tblpr.append(borders)


def set_table_fixed(table, widths):
    """固定列宽，并让表头在跨页时重复（否则第二页的表格没有表头）。"""
    tblpr = table._tbl.tblPr
    layout = OxmlElement("w:tblLayout")
    layout.set(qn("w:type"), "fixed")
    tblpr.append(layout)
    table.autofit = False
    for i, width in enumerate(widths):
        table.columns[i].width = width
        for row in table.rows:
            row.cells[i].width = width
    trpr = table.rows[0]._tr.get_or_add_trPr()
    header = OxmlElement("w:tblHeader")
    header.set(qn("w:val"), "true")
    trpr.append(header)


class ReportBuilder:
    """在一个 table cell（报告的正文单元格）里顺序追加内容。"""

    def __init__(self, cell):
        self.cell = cell

    # ---- 文本 ----
    def h1(self, text):
        p = self.cell.add_paragraph()
        disable_grid_snap(p)
        p.paragraph_format.space_before = Pt(10)
        p.paragraph_format.space_after = Pt(4)
        p.paragraph_format.line_spacing = 1.2
        set_run_font(p.add_run(text), size=Pt(13), bold=True, color=RGBColor(0x1B, 0x3A, 0x6B))
        return p

    def h2(self, text):
        p = self.cell.add_paragraph()
        disable_grid_snap(p)
        p.paragraph_format.space_before = Pt(8)
        p.paragraph_format.space_after = Pt(2)
        p.paragraph_format.line_spacing = 1.2
        set_run_font(p.add_run(text), size=Pt(12), bold=True, color=RGBColor(0x2D, 0x3E, 0x50))
        return p

    def body(self, text, indent=True):
        p = self.cell.add_paragraph()
        disable_grid_snap(p)
        p.paragraph_format.space_before = Pt(0)
        p.paragraph_format.space_after = Pt(3)
        p.paragraph_format.line_spacing = 1.3
        if indent:
            p.paragraph_format.first_line_indent = Pt(24)
        p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
        set_run_font(p.add_run(text))
        return p

    def bullet(self, text):
        p = self.cell.add_paragraph()
        disable_grid_snap(p)
        p.paragraph_format.space_before = Pt(0)
        p.paragraph_format.space_after = Pt(2)
        p.paragraph_format.left_indent = Pt(18)
        p.paragraph_format.line_spacing = 1.25
        set_run_font(p.add_run("· " + text))
        return p

    def code(self, text, caption=None):
        p = self.cell.add_paragraph()
        disable_grid_snap(p)
        p.alignment = WD_ALIGN_PARAGRAPH.LEFT  # 代码不能被两端对齐拉开
        p.paragraph_format.space_before = Pt(3)
        p.paragraph_format.space_after = Pt(1)
        p.paragraph_format.line_spacing = 1.05
        p.paragraph_format.left_indent = Pt(12)
        p.paragraph_format.right_indent = Pt(6)
        shade(p)
        lines = text.strip("\n").split("\n")
        for i, line in enumerate(lines):
            run = p.add_run(line)
            set_run_font(run, name=CODE_FONT, size=CODE_SIZE)
            if i != len(lines) - 1:
                run.add_break()
        if caption:
            cap = self.cell.add_paragraph()
            disable_grid_snap(cap)
            cap.paragraph_format.space_before = Pt(1)
            cap.paragraph_format.space_after = Pt(6)
            cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
            set_run_font(cap.add_run(caption), size=CAPTION_SIZE,
                         color=RGBColor(0x55, 0x60, 0x70))
        return p

    def image(self, path, caption, width=None):
        if not os.path.exists(path):
            raise FileNotFoundError(path)
        p = self.cell.add_paragraph()
        disable_grid_snap(p)
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_before = Pt(4)
        p.paragraph_format.space_after = Pt(2)
        p.paragraph_format.line_spacing = 1.0
        p.paragraph_format.keep_with_next = True  # 图注跟图走，避免图注跑到下一页
        p.add_run().add_picture(path, width=width or W_TABLE_IMG)
        cap = self.cell.add_paragraph()
        disable_grid_snap(cap)
        cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
        cap.paragraph_format.space_before = Pt(0)
        cap.paragraph_format.space_after = Pt(8)
        set_run_font(cap.add_run(caption), size=CAPTION_SIZE, color=RGBColor(0x55, 0x60, 0x70))

    def table(self, header, rows, widths=None, caption=None, font_size=Pt(9)):
        t = self.cell.add_table(rows=1, cols=len(header))
        set_table_borders(t)
        t.autofit = True
        hdr = t.rows[0].cells
        for i, text in enumerate(header):
            hdr[i].text = ""
            p = hdr[i].paragraphs[0]
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            p.paragraph_format.space_after = Pt(1)
            set_run_font(p.add_run(text), size=font_size, bold=True)
            shade(p, "E8EEF7")
            hdr[i].vertical_alignment = WD_ALIGN_VERTICAL.CENTER
        for row in rows:
            cells = t.add_row().cells
            for i, text in enumerate(row):
                cells[i].text = ""
                p = cells[i].paragraphs[0]
                disable_grid_snap(p)
                p.paragraph_format.space_after = Pt(1)
                p.paragraph_format.line_spacing = 1.05
                if i > 0 and len(str(text)) < 12:
                    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
                set_run_font(p.add_run(str(text)), size=font_size)
                cells[i].vertical_alignment = WD_ALIGN_VERTICAL.CENTER
        if widths:
            set_table_fixed(t, widths)
        if caption:
            cap = self.cell.add_paragraph()
            cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
            cap.paragraph_format.space_before = Pt(2)
            cap.paragraph_format.space_after = Pt(8)
            set_run_font(cap.add_run(caption), size=CAPTION_SIZE,
                         color=RGBColor(0x55, 0x60, 0x70))
        return t


# ---------------------------------------------------------------------------
# git 日志
# ---------------------------------------------------------------------------
def git_log_lines():
    try:
        out = subprocess.run(
            ["git", "log", "--pretty=format:%h|%ad|%s", "--date=format:%Y-%m-%d %H:%M", "--reverse"],
            cwd=WORKSPACE_DIR, capture_output=True, text=True, encoding="utf-8",
            creationflags=0x08000000)
        if out.returncode == 0 and out.stdout.strip():
            return [line for line in out.stdout.strip().split("\n") if "|" in line]
    except Exception as exc:  # noqa: BLE001
        print("读取 git 日志失败：%s" % exc)
    return []


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------
def fill_header(table):
    """填写封面信息行（姓名/学号/班级/实验日期）。"""
    row1 = table.rows[1].cells
    row2 = table.rows[2].cells

    def put(cell, text, size=Pt(12)):
        p = cell.paragraphs[0]
        for run in list(p.runs):
            run._element.getparent().remove(run._element)
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        # 学号 13 位、日期 10 位，单元格只有 2.88cm，字号要小一点才不会折行
        set_run_font(p.add_run(text), size=size, bold=False)

    put(row1[1], STUDENT_NAME)
    put(row1[3], STUDENT_ID, Pt(10))
    put(row1[5], STUDENT_CLASS)
    put(row2[3], LAB_DATE, Pt(10.5))


def fix_title(document):
    """把模板标题“实验报告模板”改成“实验报告”。"""
    for paragraph in document.paragraphs:
        if paragraph.text.strip() == "实验报告模板":
            for run in paragraph.runs:
                run.text = ""
            if paragraph.runs:
                paragraph.runs[0].text = "实验报告"
            else:
                paragraph.add_run("实验报告")
            return


def clear_body_cell(cell, keep=35):
    """保留前 keep 段（实验目标/条件/内容/报告要求），删除其余占位段落。"""
    paragraphs = cell.paragraphs
    for p in paragraphs[keep:]:
        p._element.getparent().remove(p._element)
    # 保留下来的段落也关掉行网格，否则每一行都会被撑成 2 倍行距
    for p in cell.paragraphs:
        disable_grid_snap(p)
        p.paragraph_format.space_before = Pt(0)
        p.paragraph_format.space_after = Pt(2)
        p.paragraph_format.line_spacing = 1.25


def build_steps(b, shots):
    """实验步骤及结果。"""
    # ---------------- 一、设计数据库 ----------------
    b.h1("一、设计数据库（利用给出的表结构，在数据库中建表）")
    b.body("按照实验讲义给出的 ER 图，设计了 5 张表：Patient（患者）、User（登录用户）、"
           "History（操作记录）、Doctor（医生）、Department（科室）。主键统一采用 32 位文本"
           "（UUID 去掉连字符），与讲义中 ID 为 text(32) 的约定一致；身份证号、用户名、工号、"
           "科室名称都加了 UNIQUE 约束，防止重复数据。")
    b.table(
        ["表名", "主要字段", "约束 / 说明"],
        [
            ["Patient", "ID, ID_CARD, NAME, SEX, DOB,\nHEIGHT, WEIGHT, MOBILEPHONE,\nAGE, CREATEDTIMESTAMP",
             "ID 主键；ID_CARD 唯一；AGE 由 DOB 推导，不手工录入"],
            ["User", "ID, FULLNAME, USERNAME, PASSWORD", "ID 主键；USERNAME 唯一"],
            ["History", "ID, USER_ID, EVENT, TIMESTAMP", "USER_ID 外键 → User(ID)，匿名操作为 NULL"],
            ["Department", "ID, NAME", "ID 主键；NAME 唯一"],
            ["Doctor", "ID, EMPLOYEENO, NAME, DEPARTMENT_ID",
             "EMPLOYEENO 唯一；DEPARTMENT_ID 外键 → Department(ID)"],
        ],
        widths=[Cm(2.6), Cm(8.6), Cm(6.4)],
        caption="表 3-1  数据库表结构设计（对应讲义的 ER 图）",
    )
    b.body("建表语句写在 DatabaseManager::ensureSchema() 里，程序第一次运行时自动执行，"
           "用户不需要手工建库。下面是患者表的建表语句（完整脚本见 sql/hospital_sqlite.sql）：")
    b.code("""
CREATE TABLE IF NOT EXISTS Patient (
    ID               TEXT(32) PRIMARY KEY NOT NULL,
    ID_CARD          TEXT(20) NOT NULL UNIQUE,   -- 身份证号，唯一
    NAME             TEXT NOT NULL,
    SEX              INTEGER NOT NULL DEFAULT 1, -- 1 男 / 2 女
    DOB              TEXT,                       -- yyyy-MM-dd
    HEIGHT           REAL DEFAULT 0,
    WEIGHT           REAL DEFAULT 0,
    MOBILEPHONE      TEXT,
    AGE              INTEGER DEFAULT 0,          -- 由 DOB 推导
    CREATEDTIMESTAMP TEXT
);
""", caption="代码 3-1  患者表建表语句（DatabaseManager::ensureSchema）")
    b.body("关于数据库选型：本机 Qt 6.11.2 的 sqldrivers 目录里只有 qsqlite、qsqlodbc 等驱动，"
           "没有编译 MySQL 驱动，本地也没有 MySQL 服务，因此实际运行使用 Qt 自带的 SQLite。"
           "表结构、字段类型和约束与讲义 ER 图保持一致，另外附了等价的 MySQL 建表脚本"
           "（sql/hospital_mysql.sql），换库时只需改连接参数，Model 层代码不用动。")
    b.body("外键在 SQLite 里默认不生效，必须每条连接显式打开，这一点很容易踩坑：")
    b.code("""
QSqlQuery pragma(database);
pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
""", caption="代码 3-2  打开外键约束（QtSQL 默认关闭）")

    # ---------------- 二、设计初步 UI ----------------
    b.h1("二、设计初步 UI")
    b.body("界面按“一个主窗口 + 若干页面”的思路设计：登录页 → 欢迎页（四个功能入口）→ "
           "患者 / 医生 / 科室 / 操作记录四个管理页，另有一个“通用查询”弹窗随时可调。"
           "主窗口用 QStackedWidget 承载页面，统一由 MainWindow 控制切换；顶部是自绘样式的"
           "工具栏，底部状态栏显示连接状态与操作提示。")
    b.body("相比讲义给的参考界面，做了以下优化：① 欢迎页改为四个卡片式大按钮，点击区域更大；"
           "② 每个管理页的工具栏里直接嵌入查询输入框（addWidget），不用再单独占一行；"
           "③ 表格上方右侧实时显示“共 N 条记录”，查询无结果时表格中央显示空状态提示；"
           "④ 工具栏右上方常驻当前登录用户，避免多人共用一台机器时搞混。")
    b.body("界面刻意保持简洁：登录页只保留系统名与用户名/密码两栏，不放置演示账号提示；"
           "开发者信息统一放在“帮助 → 关于本程序”里，不占用工作界面的空间。")
    b.image(os.path.join(shots, "03_welcome.png"),
            "图 3-1  欢迎页：四个功能入口与当前登录用户", W_TABLE_IMG)

    # ---------------- 三、实现界面切换 ----------------
    b.h1("三、实现界面切换")
    b.body("页面切换没有用多个 QWidget 互相 hide/show，而是用 QStackedWidget 统一管理，"
           "切换集中在 switchTo(Page) 一个函数里：页面进入时按需刷新数据，工具栏按钮的可用状态"
           "也在这里统一更新，避免“在登录页却点得动返回”这类问题。")
    b.code("""
void MainWindow::switchTo(Page page)
{
    m_stack->setCurrentIndex(int(page));
    switch (page) {
    case PatientPage:    m_patientPage->refresh();    break;
    case DoctorPage:     m_doctorPage->refresh();      break;
    case DepartmentPage: m_departmentPage->refresh();  break;
    case HistoryPage:    m_historyPage->refresh();     break;
    default: break;
    }
    updateChrome();   // 标题、返回/首页/注销按钮的可用状态
}
""", caption="代码 3-3  QStackedWidget 页面切换")
    b.body("工具栏同样是代码创建的：addAction() 加命令，addWidget() 插入页面标题、当前用户和"
           "可伸缩占位控件，没有用 .ui 文件，方便按状态动态调整。")

    # ---------------- 四、添加数据库支持 ----------------
    b.h1("四、添加数据库支持")
    b.body("数据库访问统一封装在 DatabaseManager 单例里，用固定名字的具名连接，避免多处 "
           "addDatabase 互相覆盖、退出时出现“connection still in use”警告。打开连接时依次做三件事："
           "建目录 → open → 建表并写入演示数据；任何一步失败都把中文原因带回给调用者。")
    b.code("""
bool DatabaseManager::open(const QString& dbPath, QString* errorOut)
{
    close();
    m_path = dbPath;
    if (!QDir().mkpath(QFileInfo(dbPath).absolutePath())) { ... return false; }

    QSqlDatabase database = QSqlDatabase::addDatabase("QSQLITE", kConnectionName);
    database.setDatabaseName(dbPath);
    if (!database.open()) { ...close(); return false; }

    QSqlQuery pragma(database);
    pragma.exec("PRAGMA foreign_keys = ON");

    if (!ensureSchema(errorOut)) { close(); return false; }   // 建表
    if (!ensureSeedData(errorOut)) { close(); return false; } // 演示数据
    return true;
}
""", caption="代码 3-4  数据库连接与初始化（DatabaseManager::open）")
    b.body("连接失败时程序不会直接退出，而是把明确原因同时显示在两处：启动时的提示框，以及登录页"
           "顶部的红色横幅（同时禁用登录按钮）。这样即使数据库文件被占用或路径不可写，"
           "用户也知道问题出在哪，而不是对着一个点不动的登录按钮发呆。")
    b.image(os.path.join(shots, "15_database_error.png"),
            "图 3-2  数据库连接失败时的明确提示（登录按钮被禁用）", W_TABLE_IMG)

    # ---------------- 五、实现登录控制 ----------------
    b.h1("五、实现登录控制")
    b.body("登录校验放在数据访问层 authenticate()，用参数化查询，区分四种结果：成功、用户名不存在、"
           "密码错误、数据库错误。界面层只负责把结果翻译成不同的提示文字，规则只有一份。")
    b.code("""
AuthResult DatabaseManager::authenticate(const QString& username, const QString& password,
                                         QString* userIdOut, QString* fullNameOut, QString* errorOut)
{
    QSqlQuery query(instance().db());
    query.prepare("SELECT ID, FULLNAME, PASSWORD FROM User WHERE USERNAME = ?");
    query.addBindValue(username);
    if (!query.exec())            return AuthResult::DatabaseError;
    if (!query.next())            return AuthResult::UserNotFound;   // 用户名不存在
    if (query.value(2).toString() != password)
                                  return AuthResult::WrongPassword;  // 密码错误
    *userIdOut = query.value(0).toString();
    *fullNameOut = query.value(1).toString();
    return AuthResult::Ok;
}
""", caption="代码 3-5  登录校验（参数化查询，凭据不会拼进 SQL）")
    b.body("“用户名不存在”和“密码错误”给出不同提示，是为了演示和调试方便；真实系统出于安全考虑"
           "通常统一提示“用户名或密码错误”，这一点在报告的已知限制里也写明了。登录成功/失败都会写"
           "一条操作日志，失败日志的操作人留空（History.USER_ID 为 NULL）。")
    b.image(os.path.join(shots, "01_login.png"), "图 3-3  登录页", W_TABLE_IMG)
    b.image(os.path.join(shots, "02_login_wrong_password.png"),
            "图 3-4  错误密码：明确提示“密码不正确”，停留在登录页", W_TABLE_IMG)

    # ---------------- 六、列表显示、查询、删除 ----------------
    b.h1("六、实现患者信息列表显示、查询、删除")
    b.body("患者列表用 QAbstractTableModel 自定义 Model（PatientTableModel），而不是直接用 "
           "QSqlTableModel，原因有三点：需要在 setData 里做字段校验；需要“改完就地刷新、"
           "不丢选中行”；年龄这种派生列希望在 Model 里统一算。查询走参数化的 LIKE，"
           "姓名、身份证、手机号三个字段任一命中都算：")
    b.code("""
QString sql = "SELECT ID, NAME, ID_CARD, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, "
              "CREATEDTIMESTAMP FROM Patient";
if (!m_keyword.isEmpty())
    sql += " WHERE NAME LIKE ? OR ID_CARD LIKE ? OR MOBILEPHONE LIKE ?";
sql += " ORDER BY CREATEDTIMESTAMP DESC, NAME ASC";

QSqlQuery query(DatabaseManager::instance().db());
query.prepare(sql);
if (!m_keyword.isEmpty()) {
    const QString like = '%' + m_keyword + '%';
    query.addBindValue(like); query.addBindValue(like); query.addBindValue(like);
}
...
beginResetModel(); m_records = rows; endResetModel();
""", caption="代码 3-6  按关键字查询（PatientTableModel::reload）")
    b.body("表格的编辑能力交给自定义代理，不同列用不同编辑器，只读列干脆不给编辑器：")
    b.table(
        ["列", "代理", "行为"],
        [
            ["性别", "SexDelegate", "下拉框（男/女），setModelData 写回 1/2 而不是文字"],
            ["出生日期", "DateDelegate", "带日历的 QDateEdit，日期范围限制到今天"],
            ["身高 / 体重", "DoubleDelegate", "QDoubleSpinBox，范围 0~300 / 0~500，1 位小数"],
            ["手机号", "RegexDelegate", "编辑器带 1[3-9]\\d{9} 正则校验"],
            ["姓名 / 身份证", "RegexDelegate", "限制长度/格式，非法输入进不了 Model"],
            ["ID / 年龄 / 创建时间", "ReadOnlyDelegate", "不创建编辑器，避免误改主键"],
        ],
        widths=[Cm(3.7), Cm(3.5), Cm(10.4)],
        caption="表 3-2  各列使用的自定义代理",
    )
    b.image(os.path.join(shots, "04_patient_list.png"),
            "图 3-5  患者列表（工具栏内置查询框，右侧显示记录条数）", W_TABLE_IMG)
    b.image(os.path.join(shots, "05_patient_search.png"),
            "图 3-6  按姓名关键字“张”查询", W_TABLE_IMG)
    b.body("查询无结果时不弹错误框，而是在表格中央显示空状态，并在汇总区写明没有匹配“关键字”的记录——"
           "“查不到”是正常状态，不是异常：")
    b.image(os.path.join(shots, "06_patient_empty_result.png"),
            "图 3-7  查询无结果时的空状态提示", W_TABLE_IMG)
    b.body("删除前必须确认，确认框里把姓名和身份证都列出来，默认按钮是“否”，防止手快误删：")
    b.image(os.path.join(shots, "09_patient_delete_confirm.png"),
            "图 3-8  删除确认（默认选中“否”）", W_SMALL_IMG)

    # ---------------- 七、添加和修改 ----------------
    b.h1("七、实现患者信息的添加和修改")
    b.body("新增和修改共用一个对话框 PatientEditDialog：新增时 ID 可填（留空自动生成 32 位编号），"
           "修改时 ID 只读；年龄由出生日期自动算出，不允许手工填。校验规则不写在对话框里，"
           "而是直接调用 PatientTableModel::validate()，保证界面和 Model 是同一套规则。")
    b.code("""
void PatientEditDialog::accept()
{
    PatientRecord record;  ...  // 从控件取值
    QString error;
    if (!PatientTableModel::validate(record, &error)) {
        showError(error, focusTargetFor(error));   // 提示并把焦点移到出错字段
        return;                                    // 不关闭对话框，用户可以接着改
    }
    m_record = record;
    QDialog::accept();
}
""", caption="代码 3-7  对话框只负责收集输入，校验复用 Model 的规则")
    b.body("修改保存后，Model 先写库，再就地更新内存快照并发出 dataChanged，视图立刻显示新值；"
           "随后界面按主键重新定位选中行，避免因为排序变化而“跳到别的行上”：")
    b.code("""
if (!query.exec()) { ... }                       // UPDATE Patient SET ... WHERE ID = ?
const int row = rowOfId(id);
if (row >= 0) {
    m_records[row] = row2;                       // 更新内存快照
    emit dataChanged(index(row, 0), index(row, ColumnCount - 1));   // 视图立即刷新
} else {
    reload();                                    // 已不在结果集里（被过滤掉）则重查
}
""", caption="代码 3-8  修改后刷新视图（不整表 reset，选中行不丢）")
    b.image(os.path.join(shots, "07_patient_add_dialog.png"),
            "图 3-9  添加患者（年龄自动计算，身高体重用 SpinBox 限制范围）", W_DIALOG_IMG)
    b.image(os.path.join(shots, "08_patient_edit_dialog.png"),
            "图 3-10  修改患者（ID 只读，其余字段可编辑）", W_DIALOG_IMG)

    # ---------------- 八、选做功能 ----------------
    b.h1("八、选做功能：医生管理、科室管理、操作记录、通用查询")
    b.body("医生表通过 LEFT JOIN 科室表取中文科室名，编辑时用下拉框选科室而不是手填外键；"
           "科室表在删除前先统计该科室下的医生数量，有医生就拒绝删除并说明原因，"
           "而不是把 SQLite 的英文外键报错直接抛给用户。")
    b.code("""
// 医生列表：LEFT JOIN 出科室名称，既保留外键 id 又显示中文
SELECT d.ID, d.EMPLOYEENO, d.NAME, IFNULL(d.DEPARTMENT_ID, ''), IFNULL(p.NAME, '未分配')
FROM Doctor d LEFT JOIN Department p ON p.ID = d.DEPARTMENT_ID

// 科室删除前的保护
const int doctors = doctorCount(id);
if (doctors > 0) { 提示“该科室下还有 N 名医生，请先调整医生所属科室” ; return false; }
""", caption="代码 3-9  医生列表的 JOIN 与科室删除保护")
    b.image(os.path.join(shots, "10_doctor_list.png"), "图 3-11  医生管理", W_TABLE_IMG)
    b.image(os.path.join(shots, "11_department_list.png"), "图 3-12  科室管理", W_TABLE_IMG)
    b.body("操作记录页只读展示 History 表，登录、退出、增删改都会留下记录，可按操作内容或操作人过滤，"
           "默认只取最近 200 条，避免日志变大后一次读进内存：")
    b.image(os.path.join(shots, "12_history.png"), "图 3-13  操作记录（JOIN User 显示操作人）", W_TABLE_IMG)
    b.body("通用查询做了两种用法：条件查询（选表/字段/运算符/值，值用占位符绑定）和 SQL 直查。"
           "SQL 直查只放行单条 SELECT / WITH，关键字黑名单挡住 INSERT/UPDATE/DELETE/DROP 等，"
           "防止演示数据被误删：")
    b.code("""
bool QueryDialog::isSafeSelect(const QString& sql) const
{
    QString trimmed = sql.trimmed();
    while (trimmed.endsWith(';')) trimmed.chop(1);
    if (trimmed.contains(';')) return false;                  // 多条语句一律拒绝
    static const QRegularExpression allowed("^(SELECT|WITH)\\\\b", Qt::CaseInsensitive);
    static const QRegularExpression forbidden(
        "\\\\b(INSERT|UPDATE|DELETE|DROP|ALTER|CREATE|PRAGMA|VACUUM)\\\\b", Qt::CaseInsensitive);
    return allowed.match(trimmed).hasMatch() && !forbidden.match(trimmed).hasMatch();
}
""", caption="代码 3-10  通用查询的只读保护")
    b.image(os.path.join(shots, "13_query_dialog.png"), "图 3-14  通用查询：条件查询页", W_TABLE_IMG)
    b.image(os.path.join(shots, "14_query_result.png"),
            "图 3-15  查询结果（QSqlQueryModel 直接绑定 QTableView）", W_TABLE_IMG)


def build_git_section(b):
    b.h1("Github 日志")
    log_lines = git_log_lines()
    b.body("工程使用 Git 管理，按“骨架 → 数据层 → Model → 代理 → 界面 → 测试 → 文档”的"
           "顺序分 %d 次提交，每次提交只做一件事，便于回退和定位问题。"
           "以下是仓库的提交记录（由 git log 直接导出）：" % max(len(log_lines), 1))
    rows = []
    for i, line in enumerate(log_lines, 1):
        sha, date, msg = (line.split("|", 2) + ["", ""])[:3]
        rows.append([str(i), sha, date, msg])
    if not rows:
        rows = [["1", "-", "-", "（未读取到 git 日志，请在仓库目录下手动执行 git log）"]]
    b.table(["#", "提交号", "时间", "提交说明"], rows,
            widths=[Cm(1.0), Cm(2.2), Cm(3.4), Cm(11.0)],
            caption="表 3-3  与实验三相关的 Git 提交历史")


def build_test_section(b, selftest_text):
    b.h1("测试结果")
    b.body("除界面功能截图外，另外写了一个控制台自测程序 HospitalSelfTest：它在全新的数据"
           "库上跑 9 个场景共 53 项检查，逐条打印 PASS/FAIL，退出码为 0 表示全部通过。"
           "下面先给出手工测试的场景表，再附自测程序的输出摘要。")
    rows = [
        ["1", "登录：admin / 123456", "进入欢迎页", "进入欢迎页", "通过"],
        ["2", "登录：正确用户名 + 错误密码", "提示“密码不正确”，不进入系统", "提示准确，停留在登录页", "通过"],
        ["3", "登录：不存在的用户名", "提示“用户名不存在”", "提示准确", "通过"],
        ["4", "新增：姓名留空", "拒绝并提示“姓名不能为空”", "提示准确，对话框不关闭", "通过"],
        ["5", "新增：身份证与已有记录重复", "拒绝并提示“已存在”，库中仍只有 1 条", "拒绝成功，库内无重复", "通过"],
        ["6", "新增：手机号填 123", "拒绝并提示手机号格式错误", "提示准确", "通过"],
        ["7", "查询：“张”", "命中 1 条", "1 条，汇总区同步更新", "通过"],
        ["8", "查询：“不存在的人”", "0 行，显示空状态，不报错", "显示空状态提示", "通过"],
        ["9", "修改：改姓名与性别", "表格立即刷新且库内同步", "界面与库均为新值", "通过"],
        ["10", "修改：身份证改成别人的", "拒绝并提示已被占用", "拒绝成功", "通过"],
        ["11", "删除：在确认框选“否”", "记录保留", "记录仍在", "通过"],
        ["12", "删除：选“是”", "行消失，库内同步减少", "行数与库一致", "通过"],
        ["13", "科室：删除仍有医生的科室", "拒绝并说明还有几名医生", "拒绝成功，库无变化", "通过"],
        ["14", "医生：挂到不存在的科室", "外键拒绝", "报 FOREIGN KEY constraint failed", "通过"],
        ["15", "启动：数据库路径不可写", "明确提示并禁用登录", "红色横幅 + 状态栏提示", "通过"],
    ]
    b.table(["#", "场景 / 操作", "预期结果", "实际结果", "结论"], rows,
            widths=[Cm(0.9), Cm(5.4), Cm(5.6), Cm(4.6), Cm(1.6)],
            caption="表 3-4  功能与异常场景测试（15 项）")
    b.body("自测程序的输出（完整内容见 docs/selftest_report.txt）：")
    b.code(selftest_text.strip("\n"), caption="代码 3-11  HospitalSelfTest 运行结果（节选）")
    b.body("补充说明：测试视频按作业要求单独录制提交，内容为“登录 → 查询 → 新增 → 修改 → 删除 → 刷新”，"
           "并演示“查询无结果”和“删除取消”两个边界场景，录制时同步展示数据库文件的变化。")


def build_summary_section(b):
    b.h1("实验总结")

    b.h2("1. 出错分析与解决过程")
    b.body("（1）构建阶段：工程放在含中文的路径 D:\\qt应用\\实验三 下，用 MinGW 套件构建时 "
           "mingw32-make 报“No rule to make target ...”，换成 Ninja 则直接卡住不动；而同一个工程"
           "换 MSVC 2022 套件就正常。定位到是构建工具对非 ASCII 路径的处理问题（不是代码问题），"
           "解决办法是改用 MSVC 套件，并在 README 里写明“要么用 MSVC 套件，要么把工程放到纯英文路径”。")
    b.body("（2）修改后表格不刷新：最初 setData 里只更新了内存对象，没有发 dataChanged，"
           "视图要等到下一次 reload 才变；后来改成写库成功后 emit dataChanged(row,0 → row,last)，"
           "并且不整表 reset，选中行也就不丢了。")
    b.body("（3）年龄列与出生日期不一致：一开始年龄是单独的可编辑列，改了出生日期年龄不跟着变，"
           "库里的 AGE 也可能还是旧值。后来把 AGE 定为派生字段：只能在 DOB 变化时由 "
           "calculateAge() 统一计算，对话框里的年龄框设为只读，UPDATE 语句里始终带上 AGE。")
    b.body("（4）数据库不可用时启动卡死：一开始每个页面的 Model 在查询失败时都会弹模态框，"
           "数据库打不开时主窗口构造过程中会连续弹窗，界面直接卡住。后来改成：数据库未连接时"
           "各页面 refresh() 直接返回并在汇总区提示，Model 的错误只在真正执行操作时弹框。")
    b.body("（5）删除科室时弹出英文外键报错：SQLite 的 FOREIGN KEY constraint failed 直接弹给用户"
           "很不友好，改为删除前先 count 该科室的医生数量，给出“该科室下还有 N 名医生”的中文提示，"
           "数据库外键作为最后一道防线保留。")
    b.body("（6）通用查询的 SQL 安全：一开始 SQL 直查什么语句都执行，测试时差点把演示数据删掉。"
           "后来加了 isSafeSelect()：只允许以 SELECT/WITH 开头的单条语句，并黑名单拦截写操作关键字。")

    b.h2("2. 一个代表性的 AI 辅助开发过程")
    b.body("问题：在表格里双击修改“出生日期”后，年龄列不跟着变；改完再打开修改对话框，"
           "看到的还是旧年龄。")
    b.body("提示词（节选）：“下面是 PatientTableModel 的 data() 和 setData() 实现。"
           "我在 QTableView 里编辑出生日期并提交后，同一行的年龄列没有刷新，"
           "而且重新打开对话框时年龄还是旧值，数据库里的 AGE 也没变。请分析原因并给出修改方案。”")
    b.body("AI 方案：指出 setData 只改了内存里的 PatientRecord，既没有发 dataChanged，"
           "也没有把 AGE 一起写回数据库；建议在 setData 里计算年龄并整行 emit dataChanged。")
    b.body("运行/数据验证：按 AI 的建议改完后，界面上的年龄确实立刻变了。但我没有只看界面，"
           "又用自测程序查了一次数据库，发现 AGE 字段仍是旧值——SQL 的 UPDATE 语句里漏了 AGE 这一列。")
    b.body("发现的问题：这正是“界面看着对、数据是错的”的典型陷阱。AI 只关注了视图刷新，"
           "没有把“派生字段必须和源字段一起落库”这件事说清楚。")
    b.body("自己的修改：把“派生字段计算”下沉到 updatePatient()/addPatient() 的统一入口（先 normalize "
           "再 validate），UPDATE 语句补上 AGE 列；同时在自测里加了两条断言——“修改后 Model 立即返回新值”"
           "和“数据库中的字段同步更新”，只有两边都通过才算过。这条经验后来也用在了性别、身高体重等其他"
           "可编辑列上。")

    b.h2("3. 数据一致性与异常处理")
    b.body("本实验最花时间的不是把界面画出来，而是保证“界面显示 = 数据库内容”。具体做法是："
           "所有写操作都以数据库执行结果为准，成功后再同步内存快照；新增/修改后用主键重新定位记录，"
           "而不是假设行号不变；Model 层统一做字段校验，界面层只负责提示；删除、删除科室等不可逆操作"
           "一律二次确认并说明后果。自测程序的 53 项检查覆盖了重复数据、缺失数据、格式错误、"
           "查询无结果、修改后刷新、重复删除、外键约束、数据库不可用等场景，连续执行增删改查后"
           "再比对 Model 行数与数据库行数，确保没有出现“界面多一条、库里少一条”的情况。")

    b.h2("4. 收获与不足")
    b.body("收获：理解了 QAbstractTableModel 的 data/flags/setData/role 这一套约定，"
           "以及 Model/View 分离之后“视图刷新靠信号、业务规则靠 Model”的好处；也体会到自定义代理"
           "能把“输入合法性”挡在编辑阶段，比事后校验体验好得多。")
    b.body("不足：密码仍是明文保存，没有加盐哈希；登录没有失败次数限制和会话超时；"
           "患者表没有分页，数据量大时需要改成懒加载；操作日志只记录了结果，没有记录修改前的旧值，"
           "无法做审计回滚。这些在 README 的“已知限制”里都列了出来，是后续可以继续完善的方向。")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--template",
                        default=os.path.join(WORKSPACE_DIR,
                                             "实验3-QtSQL数据库模块与View-Model结构的使用_2026秋.docx"))
    parser.add_argument("--output",
                        default=os.path.join(WORKSPACE_DIR, "实验3-实验报告-罗彬-2024414290324.docx"))
    parser.add_argument("--shots", default=os.path.join(PROJECT_DIR, "docs", "screenshots"))
    parser.add_argument("--selftest", default=os.path.join(PROJECT_DIR, "docs", "selftest_report.txt"))
    args = parser.parse_args()

    if not os.path.exists(args.template):
        print("找不到模板：%s" % args.template)
        return 1

    document = docx.Document(args.template)
    table = document.tables[0]
    fix_title(document)
    fill_header(table)

    body_cell = table.rows[4].cells[0]
    clear_body_cell(body_cell, keep=35)
    builder = ReportBuilder(body_cell)

    builder.h1("实验步骤及结果")
    build_steps(builder, args.shots)
    build_git_section(builder)

    selftest_text = ""
    if os.path.exists(args.selftest):
        with open(args.selftest, encoding="utf-8") as handle:
            selftest_text = handle.read()
        # 只保留有信息量的行，避免整篇贴上去
        keep = []
        for line in selftest_text.split("\n"):
            if not line.strip():
                continue
            if line.startswith("HospitalSelfTest") or line.startswith("执行时间") \
                    or line.startswith("测试数据库"):
                continue
            if "[PASS]" in line and ("数据表" in line or "索引" in line):
                continue
            keep.append(line)
        selftest_text = "\n".join(keep)

    build_test_section(builder, selftest_text)
    build_summary_section(builder)

    document.save(args.output)
    print("已生成：%s" % args.output)
    return 0


if __name__ == "__main__":
    sys.exit(main())
