#pragma once
#include "parser.hpp"
#include "sha1.hpp"
#include <cassert>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <ios>
#include <ostream>
#include <string>
#include <vector>
inline char hex_char(uint8_t c) {
    c &= 0xf;
    return "0123456789abcdef"[c];
}
inline uint8_t byte_from_hex(char c) {
    if (c>='0'&&c<='9') return c-'0';
    if (c>='a'&&c<='f') return c-'a'+10;
    if (c>='A'&&c<='F') return c-'A'+10;
    assert(0);
}
inline std::string to_hex(const std::string& byte_str) {
    std::string out;
    out.reserve(byte_str.size()*2);
    for (uint8_t c:byte_str) {
        out += hex_char(c>>4);
        out += hex_char(c);
    }
    return out;
}
inline std::string hex_to_bytes(const std::string& hex_str) {
    if (hex_str.size()%2!=0) return ""; 
    std::string out;
    out.reserve(hex_str.size()/2);
    for (size_t i=0;i<hex_str.size();i+=2) {
        uint8_t high=byte_from_hex(hex_str[i]);
        uint8_t low=byte_from_hex(hex_str[i+1]);
        out+=static_cast<char>((high<<4)|low);
    }
    return out;
}
struct File {
    std::string name;
    size_t length;
};
class TorrentFile {
public:
    std::vector<std::string> hashes;
    std::vector<File> files;
    std::vector<std::vector<std::string>> announce;
    size_t piece_length;
    size_t pieces;
    std::string name;
    std::string infoHash;
    TorrentFile(std::istream& file) {
        TorrentObject to;
        file>>to;
        if (to.dict().count("announce-list")==1) {
            for (auto&& i:to["announce-list"].list()) {
                announce.push_back({});
                for (auto&& j:i.list()) {
                    announce.back().push_back(j);
                }
            }
        } else {
            announce.push_back({to["announce"]});
        }
        const std::string& hash_str=to["info"]["pieces"];
        for (size_t i=0;i<hash_str.size();i+=20) {
            hashes.push_back(hash_str.substr(i,20));
        }
        SHA1 sh;
        sh.update(to["info"].get_bencode());
        infoHash=hex_to_bytes(sh.final());
        piece_length=to["info"]["piece length"];
        if (to["info"].dict().count("length")) {
            files.push_back({to["info"]["name"],to["info"]["length"]});
        } else {
            for (auto&& i:to["info"]["files"].list()) {
                std::string path;
                for (auto&& j:i["path"].list()) {
                    path+=static_cast<std::string>(j)+'/';
                }
                path.pop_back();
                files.push_back({path,i["length"]});
            }
        }
        name=static_cast<std::string>(to["info"]["name"]);
    }
};
inline std::string toHex(const std::string& input) {
    std::ostringstream oss;
    oss<<std::hex<<std::setfill('0');
    for (uint8_t c:input) {
        oss<<std::setw(2)<<(int)c;
    }
    return oss.str();
}
inline std::ostream& operator<<(std::ostream& out, const TorrentFile& tf) {
    out<<"Torrent Name: "<<tf.name<<"\n";
    out<<"Piece Length: "<<tf.piece_length<<" bytes\n";
    out<<"Total Pieces: "<<tf.hashes.size()<<"\n";
    out<<"\nTrackers (Announce List):\n";
    for (size_t i=0;i<tf.announce.size();i++) {
        out<<"  Tier "<<i<<": ";
        for (const auto& url:tf.announce[i]) {
            out<<url<<", ";
        }
        out<<"\n";
    }
    out<<"Info Hash:    "<<toHex(tf.infoHash)<<"\n";
    out<<"\nFiles:\n";
    for (const auto& file:tf.files) {
        out<<"  - "<<std::setw(10)<<file.length<<" bytes | ";
        out<<file.name;
        out<<"\n";
    }

    return out;
}
