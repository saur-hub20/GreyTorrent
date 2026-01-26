#pragma once
#include "torrent.hpp"
#include <filesystem>
#include <mutex>
#include <queue>
#include <thread>
#include <utility>
namespace fs = std::filesystem;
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
public:
    PacketHandler(TorrentFile& tf,channel& ch): ch(ch),tf(tf) {
        int32_t offset=0;
        for (const auto& i:tf.files) {
            idf.push_back({offset,i});
            offset+=i.length;
        }
    }
    void write_peice() {
        if (ch.empty()) return;
        Piece p = ch.front();
        ch.pop();
        int64_t global_write_offset = static_cast<int64_t>(p.piece_no) * tf.piece_length;
        int64_t data_ptr = 0;
        int64_t remaining_data = p.data.length();
        for (const auto& [file_start,file_info] : idf) {
            int64_t file_end = file_start + file_info.length;
            if (global_write_offset < file_end && (global_write_offset + remaining_data) > file_start) {
                int64_t write_start_in_file = std::max((int64_t)0,global_write_offset - file_start);
                int64_t space_in_file = file_info.length - write_start_in_file;
                int64_t bytes_to_write = std::min(remaining_data,space_in_file);
                write_to_disk(file_info.name,write_start_in_file,p.data.substr(data_ptr,bytes_to_write));
                data_ptr += bytes_to_write;
                remaining_data -= bytes_to_write;
                global_write_offset += bytes_to_write;
            }

            if (remaining_data <= 0) break;
        }
    }
    std::string read_piece(int32_t piece_no) {
        std::string piece_data;
        int64_t global_read_offset = static_cast<int64_t>(piece_no) * tf.piece_length;
        
        int64_t total_torrent_size = idf.back().first + idf.back().second.length;
        int64_t remaining_to_read = std::min((int64_t)tf.piece_length,total_torrent_size - global_read_offset);

        for (const auto& [file_start,file_info] : idf) {
            int64_t file_end = file_start + file_info.length;

            if (global_read_offset < file_end && (global_read_offset + remaining_to_read) > file_start) {
                int64_t read_start_in_file = std::max((int64_t)0,global_read_offset - file_start);
                int64_t bytes_available = file_info.length - read_start_in_file;
                int64_t bytes_to_read = std::min(remaining_to_read,bytes_available);

                piece_data += read_from_disk(file_info.name,read_start_in_file,bytes_to_read);

                remaining_to_read -= bytes_to_read;
                global_read_offset += bytes_to_read;
            }

            if (remaining_to_read <= 0) break;
        }
        return piece_data;
    }
private:
    std::string read_from_disk(const std::string& rel_path,int64_t file_offset,int64_t length) {
        fs::path full_path = fs::path("downloads")/rel_path;
        
        if (!fs::exists(full_path)) {
            return std::string(length,'\0');
        }

        std::ifstream in(full_path,std::ios::binary);
        if (!in.is_open()) return std::string(length,'\0');

        in.seekg(file_offset);
        std::string buffer(length,'\0');
        in.read(&buffer[0],length);
        
        return buffer;
    }
    void write_to_disk(const std::string& rel_path,int64_t file_offset,const std::string& buffer) {
        fs::path full_path = fs::path("downloads")/rel_path;
        if (full_path.has_parent_path()) {
            fs::create_directories(full_path.parent_path());
        }
        std::fstream out(full_path,std::ios::binary|std::ios::in|std::ios::out);
        if (!out.is_open()) {
            out.clear();
            out.open(full_path,std::ios::binary|std::ios::out);
        }
        out.seekp(file_offset);
        out.write(buffer.data(),buffer.size());
        out.close();
    }
};
inline void handlePackets(TorrentFile& tf,channel& ch) {
    using namespace std::chrono_literals;
    PacketHandler ph(tf,ch);
    while (true) {
        ph.write_peice();
        std::this_thread::sleep_for(100ms);
    }
}
