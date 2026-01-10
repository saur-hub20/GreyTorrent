#pragma once
#include "parser.hpp"
#include "sha1.hpp"
#include "utils.hpp"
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
