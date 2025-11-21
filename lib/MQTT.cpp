#include "MQTT.h"

std::vector<uint8_t> mqtt_connect_packet(const std::string& client_id) {
    std::vector<uint8_t> pkt;
    std::string protocol = "MQTT";
    uint8_t proto_len = static_cast<uint8_t>(protocol.size());
    uint8_t proto_level = 4; // MQTT 3.1.1
    uint8_t connect_flags = 0x02; // Clean session
    uint16_t keep_alive = 60;
    uint16_t client_id_len = static_cast<uint16_t>(client_id.size());
    size_t rem_len = 2 + proto_len + 1 + 1 + 2 + 2 + client_id_len;

    pkt.push_back(0x10); // CONNECT
    pkt.push_back(static_cast<uint8_t>(rem_len)); // (128 미만만 지원)

    pkt.push_back(0x00);
    pkt.push_back(proto_len);
    pkt.insert(pkt.end(), protocol.begin(), protocol.end());
    pkt.push_back(proto_level);
    pkt.push_back(connect_flags);
    pkt.push_back(keep_alive >> 8);
    pkt.push_back(keep_alive & 0xFF);

    pkt.push_back(client_id_len >> 8);
    pkt.push_back(client_id_len & 0xFF);
    pkt.insert(pkt.end(), client_id.begin(), client_id.end());

    return pkt;
}

bool mqtt_connect_ack(uint8_t* buf, int len) {
    // MQTT CONNACK 패킷 해석
    if (len < 4 || buf[0] != 0x20 || buf[1] != 0x02) {
        std::cout << "Invalid CONNACK packet." << std::endl;
        return false;
    }
    uint8_t return_code = buf[3];
    if (return_code != 0) {
        std::cout << "Connection refused, return code: " << static_cast<int>(return_code) << std::endl;
        return false;
    }
    std::cout << "Connected to MQTT broker." << std::endl;
    return true;
}

std::vector<uint8_t> mqtt_subscribe_packet(const std::string& topic, uint16_t packet_id) {
    std::vector<uint8_t> pkt;
    uint16_t topic_len = static_cast<uint16_t>(topic.size());
    size_t rem_len = 2 + 2 + topic.size() + 1; // Packet ID(2) + Topic len(2) + topic + QoS(1): 2+2+N+1

    pkt.push_back(0x82); // SUBSCRIBE, QoS 1 (bit1=1)
    pkt.push_back(static_cast<uint8_t>(rem_len)); // (128 미만만 지원)

    // Packet Identifier
    pkt.push_back(packet_id >> 8);
    pkt.push_back(packet_id & 0xFF);

    // Topic filter
    pkt.push_back(topic_len >> 8);
    pkt.push_back(topic_len & 0xFF);
    pkt.insert(pkt.end(), topic.begin(), topic.end());

    // QoS level requested
    pkt.push_back(0x00); // QoS 0

    return pkt;
}

bool mqtt_suback(uint8_t* buf, int len, uint16_t expected_packet_id) {
    // MQTT SUBACK 패킷 해석
    if (len < 5 || buf[0] != 0x90) {
        std::cout << "Invalid SUBACK packet." << std::endl;
        return false;
    }
    uint16_t packet_id = static_cast<uint16_t>((buf[2] << 8) | buf[3]);
    if (packet_id != expected_packet_id) {
        std::cout << "Packet ID mismatch in SUBACK." << std::endl;
        return false;
    }
    uint8_t return_code = buf[4];
    if (return_code == 0x80) {
        std::cout << "Subscription failed." << std::endl;
        return false;
    }
    std::cout << "Subscribed successfully with QoS " << static_cast<int>(return_code) << std::endl;
    return true;
}

void print_publish(const std::vector<uint8_t>& buf, int len) {
    // MQTT PUBLISH 패킷 해석 (QoS 0)
    size_t idx = 0;
    uint8_t header = buf[idx++];
    if ((header & 0xF0) != 0x30) {
        std::cout << "Not a PUBLISH packet." << std::endl;
        return;
    }

    // 남은 길이
    int rem_len = 0;
    if ((buf[idx] & 0x80) != 0x80) {
        rem_len = buf[idx++];
    } else {
        rem_len = (buf[idx++] & 0x7F);
        rem_len += buf[idx++] * 128;
    }

    // 토픽
    size_t topic_len = static_cast<size_t>((buf[idx] << 8) | buf[idx + 1]);
    idx += 2;
    std::string topic((char*)&buf[idx], topic_len);
    idx += topic_len;
    // 페이로드
    std::string payload((char*)&buf[idx], static_cast<size_t>(len) - idx);
    std::cout << "[Received] Topic: " << topic << " | Payload: " << payload << std::endl;
}

std::vector<uint8_t> mqtt_publish_packet(const std::string& topic, const std::string& message) {
    std::vector<uint8_t> pkt;
    uint16_t topic_len = static_cast<uint16_t>(topic.size());
    size_t rem_len = 2 + topic.size() + message.size();

    pkt.push_back(0x31); // PUBLISH, QoS 0

    // Encode remaining length
    if (rem_len < 128) {
        pkt.push_back(static_cast<uint8_t>(rem_len));
    }
    else {
        pkt.push_back((rem_len & 0x7F) | 0x80);
        pkt.push_back((rem_len >> 7) & 0x7F);
    }

    pkt.push_back(topic_len >> 8);
    pkt.push_back(topic_len & 0xFF);
    pkt.insert(pkt.end(), topic.begin(), topic.end());
    pkt.insert(pkt.end(), message.begin(), message.end());

    return pkt;
}

std::vector<uint8_t> mqtt_disconnect_packet() {
    std::vector<uint8_t> packet;
    packet.push_back(0xE0); // DISCONNECT fixed header
    packet.push_back(0x00); // Remaining length
    return packet;
}
