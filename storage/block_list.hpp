#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <functional>
#include <optional>
#include "common/constants.hpp"

namespace bl_detail {
    template <typename T>
    void writeVal(std::ostream& os, const T& v) {
        os.write(reinterpret_cast<const char*>(&v), sizeof(T));
    }

    inline void writeVal(std::ostream& os, const std::string& v) {
        size_t len = v.size();
        os.write(reinterpret_cast<const char*>(&len), sizeof(len));
        os.write(v.data(), (std::streamsize)len);
    }

    template <typename T>
    void readVal(std::istream& is, T& v) {
        is.read(reinterpret_cast<char*>(&v), sizeof(T));
    }

    inline void readVal(std::istream& is, std::string& v) {
        size_t len = 0;
        is.read(reinterpret_cast<char*>(&len), sizeof(len));
        v.resize(len);
        if (len) is.read(&v[0], (std::streamsize)len);
    }
}

template <typename K, typename V>
struct Block {
    K keys[cfg::BLOCK_CAPACITY];
    V vals[cfg::BLOCK_CAPACITY];
    int cnt  = 0;
    int prev = -1;
    int next = -1;
};

template <typename K, typename V>
class BlockList {
    std::vector<Block<K, V>> blocks_;
    int head_ = -1;
    std::vector<int> free_ids_;

    int allocBlock() {
        if (!free_ids_.empty()) {
            int id = free_ids_.back();
            free_ids_.pop_back();
            blocks_[id] = Block<K, V>();
            return id;
        }
        blocks_.emplace_back();
        return (int)blocks_.size() - 1;
    }

    void freeBlock(int id) {
        blocks_[id] = Block<K, V>();
        free_ids_.push_back(id);
    }

    int findBlock(const K& key) const {
        int p = head_;
        while (p != -1) {
            const auto& b = blocks_[p];
            if (b.cnt == 0) {
                p = b.next;
                continue;
            }
            if (b.keys[0] > key) return p;
            if (key <= b.keys[b.cnt - 1]) return p;
            p = b.next;
        }
        return -1;
    }

    int logicalLast() const {
        if (head_ == -1) return -1;
        int p = head_;
        while (blocks_[p].next != -1) p = blocks_[p].next;
        return p;
    }

    void splitBlock(int p) {
        int np = allocBlock();
        int mid = blocks_[p].cnt / 2;
        blocks_[np].cnt = blocks_[p].cnt - mid;
        for (int i = mid; i < blocks_[p].cnt; ++i) {
            blocks_[np].keys[i - mid] = blocks_[p].keys[i];
            blocks_[np].vals[i - mid] = blocks_[p].vals[i];
        }
        blocks_[p].cnt = mid;

        blocks_[np].prev = p;
        blocks_[np].next = blocks_[p].next;
        if (blocks_[p].next != -1) blocks_[blocks_[p].next].prev = np;
        blocks_[p].next = np;
    }

public:
    void insert(const K& key, const V& val) {
        if (head_ == -1) {
            head_ = allocBlock();
        }
        int p = findBlock(key);
        if (p == -1) p = logicalLast();

        auto& b = blocks_[p];
        int pos = 0;
        while (pos < b.cnt && b.keys[pos] < key) ++pos;

        if (pos < b.cnt && b.keys[pos] == key) {
            b.vals[pos] = val;
            return;
        }

        for (int i = b.cnt; i > pos; --i) {
            b.keys[i] = b.keys[i - 1];
            b.vals[i] = b.vals[i - 1];
        }
        b.keys[pos] = key;
        b.vals[pos] = val;
        ++b.cnt;

        if (b.cnt >= cfg::BLOCK_CAPACITY) {
            splitBlock(p);
        }
    }

    void erase(const K& key) {
        int p = findBlock(key);
        if (p == -1) return;
        auto& b = blocks_[p];

        int pos = 0;
        while (pos < b.cnt && b.keys[pos] < key) ++pos;
        if (pos >= b.cnt || b.keys[pos] != key) return;

        for (int i = pos; i < b.cnt - 1; ++i) {
            b.keys[i] = b.keys[i + 1];
            b.vals[i] = b.vals[i + 1];
        }
        --b.cnt;

        if (b.cnt == 0) {
            int prev = b.prev;
            int next = b.next;
            if (prev == -1) head_ = next;
            else blocks_[prev].next = next;
            if (next != -1) blocks_[next].prev = prev;
            freeBlock(p);
        }
    }

    std::optional<V> find(const K& key) const {
        int p = findBlock(key);
        if (p == -1) return std::nullopt;
        const auto& b = blocks_[p];
        for (int i = 0; i < b.cnt; ++i) {
            if (b.keys[i] == key) return b.vals[i];
        }
        return std::nullopt;
    }

    void traverse(const std::function<void(const K&, const V&)>& fn) const {
        int p = head_;
        while (p != -1) {
            const auto& b = blocks_[p];
            for (int i = 0; i < b.cnt; ++i) fn(b.keys[i], b.vals[i]);
            p = b.next;
        }
    }

    void save(const std::string& path) const {
        std::ofstream os(path, std::ios::binary);
        if (!os) return;
        os.write(reinterpret_cast<const char*>(&head_), sizeof(head_));
        int n = (int)blocks_.size();
        os.write(reinterpret_cast<const char*>(&n), sizeof(n));
        for (const auto& b : blocks_) {
            os.write(reinterpret_cast<const char*>(&b.cnt), sizeof(int));
            os.write(reinterpret_cast<const char*>(&b.prev), sizeof(int));
            os.write(reinterpret_cast<const char*>(&b.next), sizeof(int));
            for (int j = 0; j < b.cnt; ++j) {
                bl_detail::writeVal(os, b.keys[j]);
                bl_detail::writeVal(os, b.vals[j]);
            }
        }
    }

    void load(const std::string& path) {
        std::ifstream is(path, std::ios::binary);
        if (!is) return;
        is.read(reinterpret_cast<char*>(&head_), sizeof(head_));
        int n = 0;
        is.read(reinterpret_cast<char*>(&n), sizeof(n));
        if (!is || n < 0) return;

        blocks_.assign(n, Block<K, V>());
        free_ids_.clear();
        for (int i = 0; i < n; ++i) {
            is.read(reinterpret_cast<char*>(&blocks_[i].cnt), sizeof(int));
            is.read(reinterpret_cast<char*>(&blocks_[i].prev), sizeof(int));
            is.read(reinterpret_cast<char*>(&blocks_[i].next), sizeof(int));
            for (int j = 0; j < blocks_[i].cnt; ++j) {
                bl_detail::readVal(is, blocks_[i].keys[j]);
                bl_detail::readVal(is, blocks_[i].vals[j]);
            }
            if (blocks_[i].cnt == 0) free_ids_.push_back(i);
        }
    }
};