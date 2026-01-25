#pragma once
#include "torrent.hpp"
#include <mutex>
#include <queue>
#include <utility>
struct Piece {
    int32_t piece_no;
    std::string data;
};
class channel {
    std::queue<Piece> data;
    std::mutex m_data;
public:
    void push(const Piece& d) {
        std::scoped_lock<std::mutex> lg(m_data);
        data.push(d);
    }
    bool empty() {
        std::scoped_lock<std::mutex> lg(m_data);
        return data.empty();
    }
    void pop() {
        std::scoped_lock<std::mutex> lg(m_data);
        data.pop();
    }
    Piece front() {
        std::scoped_lock<std::mutex> lg(m_data);
        return data.front();
    }
};
class PacketHandler {
    const TorrentFile& tf;
    channel& ch;
    std::vector<std::pair<int32_t,File>> idf;
    PacketHandler(TorrentFile& tf,channel& ch): ch(ch), tf(tf) {
        int32_t offset=0;
        for (const auto& i:tf.files) {
            idf.push_back({offset,i});
            offset+=i.length;
        }
    }
    void handle() {
        if (ch.empty()) return;
        Piece p=ch.front();
        int64_t offset=p.piece_no*p.data.length();
        File f;
        int64_t off;

        // TO DO
    }        
};
