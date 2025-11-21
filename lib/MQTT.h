#pragma once

#include <iostream>
#include <vector>
#include <string>

std::vector<uint8_t> mqtt_connect_packet(const std::string& client_id);
bool mqtt_connect_ack(uint8_t* buf, int len);
std::vector<uint8_t> mqtt_subscribe_packet(const std::string& topic, uint16_t packet_id = 1);
bool mqtt_suback(uint8_t* buf, int len, uint16_t expected_packet_id);
void print_publish(const std::vector<uint8_t>& buf, int len);
std::vector<uint8_t> mqtt_publish_packet(const std::string& topic, const std::string& message);
std::vector<uint8_t> mqtt_disconnect_packet();