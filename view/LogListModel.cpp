#include <iostream>
#include <QDebug>
#include <QTime>
#include "LogListModel.h"

LogListModel::LogListModel()
{
    m_columnNames[static_cast<int>(ColumnNames::time)] = "time";
    m_columnNames[static_cast<int>(ColumnNames::type)] = "type";
    m_columnNames[static_cast<int>(ColumnNames::text)] = "text";
    m_columnNames[static_cast<int>(ColumnNames::color)] = "color";
}

LogListModel::~LogListModel()
{
}

LogListModel* LogListModel::getInstance()
{
    static LogListModel  obj;
    return &obj;
}

int LogListModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)

    return m_logList.size();
}

QVariant LogListModel::data(const QModelIndex &index, int nRole) const
{
    if (!index.isValid() || index.row() < 0 || index.row() > rowCount())
        return QVariant();

    LOG_ITEM item = m_logList.at(index.row());
    switch ((ColumnNames)nRole)
    {
    case ColumnNames::time:
        return  item.Time;
    case ColumnNames::type:
        return item.Type;
    case ColumnNames::text:
        return item.Text;
    case ColumnNames::color:
        return item.Color;
    }
    return "";
}

QHash<int, QByteArray> LogListModel::roleNames() const
{
    return m_columnNames;
}

void LogListModel::addItem(LOG_ITEM &item)
{
    int nRow = rowCount();
    beginInsertRows(QModelIndex(), nRow, nRow);
    m_logList.append(item);
    endInsertRows();
}

void LogListModel::removeItem(int nRow)
{
    beginRemoveRows(QModelIndex(), nRow, nRow);
    m_logList.removeAt(nRow);
    endRemoveRows();
}

void LogListModel::SetLogMsg(const LOG_LEVEL logLevel, const std::string &msg)
{
    if (logLevel > m_nLogLevel)
        return;
    // Make Message
    QTime curTime = QTime::currentTime();
    QString time = curTime.toString("hh:mm:ss");
    QString type;
    switch(logLevel) {
    case LOG_FATAL:
        type = "[FATAL]";
        break;
    case LOG_ERROR:
        type = "[ERROR]";
        break;
    case LOG_WARN:
        type = "[ WARN]";
        break;
    case LOG_INFO:
        type = "[ INFO]";
        break;
    case LOG_DEBUG:
        type = "[DEBUG]";
        break;
    default:
        type = "[ NONE]";
        break;
    }
    QString text = QString::fromStdString(msg);
    text.replace("\r","\\r").replace("\n","\\n");

    // UI Thread로 메시지 전달
    QVector<QString> data = {time, type, text};
    QMetaObject::invokeMethod(this, "processData", Qt::QueuedConnection, Q_ARG(QVector<QString>, data));

    // Console Display
    qDebug() << qPrintable(time) << + "\t" << qPrintable(type) << "\t" << qPrintable(text);
}

void LogListModel::processData(QVector<QString> data)
{
    QColor color = Qt::black;
    if (data[1] == "[FATAL]" || data[1] == "[ERROR]") color = Qt::red;
    LOG_ITEM item(data[0], data[1], data[2], color);
    addItem(item);
    if (rowCount() > 10) {
        removeItem(0);
    }
}
