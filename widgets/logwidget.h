#pragma once

#include <QWidget>
#include <QString>
#include <QFile>

class QPlainTextEdit;
class QComboBox;
class QCheckBox;

/**
 * 工业风格日志输出控件。
 *
 * 特性：
 *  - 每条日志带 [yyyy-MM-dd hh:mm:ss.zzz] 时间戳与等级，按等级着色
 *  - 等级过滤下拉框：隐藏低于所选等级的日志
 *  - 自动本地保存：追加写入 exe 同目录 logs/log_yyyyMMdd.log，按天滚动；
 *    文件记录全量日志，不受界面等级过滤影响；可用"本地保存"勾选框开关
 *  - 自动接入 Qt 日志通道：qDebug/qWarning/qCritical 自动转发到本控件
 *  - 行数上限 5000 行，自动丢弃最旧内容，防止长时间运行内存膨胀
 *  - 支持手动导出为 .log 文本文件、清空、自动滚动开关
 *  - appendLog 可从任意线程调用，内部通过队列信号保证线程安全
 *
 * 用法：
 *   logWidget->appendLog(LogWidget::Info, QStringLiteral("加载完成"));
 *   qDebug() << "任意 Qt 日志";            // 自动出现在面板并落盘
 */
class LogWidget : public QWidget
{
    Q_OBJECT

public:
    enum Level { Debug = 0, Info = 1, Warning = 2, Error = 3 };

    explicit LogWidget(QWidget *parent = nullptr);
    ~LogWidget() override;

public slots:
    // 追加一条日志。线程安全：跨线程调用时自动经队列信号投递到 UI 线程。
    void appendLog(LogWidget::Level level, const QString &message);

signals:
    // 内部信号：appendLog 发出，参数用 int 以支持跨线程队列投递
    void entryAppended(int level, const QString &message);

private slots:
    void onEntryAppended(int level, const QString &message);
    void saveLog();

private:
    // 将日志追加写入本地文件（按天滚动），仅可在 UI 线程调用
    void writeToFile(int level, const QString &message);

    QPlainTextEdit *m_view = nullptr;
    QComboBox *m_levelFilter = nullptr;
    QCheckBox *m_autoScroll = nullptr;
    QCheckBox *m_saveToFile = nullptr;
    int m_minLevel = Debug;
    QFile m_file;
    QString m_fileDate;
};
