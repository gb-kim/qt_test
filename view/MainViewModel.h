#pragma once

#include <memory>
#include <iostream>
#include <QObject>
#include <QTimer>
#include "LogListModel.h"

class MainViewModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString statusMsg READ getStatusMsg NOTIFY statusMsgChanged)

public:
    static MainViewModel* getInstance();

protected:
    explicit MainViewModel();
    ~MainViewModel();

public:
    Q_INVOKABLE void selectLogLevel(int currentIndex);

    QString getStatusMsg();

private:
    QTimer *m_pTimer;
    int m_nLogLevel = 3;

signals:
    void statusMsgChanged();

public slots:
    void OnTimerCallbackFunc();
};

