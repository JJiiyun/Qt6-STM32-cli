#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QProcess>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_connectButton_clicked();
    void readData();
    void on_ledBlinkButton_clicked();

    void on_monitorStartButton_clicked();

    void on_monitorStopButton_clicked();
    qint64 getSerialPortPID(QString portPath);

private:
    Ui::MainWindow *ui;
    QSerialPort *serial;
    QByteArray m_buffer;
    void parseProtocol(const QByteArray &data);
};
#endif // MAINWINDOW_H
