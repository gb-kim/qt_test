#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDebug>
#include <QtDebug>
#include <QDateTime>
#include <iostream>
#include "thread/CommCDMA.h"
#include "view/MainViewModel.h"
#include "view/MainWindow.h"
#include "GlobalVariable.h"
#include "IFaceSingleton.h"

void SetLogLevel(int logLevel);
void customMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg);

static void init_qml_context(QQmlContext *ctx)
{
    // setting
    ctx->setContextProperty("mainWindow", MainWindow::getInstance());
    ctx->setContextProperty("mainViewModel", MainViewModel::getInstance());
    ctx->setContextProperty("logListModel", LogListModel::getInstance());

    return;
}

static int dw_start_threads()
{
    qDebug() << "start threads!";
    IFaceSingleton::getInstance<CommCDMA>()->startThread();

    return 0;
}

int main(int argc, char *argv[])
{
    //qInstallMessageHandler(customMessageOutput); // Install your custom handler

    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));

    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QQmlContext *pRootCtx = engine.rootContext();

    // set context property
    init_qml_context(pRootCtx);

    const QUrl url(QStringLiteral("qrc:/qml/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);
    engine.load(url);

    // Create Threads
    dw_start_threads();

    return app.exec();
}

static int g_logLevel = 3;
void SetLogLevel(int logLevel)
{
    g_logLevel = logLevel;
}

void customMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QByteArray localMsg = msg.toLocal8Bit();
    QString formattedMsg;
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QString dateTimeString = currentDateTime.toString("yyyy-MM-dd hh:mm:ss.zzz");

    bool isLogging = true;
    switch (type) {
    case QtDebugMsg:
        formattedMsg = QString("[%1] [DEBUG] %2 (%3:%4, %5)").arg(dateTimeString, localMsg.constData(), context.file, QString::number(context.line), context.function);
        isLogging = g_logLevel >= 4;
        break;
    case QtInfoMsg:
        formattedMsg = QString("[%1] [ INFO] %2 (%3:%4, %5)").arg(dateTimeString, localMsg.constData(), context.file, QString::number(context.line), context.function);
        isLogging = g_logLevel >= 3;
        break;
    case QtWarningMsg:
        formattedMsg = QString("[%1] [ WARN] %2 (%3:%4, %5)").arg(dateTimeString, localMsg.constData(), context.file, QString::number(context.line), context.function);
        isLogging = g_logLevel >= 2;
        break;
    case QtCriticalMsg:
        formattedMsg = QString("[%1] [ERROR] %2 (%3:%4, %5)").arg(dateTimeString, localMsg.constData(), context.file, QString::number(context.line), context.function);
        isLogging = g_logLevel >= 1;
        break;
    case QtFatalMsg:
        formattedMsg = QString("[%1] [FATAL] %2 (%3:%4, %5)").arg(dateTimeString, localMsg.constData(), context.file, QString::number(context.line), context.function);
        abort(); // Deliberately core dump on fatal errors
    }
    if (g_logLevel == false) return;

    // Define the log file path
    QString logFilePath = QCoreApplication::applicationDirPath() + "/application.log";

    QFile outFile(logFilePath);
    // Open in Append mode, creating the file if it doesn't exist
    if (outFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        QTextStream textStream(&outFile);
        textStream << formattedMsg << endl;
        outFile.close();
    }
}
