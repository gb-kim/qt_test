#include <iostream>
#include <QDebug>
#include <QTime>
#include <QColor>
#include <QAbstractListModel>
#include <QQmlApplicationEngine>
#include "MainViewModel.h"
#include "GlobalVariable.h"

MainViewModel::MainViewModel()
{
    // Set Timer
    m_pTimer = new QTimer(this);
    connect(m_pTimer, SIGNAL(timeout()), this, SLOT(OnTimerCallbackFunc()));
    //m_pTimer->start(500);
}

MainViewModel::~MainViewModel()
{
    delete m_pTimer;
}

MainViewModel* MainViewModel::getInstance()
{
    static MainViewModel  obj;
    return &obj;
}

void MainViewModel::OnTimerCallbackFunc()
{
}

void MainViewModel::selectLogLevel(int currentIndex)
{
    m_nLogLevel = currentIndex;
    LogListModel::getInstance()->SetLogLevel(currentIndex);
    // ui에 statusMsg가 변경 되었다는것을 알려 줘야, ui가 업데이트 된다.
    emit statusMsgChanged();
}

QString MainViewModel::getStatusMsg()
{
    QString retStr = QString("Index No%1 is selected!").arg(m_nLogLevel);

    return retStr;
}
