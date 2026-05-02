#pragma once
#include <QObject>
#include <QSerialPort>
#include <QByteArray>
#include <QString>

/**
 * @brief QSerialPort 封装
 *
 * 提供异步读写接口，通过 dataReceived 信号通知上层数据到达。
 */
class SerialComm : public QObject
{
    Q_OBJECT
public:
    explicit SerialComm(QObject* parent = nullptr);
    ~SerialComm() override;

    bool open(const QString& portName, int baud = 115200);
    void close();
    bool isOpen() const;

    /**
     * @brief 发送数据（异步写，立即返回）
     */
    void sendData(const QByteArray& data);

    QString portName() const;

signals:
    void dataReceived(const QByteArray& data);
    void errorOccurred(const QString& msg);

private slots:
    void onReadyRead();
    void onError(QSerialPort::SerialPortError error);

private:
    QSerialPort* m_port{nullptr};
};
