#pragma once

#include <mutex>
#include <queue>
#include <QAbstractListModel>
#include <QModelIndex>
#include <QVariant>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QColor>

enum LOG_LEVEL
{
    LOG_FATAL,
    LOG_ERROR,
    LOG_WARN,
    LOG_INFO,
    LOG_DEBUG,
    LOG_ALL,
};

struct LOG_ITEM
{
    QString Time;
    QString Type;
    QString Text;
    QColor Color;

    LOG_ITEM(const QString& time, const QString& type, const QString& text, const QColor color)
    {
        Time = time;
        Type = type;
        Text = text;
        Color = color;
    }
};

class LogListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    static LogListModel* getInstance();

public:
    explicit LogListModel();
    virtual ~LogListModel() override;

    enum class ColumnNames {
        time = Qt::UserRole,
        type,
        text,
        color
    };

    virtual int rowCount(const QModelIndex & = QModelIndex()) const override;
    //bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    virtual QVariant data(const QModelIndex &index, int nRole) const override;
    void addItem(LOG_ITEM &item);
    void removeItem(int nRow);

public:
    void SetLogMsg(const LOG_LEVEL logLevel, const std::string &msg);
    void SetLogLevel(int level) { m_nLogLevel = level; }
    int GetLogLevel() { return m_nLogLevel; }

protected:
    virtual QHash<int, QByteArray> roleNames() const override;    
    QHash<int, QByteArray> m_columnNames;

protected:
    QList<LOG_ITEM> m_logList;
    int m_nLogLevel = 3;

public slots:
    Q_INVOKABLE void processData(QVector<QString> data); // 슬롯 선언
};
