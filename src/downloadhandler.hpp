#pragma once
#include "requests.hpp"
#include "torrent.hpp"
#include "trackerclient.hpp"
#include "utils.hpp"
#include <bitset>
#include <endian.h>
#include <iostream>
#include <mutex>
#include <ostream>
#include <string>
#include <thread>
#include <vector>
//    0 - choke
//    1 - unchoke
//    2 - interested
//    3 - not interested
//    4 - have
//    5 - bitfield
//    6 - request
//    7 - piece
//    8 - cancel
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
    std::vector<bool> has;
    TCPConnector con;
    std::string id,infoHash;
    bool choked=1;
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
        con>>std::pair<std::string&,int32_t>{response,0};
        if (response.size()<68) {
            return false;
        }
        std::string receivedHash=response.substr(28,20);
        return receivedHash==infoHash;
    }
    bool send(Message m) {
        std::string buf;
        int32_t size=htonl(m.data.size()+1);
        buf.append(reinterpret_cast<char*>(size),4);
        buf.push_back(m.pm);
        buf+=m.data;
        con<<buf;
        return true;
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
        s.resize(size-1);
        con>>s;
        m.data=s;
        return m;
    }
};
class DownloadHandler {
public:
    std::vector<Peer> peerlist;
    std::mutex peer_m;
    std::vector<std::thread> wow;
    DownloadHandler(Peers& ps,TorrentFile& tf) {
        for (auto& i : ps) {
            wow.push_back(std::thread([this, i, &ps, &tf]() {
                Peer p(i, ps.self_id, tf.infoHash);
                if (p.shakeHands()) {
                    std::lock_guard<std::mutex> lock(peer_m);
                    std::cout<<"handshake successful!"<<std::endl;
                    peerlist.push_back(std::move(p));
                }
            }));
        }
        std::cout<<"connected to "<<peerlist.size()<<" peers."<<std::endl;
    }
    ~DownloadHandler() {
        for (auto& i:wow) {
            i.join();
        }
    }
};
