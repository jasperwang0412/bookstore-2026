#pragma once
#include <fstream>
#include <string>

// 定长记录二进制文件
class FlatFile {
    std::fstream file_;
    size_t       rec_size_;

public:
    FlatFile(const std::string& path, size_t rec_size) : rec_size_(rec_size) {
        file_.open(path, std::ios::in | std::ios::out | std::ios::binary);
        if (!file_) {
            std::ofstream out(path, std::ios::binary);
            out.close();
            file_.open(path, std::ios::in | std::ios::out | std::ios::binary);
        }
    }

    long count() {
        file_.clear();
        file_.seekg(0, std::ios::end);
        long bytes = (long)file_.tellg();
        file_.clear();
        return bytes / (long)rec_size_;
    }

    long append(const void* data) {
        file_.clear();
        file_.seekp(0, std::ios::end);
        long idx = (long)file_.tellp() / (long)rec_size_;
        file_.write(reinterpret_cast<const char*>(data), (std::streamsize)rec_size_);
        file_.flush();
        return idx;
    }

    bool readAt(long idx, void* data) {
        file_.clear();
        file_.seekg((long)idx * (long)rec_size_);
        file_.read(reinterpret_cast<char*>(data), (std::streamsize)rec_size_);
        bool ok = (file_.gcount() == (std::streamsize)rec_size_);
        file_.clear();
        return ok;
    }
};