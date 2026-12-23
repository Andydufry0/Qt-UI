#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "appconfig.h"
#include "imagedisplaywidget.h"
#include "logwidget.h"

#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QSplitter>
#include <QTimer>
#include <QToolBar>
#include <QDebug>

namespace {
// 生成一张含渐变背景、棋盘格、十字线与文字的合成测试图，用于开箱验证缩放/平移。
QImage makeTestImage()
{
    const int w = 2000, h = 1500;
    QImage image(w, h, QImage::Format_RGB32);

    // 逐行渐变填充
    for (int y = 0; y < h; ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const int r = (x * 255) / w;
            const int g = (y * 255) / h;
            const int b = ((x + y) * 255) / (w + h);
            line[x] = qRgb(r, g, b);
        }
    }

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);

    // 棋盘格标定区
    const int cell = 40;
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x)
            painter.fillRect(x * cell, y * cell, cell, cell,
                             (x + y) % 2 ? Qt::black : Qt::white);

    // 中心十字线与圆环
    painter.setPen(Qt::red);
    painter.drawLine(w / 2, h / 2 - 200, w / 2, h / 2 + 200);
    painter.drawLine(w / 2 - 200, h / 2, w / 2 + 200, h / 2);
    painter.drawEllipse(QPoint(w / 2, h / 2), 150, 150);

    // 文字标注
    painter.setPen(Qt::yellow);
    painter.setFont(QFont("Arial", 36));
    painter.drawText(40, h - 60, QString("%1 x %2").arg(w).arg(h));

    return image;
}
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle(QStringLiteral("Vision-Ai 图像显示测试"));

    // 恢复上次的窗口几何
    const QByteArray geometry = AppConfig::get(QStringLiteral("ui/geometry")).toByteArray();
    if (!geometry.isEmpty())
        restoreGeometry(geometry);

    m_display = new ImageDisplayWidget;
    m_log = new LogWidget;

    m_splitter = new QSplitter(Qt::Vertical, this);
    m_splitter->addWidget(m_display);
    m_splitter->addWidget(m_log);
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 0);
    m_splitter->setCollapsible(1, false);
    // 恢复上次的面板分割位置，无记录时用默认值
    const QByteArray splitterState = AppConfig::get(QStringLiteral("ui/splitter")).toByteArray();
    if (!splitterState.isEmpty())
        m_splitter->restoreState(splitterState);
    else
        m_splitter->setSizes({600, 160});
    setCentralWidget(m_splitter);

    makeToolbar();

    qDebug() << "Qt 消息通道已接入 LogWidget(qDebug/qWarning/qCritical 自动显示并落盘)";
    m_log->appendLog(LogWidget::Info, QStringLiteral("程序启动"));
    m_display->setImage(makeTestImage());
    // 窗口显示并完成布局后再适配，否则 viewport 尺寸未定导致适配比例错误
    QTimer::singleShot(0, m_display, &ImageDisplayWidget::fitView);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::makeToolbar()
{
    QToolBar *bar = addToolBar(QStringLiteral("main"));
    bar->setMovable(false);

    QAction *openAct = bar->addAction(QStringLiteral("打开图像"));
    connect(openAct, &QAction::triggered, this, &MainWindow::openImage);

    QAction *fitAct = bar->addAction(QStringLiteral("适配窗口"));
    connect(fitAct, &QAction::triggered, m_display, &ImageDisplayWidget::fitView);

    QAction *resetAct = bar->addAction(QStringLiteral("1:1 显示"));
    connect(resetAct, &QAction::triggered, m_display, &ImageDisplayWidget::resetView);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    AppConfig::set(QStringLiteral("ui/geometry"), saveGeometry());
    AppConfig::set(QStringLiteral("ui/splitter"), m_splitter->saveState());
    AppConfig::sync(); // 立即写盘，确保断电等异常情况下配置不丢
    QMainWindow::closeEvent(event);
}

void MainWindow::openImage()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("打开图像"), QString(),
        QStringLiteral("图像文件 (*.png *.jpg *.jpeg *.bmp *.tif *.tiff);;所有文件 (*)"));
    if (path.isEmpty())
        return;
    QImage image(path);
    if (image.isNull()) {
        statusBar()->showMessage(QStringLiteral("图像加载失败: %1").arg(path), 5000);
        m_log->appendLog(LogWidget::Error, QStringLiteral("图像加载失败: %1").arg(path));
        return;
    }
    m_display->setImage(image);
    m_display->fitView();
    statusBar()->showMessage(QStringLiteral("已加载 %1 (%2 x %3)")
                                 .arg(path, QString::number(image.width()),
                                      QString::number(image.height())));
    m_log->appendLog(LogWidget::Info, QStringLiteral("已加载 %1 (%2 x %3)")
                        .arg(path, QString::number(image.width()),
                             QString::number(image.height())));
}

