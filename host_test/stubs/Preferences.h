#pragma once
#include <stdint.h>
#include <map>
#include <string>
// Stub NVS trong bộ nhớ, đủ để test lưu/nạp cài đặt.
class Preferences {
public:
    static std::map<std::string, std::map<std::string, int32_t>> &db() {
        static std::map<std::string, std::map<std::string, int32_t>> d; return d;
    }
    static void resetAll() { db().clear(); }
    bool begin(const char *ns, bool readOnly = false) {
        if (readOnly && db().find(ns) == db().end()) return false;
        ns_ = ns; open_ = true; db()[ns_]; return true;
    }
    void end() { open_ = false; }
    int16_t getShort(const char *k, int16_t def) { auto &m = db()[ns_]; auto it = m.find(k); return it == m.end() ? def : static_cast<int16_t>(it->second); }
    size_t putShort(const char *k, int16_t v) { db()[ns_][k] = v; return 2; }
    uint8_t getUChar(const char *k, uint8_t def) { auto &m = db()[ns_]; auto it = m.find(k); return it == m.end() ? def : static_cast<uint8_t>(it->second); }
    size_t putUChar(const char *k, uint8_t v) { db()[ns_][k] = v; return 1; }
private:
    std::string ns_; bool open_ = false;
};
