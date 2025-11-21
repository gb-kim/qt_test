#pragma once

#include <QObject>
#include <QCloseEvent>

class MainWindow : public QObject
{
    Q_OBJECT

protected:
    MainWindow();
    ~MainWindow();

public:
    static MainWindow* getInstance();

public:
    Q_INVOKABLE bool closeEvent();

signals:

public slots:
};

