#include "SerialComm.h"
#include <QDebug>

SerialComm::SerialComm(QObject* parent)
    : QObject(parent)
    , m_port(new QSerialPort(this))
{
    connect(m_port, &QSerialPort::readyRead,
            this,   &SerialComm::onReadyRead);
    connect(m_port, &QSerialPort::errorOccurred,
            this,   &SerialComm::onError);
}

SerialComm::~SerialComm()
{
    close();
}

bool SerialComm::open(const QString& portName, int baud)
{
    if (m_port->isOpen()) m_port->close();

    m_port->setPortName(portName);
    m_port->setBaudRate(baud);
    m_port->setDataBits(QSerialPort::Data8);
    m_port->setParity(QSerialPort::NoParity);
    m_port->setStopBits(QSerialPort::OneStop);
    m_port->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_port->open(QIODevice::ReadWrite)) {
        emit errorOccurred(QString("串口打开失败 [%1]: %2")
            .arg(portName).arg(m_port->errorString()));
        return false;
    }
    return true;
}

void SerialComm::close()
{
    if (m_port && m_port->isOpen())
        m_port->close();
}

bool SerialComm::isOpen() const
{
    return m_port && m_port->isOpen();
}

void SerialComm::sendData(const QByteArray& data)
{
    if (!isOpen()) return;
    m_port->write(data);
}

QString SerialComm::portName() const
{
    return m_port ? m_port->portName() : QString();
}

void SerialComm::onReadyRead()
{
    QByteArray data = m_port->readAll();
    if (!data.isEmpty())
        emit dataReceived(data);
}

void SerialComm::onError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) return;
    emit errorOccurred(QString("串口错误 [%1]: %2")
        .arg(m_port->portName()).arg(m_port->errorString()));
}
