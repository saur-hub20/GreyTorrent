#pragma once
#include "packethandler.hpp"
#include "requests.hpp"
#include "torrent.hpp"
#include "trackerclient.hpp"
#include <endian.h>
#include <string>
#include <thread>
#include <vector>
enum PeerMsg {
    CHOKE=0,
    UNCHOKE,
    INTEREST,
    NOT_INTERESTED,
    HAVE,
    BITFIELD,
    REQUEST,
    PIECE,
    CANCEL
};
struct Message {
    PeerMsg pm;
    std::string data;
};
struct Peer {
    PeerInfo pi;
    TCPConnector con;
    std::string id,infoHash;
    bool peer_choked=true;
    bool am_interested=false;
    std::vector<bool> peer_bitfield;
    bool send(Message m) {
        std::string buf;
        int32_t size=htonl(m.data.size()+1);
        buf.append(reinterpret_cast<char*>(&size),4);
        buf.push_back(m.pm);
        buf+=m.data;
        con<<buf;
        return true;
    }
    Peer() {}
    Peer(PeerInfo p,std::string id,std::string infoHash): con(p.ip,p.port),pi(p),id(id),infoHash(infoHash) {}
    bool shakeHands() {
        std::string buf="\x13" "BitTorrent protocol";
        buf+=std::string(8,'\0');
        buf+=infoHash;
        buf+=id;
        con<<buf;
        std::string response;
        response.resize(68);
        con.setTimeout(0);
        con>>response;
        if (response.size()<68) {
            return false;
        }
        std::string receivedHash=response.substr(28,20);
        return receivedHash==infoHash;
    }
    Message recv() {
        std::string s;
        s.resize(4);
        con>>s;
        int32_t size;
        std::memcpy(&size,&s[0],sizeof(int32_t));
        size=be32toh(size);
        s.resize(1);
        con>>s;
        Message m;
        m.pm=(PeerMsg)s[0];
        std::cout<<"size: "+std::to_string(size)<<std::endl;
        s.resize(size-1);
        con>>s;
        m.data=s;
        return m;
    }
    bool requestBlock(int32_t index, int32_t begin, int32_t length) {
        Message msg;
        msg.pm = REQUEST;
        msg.data.resize(12);
        int32_t idx = htonl(index);
        int32_t beg = htonl(begin);
        int32_t len = htonl(length);
        std::memcpy(&msg.data[0], &idx, 4);
        std::memcpy(&msg.data[4], &beg, 4);
        std::memcpy(&msg.data[8], &len, 4);
        return send(msg);
    }
};
class DownloadHandler {
public:
    std::vector<bool> has;
    std::vector<std::thread> wow;
    channel& ch;
    DownloadHandler(Peers& ps,TorrentFile& tf,channel& ch): ch(ch) {
        for (auto& i : ps) {
            wow.push_back(std::thread([&]() {
                startDownload(i,ps,tf,ch);
            }));
        }
    }
    void startDownload(PeerInfo info, Peers& ps, TorrentFile& tf, channel& pieceChannel) {
        Peer p(info, ps.self_id, tf.infoHash);
        if (!p.shakeHands()) return;
        Message interest;
        interest.pm = INTEREST;
        p.send(interest);
        p.am_interested = true;
        while (true) {
            Message msg = p.recv();
            switch (msg.pm) {
                case CHOKE:
                    p.peer_choked = true;
                    break;
                case UNCHOKE:
                    p.peer_choked = false;
                    break;
                case BITFIELD:
                    p.peer_bitfield.resize(tf.hashes.size(), false);
                    for (size_t i = 0; i < msg.data.size(); ++i) {
                        for (int bit = 0; bit < 8; ++bit) {
                            if (msg.data[i] & (1 << (7 - bit))) {
                                if (i * 8 + bit < p.peer_bitfield.size())
                                    p.peer_bitfield[i * 8 + bit] = true;
                            }
                        }
                    }
                    break;
                case PIECE: {
                    if (msg.data.size() < 8) break;
                    int32_t index, begin;
                    std::memcpy(&index, &msg.data[0], 4);
                    std::memcpy(&begin, &msg.data[4], 4);
                    index = be32toh(index);
                    begin = be32toh(begin);
                    std::string block = msg.data.substr(8);
                    Piece completed;
                    completed.piece_no = index;
                    completed.data = block; 
                    pieceChannel.push(completed);
                    break;
                }
                default:
                    break;
            }
            if (!p.peer_choked && p.am_interested) {
                p.requestBlock(0, 0, 16384); 
            }
        }
    }
    ~DownloadHandler() {
        for (auto& i:wow) {
            i.join();
        }
    }
};
