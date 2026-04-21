#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "./monitor.h"


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->portCombo->addItem("ttyACM0");
    ui->portCombo->addItem("ttyACM1");
    ui->baudCombo->addItem("9600");
    ui->baudCombo->addItem("115200");
}

MainWindow::~MainWindow()
{
    delete ui;
    if(serial->isOpen()) serial->close();
}

void MainWindow::on_connectButton_clicked()
{
    QString selectedPort = ui->portCombo->currentText();
    QString selectedBaudRate = ui->baudCombo->currentText();

    QString portName = ui->portCombo->currentText();
    int baud = ui->baudCombo->currentText().toInt();

    serial = new QSerialPort(this);

    serial->setPortName(portName);
    serial->setParity(QSerialPort::NoParity);
    serial->setStopBits(QSerialPort::OneStop);
    serial->setFlowControl(QSerialPort::NoFlowControl);

    if (selectedBaudRate == "9600") {
        serial->setBaudRate(QSerialPort::Baud9600);
    } else if (selectedBaudRate == "115200") {
        serial->setBaudRate(QSerialPort::Baud115200);
    } else {
        serial->setBaudRate(QSerialPort::Baud9600); // 기본값
    }

    qint64 pid = getSerialPortPID(portName);

    if (serial->open(QIODevice::ReadWrite)) {
        ui->textBrowser->append("Connection: Port Opened (" + portName + ")");
        // success to connect.
    }
    else {
        QString errorMsg = "Error: " + serial->errorString();
        ui->textBrowser->append(errorMsg);
    }

    connect(serial, &QSerialPort::readyRead, this, &MainWindow::readData);
}


void MainWindow::readData() {
    // m_buffer create -> \r\n comes -> append(buffdata);
    m_buffer.append(serial->readAll());

    while(m_buffer.contains('$') && m_buffer.contains('#')) {
        int start = m_buffer.indexOf('$');
        int end = m_buffer.indexOf('#', start);

        if(end == -1) break;

        QByteArray packet = m_buffer.mid(start + 1, end-start-1);

        m_buffer.remove(0, end + 1);
        if (packet.isEmpty() == false) {
            ui->textBrowser->append(packet);
            parseProtocol(packet);
        }
    }
}

void MainWindow::parseProtocol(const QByteArray &packet) {
    //, : divide
    QString data = QString::fromUtf8(packet);
    QStringList parts = data.split(',');

    if(parts.size() < 2) return;

    for (int i=1; i<parts.size(); ++i) {
        QStringList item = parts[i].split(':');
        if (item.size() < 3) continue;

        int sensorID = item[0].toInt();
        int dataType = item[1].toInt();
        QString valueStr = item[2];

        if (sensorID == ID_ENV_TEMP) {
            ui->tempValue->setText("TEMP: " + valueStr + " 'C");
        }
        else if(sensorID == ID_OUT_LED_STATE) {
            ui->ledValue->setText("LED: " + valueStr);
        }

    }
}

void MainWindow::on_ledBlinkButton_clicked()
{
    if (serial->isOpen()) {
        QString str = "led toggle 1000\r\n";
        qint64 bytesWritten = serial->write(str.toUtf8());
        serial->flush();

        if (bytesWritten == -1) {
            ui->textBrowser->append("Failed to transmit");
        }
        else {
            ui->textBrowser->append("TX -> " + str);
        }
    }


}

// if (serial->isOpen()) {
//     QString str = "led on\r\n";
//     qint64 bytesWritten = serial->write(str.toUtf8());
//     serial->flush();

//     if (bytesWritten == -1) {
//         ui->textBrowser->append("Failed to transmit");
//     }
//     else {
//         ui->textBrowser->append("TX -> " + str);
//     }
// }

void MainWindow::on_monitorStartButton_clicked()
{
    if (serial->isOpen()) {
        QString str = "mon on 100\r\n";
        qint64 bytesWritten = serial->write(str.toUtf8());
        serial->flush();

        if (bytesWritten == -1) {
            ui->textBrowser->append("Failed to transmit");
        }
        else {
            ui->textBrowser->append("TX -> " + str);
        }
    }
}


void MainWindow::on_monitorStopButton_clicked()
{
    if (serial->isOpen()) {
        QString str = "mon off\r\n";
        qint64 bytesWritten = serial->write(str.toUtf8());
        serial->flush();

        str = "temp\r\n";
        bytesWritten = serial->write(str.toUtf8());
        serial->flush();

        str = "led off\r\n";
        bytesWritten = serial->write(str.toUtf8());
        serial->flush();

        if (bytesWritten == -1) {
            ui->textBrowser->append("Failed to transmit");
        }
        else {
            ui->textBrowser->append("TX -> " + str);
        }
    }

}

qint64 MainWindow::getSerialPortPID(QString portPath) {
    QProcess process;
    process.start("lsof", QStringList() << "-t" << portPath);
    process.waitForFinished();

    QString output = process.readAllStandardOutput().trimmed();

    if(output.isEmpty()) {
        return 0;
    }

    return output.toLongLong();
}
