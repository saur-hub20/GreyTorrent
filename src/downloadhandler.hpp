#pragma once
#include "requests.hpp"
#include "torrent.hpp"
#include "trackerclient.hpp"
#include <iostream>
#include <ostream>
#include <string>
#include <vector>
struct Peer {
    PeerInfo pi;
    TCPConnector con;
    std::string id,infoHash;
    Peer() {}
    Peer(PeerInfo p,std::string id,std::string infoHash): con(p.ip,p.port),pi(p),id(id),infoHash(infoHash) {}
    bool shakeHands() {
        std::string buf;
        buf+=(char)19;
        buf+="BitTorrent Protocol";
        buf+="\0\0\0\0\0\0\0\0";
        buf+=infoHash;
        buf+=id;
        con<<buf;
        std::string response;
        response.resize(68);
        con>>response;
        if (response.size()<68) {
            std::cout<<"sadly got: \""<<response<<"\""<<std::endl;
            return false;
        } else {
            std::cout<<"atleast for something, "<<response<<std::endl;
        }
            
        std::string receivedHash=response.substr(28,20);
        return receivedHash==infoHash;
    }
};
class DownloadHandler {
public:
    std::vector<Peer> peerlist;
    DownloadHandler(Peers& ps,TorrentFile& tf) {
        std::cout<<"finding peers..."<<std::endl;
        for (auto& i:ps) {
            try {
                std::cout<<"trying: "<<i.ip<<':'<<i.port<<std::endl;
                Peer p(i,ps.self_id,tf.infoHash);
                if (p.shakeHands()) {
                    peerlist.push_back(p);
                }
            } catch (std::runtime_error) {
            }
        }
        std::cout<<"connected to "<<peerlist.size()<<" peers."<<std::endl;
    }
};
