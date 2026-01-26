#pragma once
#include "torrent.hpp"
#include "requests.hpp"
#include "utils.hpp"
#include <iostream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <random>
inline char getRandomAlphaNum() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<> dist(0,62);
    int x=dist(gen);
    if (x<10) {
        return x+'0';
    }
    x-=10;
    if (x<26) {
        return x+'a';
    }
    x-=26;
    return x+'A';
}

inline int same_rand(int seed=0) {
    srand(seed);
    return rand();
}
inline std::string randomFmtString(std::string str) {
    std::string out;
    for (auto i:str) {
        if (i!='*') out+=i;
        else {
            out+=getRandomAlphaNum();
        }
    }
    return out;
}
    
struct PeerInfo {
    std::string ip;
    uint16_t port;
};
inline std::ostream& operator<<(std::ostream& out,const PeerInfo& pe) {
    out<<"{ ip: "<<pe.ip<<", port: "<<pe.port<<"}";
    return out;
}
class Peers : public std::vector<PeerInfo> {
public:
    std::string self_id="-TR2940-01w79fdf8k3i";
    Peers(const TorrentFile& tf): std::vector<PeerInfo>(), m_tf(tf) {
        for (auto i:tf.announce) {
            for (auto j:i) {
                try {
                    getPeers(j);
                    return;
                } catch (std::runtime_error) {
                    continue;  
                }
            }
        }
        std::cout<<"none worked."<<std::endl;
    }
private:
    static constexpr uint64_t PROTOCOL_ID=0x41727101980;
    static constexpr uint32_t ACTION_CONNECT=0;
    static constexpr uint32_t ACTION_ANNOUNCE=1;
    const TorrentFile& m_tf;
    void getPeers(const std::string& trackerUrl) {
        url u=getURL(trackerUrl);
        assert(u.protocol=="udp");
        UDPConnector conn(u);
        uint64_t connectionId=performHandshake(conn);
        assert(connectionId!=0);
        announce(conn,connectionId);
    }
    uint64_t performHandshake(const UDPConnector& conn) {
        uint32_t transactionId=static_cast<uint32_t>(same_rand());
        std::string packet;
        uint64_t p_id=htobe64(PROTOCOL_ID);
        uint32_t act=htonl(ACTION_CONNECT);
        uint32_t trans=htonl(transactionId);
        packet.append(reinterpret_cast<char*>(&p_id),8);
        packet.append(reinterpret_cast<char*>(&act),4);
        packet.append(reinterpret_cast<char*>(&trans),4);
        conn<<packet;
        std::string response;
        response.resize(16);
        conn>>response;
        if (response.size()<16) return 0;
        std::cout<<"connection id: "<<to_hex(response)<<std::endl;
        uint64_t connection_id;
        std::memcpy(&connection_id,&response[8],8);
        return connection_id;
    }
    void announce(UDPConnector& conn,uint64_t connId) {
        uint32_t transactionId=htonl(static_cast<uint32_t>(same_rand()));
        std::string packet;
        packet.append(reinterpret_cast<char*>(&connId),8);
        uint32_t action=htonl(ACTION_ANNOUNCE);
        packet.append(reinterpret_cast<char*>(&action),4);
        packet.append(reinterpret_cast<char*>(&transactionId),4);
        std::cout<<"packet size: "<<packet.size()<<std::endl;
        packet+=m_tf.infoHash;
        packet+=self_id;
        std::cout<<"packet size: "<<packet.size()<<std::endl;
        uint64_t downloaded=htobe64(0);
        uint64_t left=htobe64(m_tf.files[0].length);
        uint64_t uploaded=htobe64(0);
        packet.append(reinterpret_cast<char*>(&downloaded),8);
        packet.append(reinterpret_cast<char*>(&left),8);
        packet.append(reinterpret_cast<char*>(&uploaded),8);
        std::cout<<"packet size: "<<packet.size()<<std::endl;
        uint32_t event=htonl(0);
        uint32_t ip_addr=htonl(0);
        uint32_t key=htonl(same_rand(10));
        uint32_t num_want=htonl(-1);
        uint16_t port=htons(6881);
        packet.append(reinterpret_cast<char*>(&event),4);
        packet.append(reinterpret_cast<char*>(&ip_addr),4);
        packet.append(reinterpret_cast<char*>(&key),4);
        packet.append(reinterpret_cast<char*>(&num_want),4);
        packet.append(reinterpret_cast<char*>(&port),2);
        std::cout<<"packet size: "<<packet.size()<<std::endl;
        int i=15;
        int j=0;
        std::string response;
        do {
            conn<<packet;
            response.resize(8192);
            conn.setTimeout(i);
            conn.receiveData(response);
            j++;
            i*=2;
        } while (j<8&&response.size()==0);
        parsePeers(response);
    }
    void parsePeers(const std::string& data) {
        if (data.size()<20) return;
        std::cout<<"Raw Response: "<<to_hex(data)<<std::endl;
        for (size_t i=20;i+6<=data.size();i+=6) {
            in_addr addr;
            std::memcpy(&addr,&data[i],4);
            uint16_t port;
            std::memcpy(&port,&data[i+4],2);
            push_back({inet_ntoa(addr),ntohs(port)});
        }
        std::cout<<"found "<<size()<<" peers."<<std::endl;
    }
};
