#pragma once
#include "Arduino.h"
#include <map>
#include <memory>

#define FILE_READ "r"
#define FILE_WRITE "w"

// In-memory SD adapter for the real app_profiles.cpp, including failure injection.
struct TestSD;
extern TestSD SD;
class File {
    std::shared_ptr<std::string> data;
    size_t cursor = 0;
    bool writable = false;
public:
    File() = default;
    File(std::shared_ptr<std::string> value, bool write) : data(value), writable(write) {}
    explicit operator bool() const { return bool(data); }
    size_t size() const { return data ? data->size() : 0; }
    int read() { return data && cursor < data->size() ? static_cast<uint8_t>((*data)[cursor++]) : -1; }
    size_t readBytes(char *buffer, size_t size) {
        size_t read = 0;
        while (read < size) { const int c = this->read(); if (c < 0) break; buffer[read++] = c; }
        return read;
    }
    size_t write(uint8_t value) { return write(&value, 1); }
    size_t write(const uint8_t *buffer, size_t size);
    void flush() {}
    void close() { data.reset(); }
};

struct TestSD {
    std::map<std::string, std::shared_ptr<std::string>> files;
    bool failWrites = false, failInstall = false;
    size_t writes = 0;
    File open(const String &path, const char *mode = FILE_READ) {
        const bool write = !strcmp(mode, FILE_WRITE);
        if (write) { if (failWrites) return {}; files[path] = std::make_shared<std::string>(); }
        const auto found = files.find(path);
        return found == files.end() ? File() : File(found->second, write);
    }
    bool exists(const char *path) const { return files.count(path); }
    bool remove(const char *path) { return files.erase(path); }
    bool rename(const char *from, const char *to) {
        if (failInstall && !strcmp(from, "/saber-app.tmp")) return false;
        const auto found = files.find(from);
        if (found == files.end() || files.count(to)) return false;
        files[to] = found->second; files.erase(found); return true;
    }
    void put(const std::string &path, const std::string &value) { files[path] = std::make_shared<std::string>(value); }
    std::string get(const std::string &path) const { const auto it = files.find(path); return it == files.end() ? "" : *it->second; }
};

inline size_t File::write(const uint8_t *buffer, size_t size) {
    if (!data || !writable || SD.failWrites) return 0;
    SD.writes += size; data->append(reinterpret_cast<const char *>(buffer), size); return size;
}

