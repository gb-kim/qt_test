#pragma once
#include <string>
#include <queue>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <iostream>
#include <chrono>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <QThread>
#include "GlobalVariable.h"
#include "view/LogListModel.h"

class CommCDMA : public QThread
{
private:
    std::queue<std::string> smsQueue;
    std::mutex queueMutex;

    std::atomic<bool> m_bComm{ false };
	std::string m_SendData;

    // Socket
    SOCKET m_Socket = INVALID_SOCKET;
    struct sockaddr_in m_SocketAddr;
    fd_set m_ReadFds;

    // Config
    std::string m_CdmaIP;
    int m_CdmaPort;
    std::string m_ServerIP;
    int m_ServerPort;
    std::string m_Phone;

    void Run_loop();
    bool SendSocket();
    bool SendStr(const std::string& sendStr);
    std::string RecvStr();
    std::string SendRecvStr(const std::string& sendStr);
    bool InitCDMA();
    bool OpenSocket();
    bool CloseSocket();
    bool isRecv(int waitTime = 0);
    void LogWrite(LOG_LEVEL logLevel, const char *fmt, ...);

public:
    int startThread();
    static CommCDMA* getInstance();
private:
    void run() override; // qt worker thread func

public:
    bool m_Connected = false;
    std::chrono::system_clock::time_point dtSend;

    // MQTT
    std::string m_ClientID;
    std::string m_SendTopic;
    std::string m_RecvTopic;

    // Event Handlers
    std::function<void(const std::string&, const std::string&)> ExecuteMessageEvent;

    CommCDMA();
    ~CommCDMA() override;

    std::string GetAddress() {
        return m_CdmaIP + ":" + std::to_string(m_CdmaPort);
    }
    std::string GetServerAddress() {
        return m_ServerIP + ":" + std::to_string(m_ServerPort);
    }
    void PushSMS(const std::string& msg);
    bool CheckSMS();
    bool SendSMS(const std::string& tel, const std::string& msg);
    bool SendMSocket(const std::string& ip, int port, const std::string& msg);
	void SetSendData(const std::string& data) { m_SendData = data; }

signals:

};
