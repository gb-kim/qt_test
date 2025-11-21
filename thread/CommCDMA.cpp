#define WIN32_LEAN_AND_MEAN
#include <QDebug>
#include <QSettings>
#include "CommCDMA.h"
#include "lib/MQTT.h"

CommCDMA::CommCDMA()
{
#ifdef Q_OS_WIN
    // Winsock 시작
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        LogWrite(LOG_LEVEL::LOG_ERROR, "WSAStartup 실패");
    }
#endif

    // Get Config
    QString iniFile = "./SocketTest.ini";
    QSettings settings(iniFile, QSettings::IniFormat);
    m_CdmaIP = settings.value("CDMA/IP", "192.168.0.245").toString().toStdString();
    m_CdmaPort = settings.value("CDMA/PORT", 6003).toInt();
    m_ServerIP = settings.value("SERVER/IP", "106.251.244.178").toString().toStdString();
    m_ServerPort = settings.value("SERVER/PORT", 11883).toInt();
    m_ClientID = settings.value("MQTT/ClientID", "EMSCOM_Field1").toString().toStdString();
    m_SendTopic = settings.value("MQTT/SendTopic", "EMSCOM/ToServer").toString().toStdString();
    m_RecvTopic = settings.value("MQTT/RecvTopic", "EMSCOM/ToField").toString().toStdString();
}

CommCDMA::~CommCDMA()
{
#ifdef Q_OS_WIN
    WSACleanup();
#endif
    QThread::terminate();
    QThread::wait();
    qDebug("destroy CommCDMA thread");
}

int CommCDMA::startThread()
{
    int  ret = 0;
    QThread::start(); // qthread start

    return ret;
}

CommCDMA* CommCDMA::getInstance()
{
    static CommCDMA  obj;
    return &obj;
}

void CommCDMA::run()
{
    qDebug() << "Running CommCDMA thread!";
    std::this_thread::sleep_for(std::chrono::seconds(3));
    if (ExecuteMessageEvent)
        ExecuteMessageEvent("CDMA", "Thread Started.");

    while (!GVAR->GetExitFlag()) {
        try {
            if (!OpenSocket()) {
                LogWrite(LOG_LEVEL::LOG_WARN, "Socket Open Failed: %s:%d", m_CdmaIP.c_str(), m_CdmaPort );
                std::this_thread::sleep_for(std::chrono::seconds(10));
                continue;
            }
            Run_loop();
            CloseSocket();
        } catch (...) {
            LogWrite(LOG_LEVEL::LOG_ERROR, "Run exception");
        }
    }
}

void CommCDMA::LogWrite(LOG_LEVEL logLevel, const char *fmt, ...)
{
    char buffer[1024];

    va_list ap;
    va_start(ap, fmt);
    size_t  bufSize = sizeof(buffer);
    vsnprintf(buffer, bufSize, fmt, ap);
    va_end(ap);

    LogListModel::getInstance()->SetLogMsg(logLevel, buffer);
}

void CommCDMA::Run_loop()
{
    int failCount = 0;
    try {
        if (!InitCDMA()) {
            m_bComm = false;
            return;
        }

        while (!GVAR->GetExitFlag()) {
            if (m_Phone.empty()) {
                std::string readStr = SendRecvStr("AT*MDN\r\n");
                if (!readStr.empty()) {
                    auto n = readStr.find("MDN:");
                    if (n != std::string::npos) {
                        auto sub = readStr.substr(n);
                        size_t colon = sub.find(':');
                        size_t cr = sub.find('\r');
                        if (colon != std::string::npos && cr != std::string::npos) {
                            m_Phone = sub.substr(colon + 1, cr - colon - 1);
                        }
                    }
                }
            } else if (!m_SendData.empty()) {
                SendSocket();
            } else if (smsQueue.size() > 0) {
                std::lock_guard<std::mutex> lock(queueMutex);
                std::string msg = smsQueue.front();
                m_bComm = SendSMS(m_Phone, msg);
                smsQueue.pop();
            } else {
                m_bComm = CheckSMS();
            }
            failCount = m_bComm ? 0 : failCount + 1;
            if (failCount > 10) break;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    } catch (...) {
        return;
    }
    m_bComm = false;
}

void CommCDMA::PushSMS(const std::string& msg)
{
    std::lock_guard<std::mutex> lock(queueMutex);
    smsQueue.push(msg);
    if (smsQueue.size() > 10)
        smsQueue.pop();
}

bool CommCDMA::SendSocket()
{
    std::string msg = m_SendData;
    SendMSocket(m_ServerIP, m_ServerPort, msg);
    m_SendData.clear();
    return true;
}

bool CommCDMA::SendStr(const std::string& sendStr)
{
    LogWrite(LOG_LEVEL::LOG_INFO, "Send: %s", sendStr.c_str());
    if (ExecuteMessageEvent)
        ExecuteMessageEvent("CDMA", "Send: " + sendStr);
    try {
        if (send(m_Socket, sendStr.c_str(), static_cast<int>(sendStr.size()), 0) == SOCKET_ERROR) {
            m_bComm = false;
            return false;
        }
        return true;
    } catch (...) {
        m_bComm = false;
        return false;
    }
}

std::string CommCDMA::RecvStr()
{
    try {
        int recvCount = 0;
        char recvBuf[1024] = { 0 };
        do {
            int inCount = recv(m_Socket, recvBuf + recvCount, static_cast<int>(sizeof(recvBuf)) - recvCount, 0);
            if (inCount <= 0) return "";
            recvCount += inCount;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        } while (isRecv(1));

        std::string rcvStr(recvBuf, static_cast<size_t>(recvCount));
        if (ExecuteMessageEvent)
            ExecuteMessageEvent("CDMA", "Recv: " + rcvStr);
        return rcvStr;
    } catch (...) {
        m_bComm = false;
        return "";
    }
}

std::string CommCDMA::SendRecvStr(const std::string& sendStr)
{
    LogWrite(LOG_LEVEL::LOG_INFO, "Send: %s", sendStr.c_str());
    if (ExecuteMessageEvent)
        ExecuteMessageEvent("CDMA", "Send: " + sendStr);
    try {
        if (send(m_Socket, sendStr.c_str(), static_cast<int>(sendStr.size()), 0) == SOCKET_ERROR) {
            m_bComm = false;
            return "";
        }

        int recvCount = 0;
        char recvBuf[1024] = { 0 };
        do {
            int inCount = recv(m_Socket, recvBuf + recvCount, static_cast<int>(sizeof(recvBuf)) - recvCount, 0);
            if (inCount <= 0) {
                m_bComm = false;
                return "";
            }
            recvCount += inCount;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        } while (isRecv(1) || recvCount <= static_cast<int>(sendStr.size()));

        std::string rcvStr(recvBuf, static_cast<size_t>(recvCount));
        LogWrite(LOG_LEVEL::LOG_INFO, "Recv: %s", rcvStr.c_str());
        if (ExecuteMessageEvent)
            ExecuteMessageEvent("CDMA", "Recv: " + rcvStr);

        // Remove echo
        if (rcvStr.find(sendStr.substr(0, sendStr.size() - 1)) == 0)
            rcvStr = rcvStr.substr(sendStr.size() - 1);

        return rcvStr;
    } catch (...) {
        m_bComm = false;
        return "";
    }
}

bool CommCDMA::InitCDMA()
{
    try {
        std::string readStr;
        readStr = SendRecvStr("at+crm=129\r\n");
        if (!readStr.empty() && readStr.find("OK") != std::string::npos) return true;

        SendStr("\x1D+++\x1B");
        std::this_thread::sleep_for(std::chrono::milliseconds(5000));

        for (int i = 0; i < 10; ++i) {
            readStr = SendRecvStr("AT\r\n");
            if (!readStr.empty() && readStr.find("OK") != std::string::npos) return true;
        }

        SendStr("AT*RESET\r\n");
        std::this_thread::sleep_for(std::chrono::milliseconds(10000));

        for (int i = 0; i < 10; ++i) {
            readStr = SendRecvStr("AT\r\n");
            if (!readStr.empty() && readStr.find("OK") != std::string::npos) return true;
        }

        return false;
    } catch (...) {
        return false;
    }
}

bool CommCDMA::CheckSMS() {
    try {
        std::string readStr = SendRecvStr("AT*SKT*READMT=0\r\n");
        if (readStr.empty()) return false;
        if (readStr.find("ERROR") != std::string::npos) return true;
        if (readStr.find("OK") == std::string::npos) return false;

        size_t n = readStr.find("READMT:");
        if (n == std::string::npos) return true;
        auto sub = readStr.substr(n + 9);
        // You may want to split sub by ',' and '\r'
        // For brevity, this is omitted here

        // Delete SMS
        SendRecvStr("AT*SKT*DELMT=0\r\n");
        return true;
    } catch (...) {
        return false;
    }
}

bool CommCDMA::SendSMS(const std::string& tel, const std::string& msg) {
    try {
        std::string sndMsg = "AT*IB*BCMD=MODEM(0000):MOREQ(";
        sndMsg += tel + ",";
        sndMsg += msg;
        sndMsg += ")\r\n";
        std::string readStr = SendRecvStr(sndMsg);
        if (!readStr.empty() && readStr.find("OK") != std::string::npos) return true;
        return false;
    } catch (...) {
        return false;
    }
}

bool CommCDMA::SendMSocket(const std::string& ip, int port, const std::string& msg) {
    try {
        std::string sndMsg = "AT*MSOCKET=" + ip + "," + std::to_string(port) + ",0,0\r\n";
        std::string readStr = SendRecvStr(sndMsg);
        if (readStr.empty()) return false;
        if (readStr.find("NO CARRIER") != std::string::npos) {
            LogWrite(LOG_LEVEL::LOG_INFO, "Not connected MSOCKET.");
            return false;
        }
        if (readStr.find("CONNECT") == std::string::npos) return false;

        // MQTT 통신
        {
            // 1. CONNECT 패킷 전송
            auto connect_pkt = mqtt_connect_packet(m_ClientID);
            send(m_Socket, reinterpret_cast<const char*>(connect_pkt.data()), static_cast<int>(connect_pkt.size()), 0);

            // 2. CONNACK 수신
            uint8_t connack_buf[4] = { 0 };
            int connack_len = recv(m_Socket, reinterpret_cast<char*>(connack_buf), 4, 0);
            if (!mqtt_connect_ack(connack_buf, connack_len)) {
                goto exit_msocket;
            }

            // 4. SUBSCRIBE 패킷 전송
            auto sub_pkt = mqtt_subscribe_packet(m_RecvTopic, 0x01);
            send(m_Socket, reinterpret_cast<const char*>(sub_pkt.data()), static_cast<int>(sub_pkt.size()), 0);
            LogWrite(LOG_LEVEL::LOG_INFO, "Subscribe sent for topic: %s", m_RecvTopic.c_str());

            // 5. SUBACK 수신
            uint8_t suback_buf[5] = { 0 };
            int suback_len = recv(m_Socket, reinterpret_cast<char*>(suback_buf), 5, 0);
            if (!mqtt_suback(suback_buf, suback_len, 0x01)) {
                goto exit_msocket;
            }
            LogWrite(LOG_LEVEL::LOG_INFO, "Subscribed (SUBACK received)");

            // 6. 메시지 수신 루프 (PUBLISH 패킷만 단순 수신)
            while(isRecv(1)) {
                uint8_t msg_buf[1024] = { 0 };
                int msg_len = recv(m_Socket, reinterpret_cast<char*>(msg_buf), sizeof(msg_buf), 0);
                if (msg_len <= 0) {
                    LogWrite(LOG_LEVEL::LOG_ERROR, "MESSAGE not received");
                    goto exit_msocket;
                }
                print_publish(std::vector<uint8_t>(msg_buf, msg_buf + msg_len), msg_len);
            }

            // 3. PUBLISH 패킷 전송
            auto pub_pkt = mqtt_publish_packet(m_SendTopic, msg);
            send(m_Socket, reinterpret_cast<const char*>(pub_pkt.data()), static_cast<int>(pub_pkt.size()), 0);
            LogWrite(LOG_LEVEL::LOG_INFO, "Published message to topic : ", m_SendTopic.c_str());

            // 7. DISCONNECT 패킷 전송
            auto disconnect_pkt = mqtt_disconnect_packet();
            send(m_Socket, reinterpret_cast<const char*>(disconnect_pkt.data()), static_cast<int>(disconnect_pkt.size()), 0);
            LogWrite(LOG_LEVEL::LOG_INFO, "Disconnect sent.");
        }
        dtSend = std::chrono::system_clock::now();

    exit_msocket:
        if (SendStr("+++\r\n")) {
            RecvStr();
        }
        return true;
    } catch (...) {
        if (SendStr("+++\r\n")) {
            RecvStr();
        }
        LogWrite(LOG_LEVEL::LOG_ERROR, "commCDMA: SendMSocket error");
        return false;
    }
}

bool CommCDMA::OpenSocket()
{
    // 소켓 생성
    m_Socket = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_Socket == INVALID_SOCKET) {
        LogWrite(LOG_LEVEL::LOG_ERROR, "socket create fail");
        return false;
    }

    // 서버 주소 설정
    memset(&m_SocketAddr, 0, sizeof(m_SocketAddr));
    m_SocketAddr.sin_family = AF_INET;
    m_SocketAddr.sin_port = htons(static_cast<u_short>(m_CdmaPort)); // 서버와 동일 포트
    ::inet_pton(AF_INET, m_CdmaIP.c_str(), &m_SocketAddr.sin_addr); // 서버 IP 변경 가능

    // Connect
    if (::connect(m_Socket, reinterpret_cast<struct sockaddr*>(&m_SocketAddr), sizeof(m_SocketAddr)) == SOCKET_ERROR) {
        LogWrite(LOG_LEVEL::LOG_ERROR, "Connect fail");
        closesocket(m_Socket);
        return false;
    }
    LogWrite(LOG_LEVEL::LOG_INFO, "Connected CDMA module!");
    m_Connected = TRUE;

    // 소켓 읽기 셋업
    FD_ZERO(&m_ReadFds);
    FD_SET(m_Socket, &m_ReadFds);

    return true;
}

bool CommCDMA::CloseSocket()
{
    if (m_Connected) {
        closesocket(m_Socket);
        m_Connected = FALSE;
    }
    return true;
}

bool CommCDMA::isRecv(int waitTime)
{
    timeval timeout;
    timeout.tv_sec = waitTime;
    timeout.tv_usec = 0;
    ::select(0, &m_ReadFds, nullptr, nullptr, &timeout);
    return FD_ISSET(m_Socket, &m_ReadFds);
}
