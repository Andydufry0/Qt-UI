#include "logwidget.h"

#include "appconfig.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QDateTime>
#include <QTextStream>
#include <QVBoxLayout>

namespace {
constexpr int kMaxBlocks = 5000; // 日志行数上限，超过自动丢弃最旧内容

LogWidget *s_sink = nullptr; // 当前日志控件实例，用于 Qt 消息转发

// Qt 日志通道转发：qDebug/qWarning/qCritical 自动进入日志控件
void qtMessageRedirect(QtMsgType type, const QMessageLogContext &, const QString &message)
{
    if (!s_sink)
        return;
    LogWidget::Level level = LogWidget::Info;
    switch (type) {
    case QtDebugMsg:    level = LogWidget::Debug;   break;
    case QtInfoMsg:     level = LogWidget::Info;    break;
    case QtWarningMsg:  level = LogWidget::Warning; break;
    case QtCriticalMsg:
    case QtFatalMsg:    level = LogWidget::Error;   break;
    }
    s_sink->appendLog(level, message);
}

const char *levelName(int level)
{
    switch (level) {
    case LogWidget::Debug:   return "DEBUG";
    case LogWidget::Info:    return "INFO ";
    case LogWidget::Warning: return "WARN ";
    default:                 return "ERROR";
    }
}

QString levelColor(int level)
{
    switch (level) {
    case LogWidget::Debug:   return QStringLiteral("#888888");
    case LogWidget::Info:    return QStringLiteral("#202020");
    case LogWidget::Warning: return QStringLiteral("#B88600");
    default:                 return QStringLiteral("#C00000");
    }
}
} // namespace

LogWidget::LogWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    m_view = new QPlainTextEdit;
    m_view->setReadOnly(true);
    m_view->setMaximumBlockCount(kMaxBlocks);
    m_view->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_view->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    auto *bar = new QHBoxLayout;

    bar->addWidget(new QLabel(tr("等级:")));
    m_levelFilter = new QComboBox;
    m_levelFilter->addItem(QStringLiteral("DEBUG"));
    m_levelFilter->addItem(QStringLiteral("INFO"));
    m_levelFilter->addItem(QStringLiteral("WARN"));
    m_levelFilter->addItem(QStringLiteral("ERROR"));
    m_levelFilter->setToolTip(tr("隐藏低于所选等级的日志"));
    connect(m_levelFilter, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                m_minLevel = index;
                AppConfig::set(QStringLiteral("log/minLevel"), index);
            });
    // 恢复上次保存的等级过滤
    const int savedLevel = qBound(0, AppConfig::get(QStringLiteral("log/minLevel"), 0).toInt(), 3);
    m_levelFilter->setCurrentIndex(savedLevel);
    bar->addWidget(m_levelFilter);

    m_autoScroll = new QCheckBox(tr("自动滚动"));
    m_autoScroll->setChecked(AppConfig::get(QStringLiteral("log/autoScroll"), true).toBool());
    connect(m_autoScroll, &QCheckBox::toggled, this, [](bool on) {
        AppConfig::set(QStringLiteral("log/autoScroll"), on);
    });
    bar->addWidget(m_autoScroll);

    m_saveToFile = new QCheckBox(tr("本地保存"));
    m_saveToFile->setChecked(AppConfig::get(QStringLiteral("log/saveToFile"), true).toBool());
    m_saveToFile->setToolTip(tr("自动写入程序目录下 logs/log_日期.log，按天滚动"));
    connect(m_saveToFile, &QCheckBox::toggled, this, [](bool on) {
        AppConfig::set(QStringLiteral("log/saveToFile"), on);
    });
    bar->addWidget(m_saveToFile);

    bar->addStretch();

    auto *saveBtn = new QPushButton(tr("导出"));
    saveBtn->setToolTip(tr("将当前日志导出为文本文件"));
    connect(saveBtn, &QPushButton::clicked, this, &LogWidget::saveLog);
    bar->addWidget(saveBtn);

    auto *clearBtn = new QPushButton(tr("清空"));
    connect(clearBtn, &QPushButton::clicked, m_view, &QPlainTextEdit::clear);
    bar->addWidget(clearBtn);

    layout->addLayout(bar);

    layout->addWidget(m_view);

    connect(this, &LogWidget::entryAppended, this, &LogWidget::onEntryAppended);

    // 接入 Qt 日志通道，qDebug/qWarning/qCritical 自动转发到本控件
    s_sink = this;
    qInstallMessageHandler(qtMessageRedirect);
}

LogWidget::~LogWidget()
{
    if (s_sink == this) {
        s_sink = nullptr;
        qInstallMessageHandler(nullptr);
    }
}

void LogWidget::appendLog(LogWidget::Level level, const QString &message)
{
    emit entryAppended(static_cast<int>(level), message);
}

void LogWidget::onEntryAppended(int level, const QString &message)
{
    // 本地文件记录全量日志，不受界面等级过滤影响
    writeToFile(level, message);

    if (level < m_minLevel)
        return;

    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz"));
    const QString line = QStringLiteral("[%1] [%2] %3")
                             .arg(stamp, QString::fromLatin1(levelName(level)),
                                  message.toHtmlEscaped());
    m_view->appendHtml(QStringLiteral("<span style=\"color:%1;\">%2</span>")
                           .arg(levelColor(level), line));

    if (m_autoScroll->isChecked())
        m_view->ensureCursorVisible();
}

void LogWidget::writeToFile(int level, const QString &message)
{
    if (!m_saveToFile->isChecked())
        return;

    // 按天滚动：日期变化时切换到新文件
    const QString date = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd"));
    if (m_fileDate != date || !m_file.isOpen()) {
        if (m_file.isOpen())
            m_file.close();
        const QString dir = QCoreApplication::applicationDirPath() + QStringLiteral("/logs");
        QDir().mkpath(dir);
        m_file.setFileName(dir + QStringLiteral("/log_%1.log").arg(date));
        m_file.open(QIODevice::Append | QIODevice::Text);
        m_fileDate = date;
    }
    if (!m_file.isOpen())
        return;

    QTextStream ts(&m_file);
    ts.setCodec("UTF-8");
    ts << QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz"))
       << QStringLiteral(" [") << QString::fromLatin1(levelName(level)).trimmed()
       << QStringLiteral("] ") << message << '\n';
}

void LogWidget::saveLog()
{
    const QString defaultName = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_hhmmss"))
                                + QStringLiteral(".log");
    const QString path = QFileDialog::getSaveFileName(this, tr("导出日志"), defaultName,
                                                      tr("日志文件 (*.log *.txt);;所有文件 (*)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("导出失败"), file.errorString());
        return;
    }
    file.write(m_view->toPlainText().toUtf8());
    appendLog(Info, tr("日志已导出: %1").arg(path));
}
