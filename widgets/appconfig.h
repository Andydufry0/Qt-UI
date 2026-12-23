#pragma once

#include <QSettings>
#include <QVariant>

/**
 * 全局参数存取类（单例实现，静态接口调用）。
 *
 * - INI 文件位于 exe 同目录 config.ini，随程序便携部署
 * - 启动首次调用时自动加载，set() 后由 QSettings 自动延迟写盘
 * - 任意键值对（QVariant 支持 bool/int/double/string/字节数组等）
 * - QSettings 自身线程安全，可在任意线程调用
 *
 * 用法：
 *   AppConfig::set("log/minLevel", 1);
 *   int lv = AppConfig::get("log/minLevel", 0).toInt();
 */
class AppConfig
{
public:
    // 读取参数，不存在时返回 defaultValue
    static QVariant get(const QString &key, const QVariant &defaultValue = QVariant());

    // 写入参数
    static void set(const QString &key, const QVariant &value);

    // 立即写盘（应用退出前调用一次即可，日常无需手动调用）
    static void sync();

private:
    AppConfig();
    static AppConfig &instance();

    QSettings m_settings;
};
