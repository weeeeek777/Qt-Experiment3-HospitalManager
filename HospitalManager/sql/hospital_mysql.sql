-- ============================================================================
-- 医院诊疗系统 · 数据库建表脚本（MySQL 8.x，Navicat 可直接粘贴执行）
-- 实验三：QtSQL 数据库模块与 View-Model 结构的使用
-- 开发者：罗彬    学号：2024414290324    班级：软件三班
--
-- 用法：Navicat 连上 MySQL → 右键连接「新建查询」→ 粘贴本文件全部内容 → 运行
--       脚本可重复执行（开头会先删库重建），执行完在左侧刷新即可看到
--       hospital 库下的 5 张表和演示数据。
-- ============================================================================

SET NAMES utf8mb4;

DROP DATABASE IF EXISTS `hospital`;
CREATE DATABASE `hospital`
    DEFAULT CHARACTER SET utf8mb4
    COLLATE utf8mb4_general_ci;
USE `hospital`;

SET FOREIGN_KEY_CHECKS = 0;
DROP TABLE IF EXISTS `History`;
DROP TABLE IF EXISTS `Doctor`;
DROP TABLE IF EXISTS `Department`;
DROP TABLE IF EXISTS `Patient`;
DROP TABLE IF EXISTS `User`;
SET FOREIGN_KEY_CHECKS = 1;

-- ---------------------------------------------------------------------------
-- 1. 用户表 User（登录校验用）
-- ---------------------------------------------------------------------------
CREATE TABLE `User` (
    `ID`       VARCHAR(32) NOT NULL COMMENT '主键：32 位编号（UUID 去连字符）',
    `FULLNAME` VARCHAR(50) NOT NULL COMMENT '姓名',
    `USERNAME` VARCHAR(50) NOT NULL COMMENT '登录名',
    `PASSWORD` VARCHAR(64) NOT NULL COMMENT '密码（课程演示用明文，实际应存哈希）',
    PRIMARY KEY (`ID`),
    UNIQUE KEY `uk_user_username` (`USERNAME`)
) ENGINE = InnoDB DEFAULT CHARSET = utf8mb4 COMMENT '登录用户';

-- ---------------------------------------------------------------------------
-- 2. 患者表 Patient
-- ---------------------------------------------------------------------------
CREATE TABLE `Patient` (
    `ID`               VARCHAR(32)  NOT NULL COMMENT '主键',
    `ID_CARD`          VARCHAR(20)  NOT NULL COMMENT '身份证号（18 位）',
    `NAME`             VARCHAR(50)  NOT NULL COMMENT '姓名',
    `SEX`              TINYINT      NOT NULL DEFAULT 1 COMMENT '性别：1 男 / 2 女',
    `DOB`              DATE         DEFAULT NULL COMMENT '出生日期',
    `HEIGHT`           DECIMAL(5, 1) DEFAULT 0 COMMENT '身高 cm',
    `WEIGHT`           DECIMAL(5, 1) DEFAULT 0 COMMENT '体重 kg',
    `MOBILEPHONE`      VARCHAR(20)  DEFAULT NULL COMMENT '手机号（11 位）',
    `AGE`              SMALLINT     DEFAULT 0 COMMENT '年龄：由 DOB 推导，不手工录入',
    `CREATEDTIMESTAMP` DATETIME     DEFAULT NULL COMMENT '建档时间',
    PRIMARY KEY (`ID`),
    UNIQUE KEY `uk_patient_idcard` (`ID_CARD`),
    KEY `idx_patient_name` (`NAME`),
    KEY `idx_patient_mobile` (`MOBILEPHONE`)
) ENGINE = InnoDB DEFAULT CHARSET = utf8mb4 COMMENT '患者信息';

-- ---------------------------------------------------------------------------
-- 3. 科室表 Department
-- ---------------------------------------------------------------------------
CREATE TABLE `Department` (
    `ID`   VARCHAR(32) NOT NULL,
    `NAME` VARCHAR(50) NOT NULL COMMENT '科室名称',
    PRIMARY KEY (`ID`),
    UNIQUE KEY `uk_department_name` (`NAME`)
) ENGINE = InnoDB DEFAULT CHARSET = utf8mb4 COMMENT '科室';

-- ---------------------------------------------------------------------------
-- 4. 医生表 Doctor（外键指向 Department，科室下有医生时不允许删科室）
-- ---------------------------------------------------------------------------
CREATE TABLE `Doctor` (
    `ID`            VARCHAR(32) NOT NULL,
    `EMPLOYEENO`    VARCHAR(20) NOT NULL COMMENT '工号',
    `NAME`          VARCHAR(50) NOT NULL COMMENT '姓名',
    `DEPARTMENT_ID` VARCHAR(32) DEFAULT NULL COMMENT '所属科室',
    PRIMARY KEY (`ID`),
    UNIQUE KEY `uk_doctor_employeeno` (`EMPLOYEENO`),
    KEY `idx_doctor_department` (`DEPARTMENT_ID`),
    CONSTRAINT `fk_doctor_department` FOREIGN KEY (`DEPARTMENT_ID`)
        REFERENCES `Department` (`ID`) ON DELETE RESTRICT
) ENGINE = InnoDB DEFAULT CHARSET = utf8mb4 COMMENT '医生';

-- ---------------------------------------------------------------------------
-- 5. 操作记录表 History（外键指向 User，匿名操作时 USER_ID 为 NULL）
-- ---------------------------------------------------------------------------
CREATE TABLE `History` (
    `ID`        VARCHAR(32)  NOT NULL,
    `USER_ID`   VARCHAR(32)  DEFAULT NULL COMMENT '操作人，匿名操作留空',
    `EVENT`     VARCHAR(255) NOT NULL COMMENT '操作内容',
    `TIMESTAMP` DATETIME     NOT NULL COMMENT '发生时间',
    PRIMARY KEY (`ID`),
    KEY `idx_history_time` (`TIMESTAMP`),
    KEY `idx_history_user` (`USER_ID`),
    CONSTRAINT `fk_history_user` FOREIGN KEY (`USER_ID`)
        REFERENCES `User` (`ID`) ON DELETE SET NULL
) ENGINE = InnoDB DEFAULT CHARSET = utf8mb4 COMMENT '用户操作记录';

-- ===========================================================================
-- 演示数据（与程序首次运行自动写入的数据一致）
-- ===========================================================================
INSERT INTO `Department` (`ID`, `NAME`) VALUES
    ('dept00000000000000000000000001', '内科'),
    ('dept00000000000000000000000002', '外科'),
    ('dept00000000000000000000000003', '儿科'),
    ('dept00000000000000000000000004', '骨科'),
    ('dept00000000000000000000000005', '眼科');

INSERT INTO `User` (`ID`, `FULLNAME`, `USERNAME`, `PASSWORD`) VALUES
    ('user00000000000000000000000001', '系统管理员', 'admin',  '123456'),
    ('user00000000000000000000000002', '罗彬',       'luobin', '123456');

INSERT INTO `Doctor` (`ID`, `EMPLOYEENO`, `NAME`, `DEPARTMENT_ID`) VALUES
    ('doc000000000000000000000000001', 'EMP001', '赵国强', 'dept00000000000000000000000001'),
    ('doc000000000000000000000000002', 'EMP002', '钱丽',   'dept00000000000000000000000002'),
    ('doc000000000000000000000000003', 'EMP003', '孙振华', 'dept00000000000000000000000003'),
    ('doc000000000000000000000000004', 'EMP004', '李文静', 'dept00000000000000000000000004'),
    ('doc000000000000000000000000005', 'EMP005', '周天宇', 'dept00000000000000000000000005');

INSERT INTO `Patient` (`ID`, `ID_CARD`, `NAME`, `SEX`, `DOB`, `HEIGHT`, `WEIGHT`, `MOBILEPHONE`, `AGE`, `CREATEDTIMESTAMP`) VALUES
    ('pat000000000000000000000000001', '440301197803124519', '陈建国', 1, '1978-03-12', 172.0, 70.5, '13800138001', 48, NOW()),
    ('pat000000000000000000000000002', '440301198205268842', '李秀兰', 2, '1982-05-26', 160.0, 55.0, '13900139002', 44, NOW()),
    ('pat000000000000000000000000003', '440301199011073312', '王海涛', 1, '1990-11-07', 178.0, 78.2, '13700137003', 36, NOW()),
    ('pat000000000000000000000000004', '440301199507214426', '张丽娟', 2, '1995-07-21', 165.0, 52.8, '13600136004', 31, NOW()),
    ('pat000000000000000000000000005', '440301196512309215', '刘志强', 1, '1965-12-30', 170.0, 68.0, '13500135005', 60, NOW()),
    ('pat000000000000000000000000006', '440301200002185523', '赵敏',   2, '2000-02-18', 168.0, 54.6, '13400134006', 26, NOW()),
    ('pat000000000000000000000000007', '440301198809307731', '周文彬', 1, '1988-09-30', 175.0, 72.4, '13300133007', 38, NOW()),
    ('pat000000000000000000000000008', '440301195804211624', '吴淑芬', 2, '1958-04-21', 158.0, 60.2, '13200132008', 68, NOW()),
    ('pat000000000000000000000000009', '440301200103065518', '郑浩然', 1, '2001-03-06', 182.0, 80.1, '13100131009', 25, NOW()),
    ('pat000000000000000000000000010', '440301199310221126', '孙雅静', 2, '1993-10-22', 163.0, 50.5, '13000130010', 33, NOW()),
    ('pat000000000000000000000000011', '440301197107145839', '黄伟民', 1, '1971-07-14', 174.0, 75.9, '15900159011', 55, NOW()),
    ('pat000000000000000000000000012', '440301200408092245', '林小雨', 2, '2004-08-09', 161.0, 48.3, '15800158012', 22, NOW());
