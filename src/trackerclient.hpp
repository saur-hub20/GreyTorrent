#pragma once
#include "torrent.hpp"
#include "requests.hpp"

struct PeerInfo {
    std::string ip;
    uint16_t port;
};
inline std::ostream& operator<<(std::ostream& out,const PeerInfo& pe) {
    out<<"ip: "<<pe.ip<<", port: "<<pe.port<<std::endl;
    return out;
}
class TrackerClient {
public:
    static constexpr uint64_t PROTOCOL_ID=0x41727101980;
    static constexpr uint32_t ACTION_CONNECT=0;
    static constexpr uint32_t ACTION_ANNOUNCE=1;
    TrackerClient(const TorrentFile& tf) : m_tf(tf) {}
    std::vector<PeerInfo> fetchPeers(const std::string& trackerUrl) {
        url u=getURL(trackerUrl);
        if (u.protocol!="udp") return {};
        UDPConnector conn(u);
        uint64_t connectionId=performHandshake(conn);
        if (connectionId==0) return {};
        return announce(conn,connectionId);
    }

private:
    const TorrentFile& m_tf;

    uint64_t performHandshake(const UDPConnector& conn) {
        uint32_t transactionId=static_cast<uint32_t>(rand());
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
        uint64_t connection_id;
        std::memcpy(&connection_id,&response[8],8);
        return connection_id;
    }
    std::vector<PeerInfo> announce(const UDPConnector& conn,uint64_t connId) {
        uint32_t transactionId=htonl(static_cast<uint32_t>(rand()));
        std::string packet;
        packet.append(reinterpret_cast<char*>(&connId),8);
        uint32_t action=htonl(ACTION_ANNOUNCE);
        packet.append(reinterpret_cast<char*>(&action),4);
        packet.append(reinterpret_cast<char*>(&transactionId),4);
        packet.append(m_tf.infoHash);
        packet.append("-GM0001-123456789012",20);
        uint64_t downloaded=htobe64(0);
        uint64_t left=htobe64(m_tf.files[0].length);
        uint64_t uploaded=htobe64(0);
        packet.append(reinterpret_cast<char*>(&downloaded),8);
        packet.append(reinterpret_cast<char*>(&left),8);
        packet.append(reinterpret_cast<char*>(&uploaded),8);
        uint32_t event=htonl(0);
        uint32_t ip_addr=htonl(0);
        uint32_t key=htonl(rand());
        uint32_t num_want=htonl(-1);
        uint16_t port=htons(6881);
        packet.append(reinterpret_cast<char*>(&event),4);
        packet.append(reinterpret_cast<char*>(&ip_addr),4);
        packet.append(reinterpret_cast<char*>(&key),4);
        packet.append(reinterpret_cast<char*>(&num_want),4);
        packet.append(reinterpret_cast<char*>(&port),2);
        conn<<packet;
        std::string response;
        response.resize(1024);
        conn>>response;
        return parsePeers(response);
    }
    std::vector<PeerInfo> parsePeers(const std::string& data) {
        std::vector<PeerInfo> peers;
        if (data.size()<20) return peers;
        for (size_t i=20;i+6<=data.size();i+=6) {
            in_addr addr;
            std::memcpy(&addr,&data[i],4);
            uint16_t port;
            std::memcpy(&port,&data[i+4],2);
            peers.push_back({inet_ntoa(addr),ntohs(port)});
        }
        return peers;
    }
};
