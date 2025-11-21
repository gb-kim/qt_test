#include "MainWindow.h"
#include <iostream>
#include <QDebug>
#include <QtDebug>
#include "GlobalVariable.h"

MainWindow::MainWindow()
{
}

MainWindow::~MainWindow()
{
}

MainWindow* MainWindow::getInstance()
{
    static MainWindow  obj;
    return &obj;
}

bool MainWindow::closeEvent()
{
    static int n = 0;
    qDebug() << "closeEvent()";
    GVAR->SetExitFlag(true);

    n++;
    if (n >= 2) {
        GVAR->SetExitFlag(true);
        return true;
    }
    return false;
}
