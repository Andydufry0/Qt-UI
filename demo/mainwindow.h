#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class ImageDisplayWidget;
class LogWidget;
class QSplitter;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void openImage();

protected:
    // 退出前保存窗口几何与界面状态
    void closeEvent(QCloseEvent *event) override;

private:
    void makeToolbar();

    Ui::MainWindow *ui = nullptr;
    ImageDisplayWidget *m_display = nullptr;
    LogWidget *m_log = nullptr;
    QSplitter *m_splitter = nullptr;
};
#endif // MAINWINDOW_H
