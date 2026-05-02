#pragma once
#include <QString>
#include <QByteArray>
#include <QDateTime>

/**
 * @brief P400 串口机台模式命令封装
 *
 * 基于手册《机台信号》第7章：
 *
 * 启动烧录命令:  `P{自定义数据}\r\n
 * 查询结果命令:  `C{通道}{ID}\r\n
 * 查询响应格式:  `C{通道}-{数据}-{0|1}
 */
namespace P400SerialProtocol
{
    /**
     * @brief 构建启动烧录命令帧
     *
     * @param customData  要写入芯片的自定义字符串（纯ASCII），
     *                    如果为空，写入一个空格占位（防止P400忽略命令）
     * @return  完整的命令字节序列，含 \r\n
     */
    QByteArray buildBurnCommand(const QString& customData = QString());

    /**
     * @brief 构建查询烧录结果命令帧
     *
     * @param channelId  通道字符，如 'A' / 'B' / 'C' / 'D'
     * @param id         设备ID字符串（透传，P400会原样在响应中返回）
     * @return  完整的命令字节序列，含 \r\n
     */
    QByteArray buildQueryCommand(char channelId, const QString& id = "0");

    /**
     * @brief 解析查询响应
     */
    struct QueryResult {
        bool    valid{false};
        char    channelId{'?'};
        QString returnedData;
        bool    success{false};  // true=烧录成功, false=失败
    };

    /**
     * @brief 解析P400返回的查询响应行
     *
     * 期望格式：`C{通道}-{数据}-{0|1}
     *
     * @param response  从串口收到的一行数据（已去掉\r\n）
     */
    QueryResult parseQueryResponse(const QByteArray& response);

    /**
     * @brief 根据配置的格式字符串生成自定义数据
     *
     * 支持的占位符：
     *   {YYYYMMDD}   → 当前日期，如 20260502
     *   {HHMMSS}     → 当前时间，如 103045
     *   {seq:Nd}     → N位十进制序号，如 {seq:06d} → 000001
     *
     * @param format  格式字符串
     * @param seq     当前序号
     */
    QString generateCustomData(const QString& format, int seq,
                               const QDateTime& dt = QDateTime::currentDateTime());
}
