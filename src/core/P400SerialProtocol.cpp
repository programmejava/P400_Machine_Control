#include "P400SerialProtocol.h"
#include <QRegularExpression>

namespace P400SerialProtocol
{

QByteArray buildBurnCommand(const QString& customData)
{
    // 格式：`P{数据}\r\n
    // 命令起始字符为反引号+P两字节
    QString data = customData.isEmpty() ? QStringLiteral(" ") : customData;
    return ("`P" + data + "\r\n").toUtf8();
}

QByteArray buildQueryCommand(char channelId, const QString& id)
{
    // 格式：`C{通道}{ID}\r\n
    QString cmd = QString("`C%1%2\r\n").arg(QChar(channelId)).arg(id);
    return cmd.toUtf8();
}

QueryResult parseQueryResponse(const QByteArray& response)
{
    QueryResult result;
    // 期望: `C{ch}-{data}-{0|1}
    QString s = QString::fromUtf8(response).trimmed();

    if (s.length() < 5) return result;
    if (!s.startsWith("`C"))  return result;

    // 去掉前缀 `C
    s = s.mid(2);

    // 第一个字符是通道
    result.channelId = s.at(0).toLatin1();
    s = s.mid(1);  // 剩余: -{data}-{0|1}

    // 按 '-' 分割
    QStringList parts = s.split('-');
    if (parts.size() < 2) return result;

    // parts[0] 可能为空（紧跟在通道字符后面的'-'）
    // parts[-2] = 数据，parts[-1] = 结果码
    QString resultCode = parts.last();
    parts.removeLast();
    result.returnedData = parts.join('-').remove(0, 1);  // 去掉第一个'-'

    bool ok = false;
    int code = resultCode.toInt(&ok);
    if (!ok) return result;

    result.success = (code == 0);
    result.valid   = true;
    return result;
}

QString generateCustomData(const QString& format, int seq, const QDateTime& dt)
{
    QString result = format;

    // {YYYYMMDD}
    result.replace("{YYYYMMDD}", dt.toString("yyyyMMdd"));

    // {HHMMSS}
    result.replace("{HHMMSS}", dt.toString("HHmmss"));

    // {seq:Nd} — 提取宽度N，格式化序号
    static QRegularExpression seqRe(R"(\{seq:(\d+)d\})");
    QRegularExpressionMatch m = seqRe.match(result);
    if (m.hasMatch()) {
        int width = m.captured(1).toInt();
        QString seqStr = QString("%1").arg(seq, width, 10, QChar('0'));
        result.replace(m.captured(0), seqStr);
    }

    return result;
}

} // namespace P400SerialProtocol
