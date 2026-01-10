#pragma once
#include <cstring>
#include <iomanip>
#include <iostream>
#include <netinet/in.h>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <endian.h>
struct url {
    std::string protocol;
    std::string domain;
    int32_t port;
    std::string page;
    std::vector<std::string> params;
};
inline void error(std::string msg) {
    std::cerr<<msg<<std::endl;
    exit(1);
}
inline std::ostream& operator<<(std::ostream& out,const url& u) {
    out<<"protocol: "<<u.protocol<<std::endl;
    out<<"domain: "<<u.domain<<std::endl;
    out<<"port: "<<u.port<<std::endl;
    out<<"page: "<<u.page<<std::endl;
    for (auto&& i:u.params) {
        out<<"param: "<<i<<std::endl;
    }
    return out;
}
inline url getURL(const std::string& str) {
    url out;
    size_t end=str.find("://");
    if (end!=std::string::npos) {
        out.protocol=str.substr(0,end);
        out.domain=str.substr(end+3);
    }
    end=out.domain.find("/");
    if (end!=std::string::npos) {
        out.page=out.domain.substr(end+1);
        out.domain=out.domain.substr(0,end);
    }
    end=out.domain.find(":");
    if (end!=std::string::npos) {
        out.port=std::stoi(out.domain.substr(end+1));
        out.domain=out.domain.substr(0,end);
    }
    return out;
}
inline std::string URLEncode(const std::string& input) {
    std::ostringstream escaped;
    escaped<<std::hex<<std::uppercase;
    for (uint8_t c:input) {
        if (std::isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~') {
            escaped<<(int8_t)c;
        } else {
            escaped<<'%'<<std::setfill('0')<<std::setw(2)<<(int32_t)c;
        }
    }
    return escaped.str();
}
class UDPConnector {
public:
    int32_t sock_fd=-1;
    sockaddr_in dest_addr;
    UDPConnector(url u) {
        sock_fd=socket(AF_INET,SOCK_DGRAM,0);
        if (sock_fd<0) {
            error("couldn't open socket");
        }
        std::memset(&dest_addr, 0, sizeof(dest_addr));
        dest_addr.sin_family=AF_INET;
        dest_addr.sin_port=htons(u.port);
        hostent* server=gethostbyname(u.domain.c_str());
        if (!server) {
            error("DNS lookup failed for "+u.domain);
        }
        std::memcpy(&dest_addr.sin_addr.s_addr,server->h_addr,server->h_length);
    }
    UDPConnector(std::string ip, int32_t port) {
        sock_fd = socket(AF_INET,SOCK_DGRAM,0);
        if (sock_fd<0) {
            error("couldn't open socket");
        }
        std::memset(&dest_addr,0,sizeof(dest_addr));
        dest_addr.sin_family=AF_INET;
        dest_addr.sin_port=htons(port);
        if (inet_pton(AF_INET,ip.c_str(),&dest_addr.sin_addr)<=0) {
            error("Invalid IP address: "+ip);
        }
    }
    ~UDPConnector() {
        if (sock_fd>=0) {
            close(sock_fd);
        }
    }
    bool sendData(std::string buffer) const {
        buffer+='\n';
        ssize_t sent=sendto(sock_fd,buffer.c_str(),buffer.length(),0,(struct sockaddr*)&dest_addr,sizeof(dest_addr));
        return sent==static_cast<ssize_t>(buffer.size());
    }
    friend const UDPConnector& operator<<(const UDPConnector& uc,std::string data) {
        uc.sendData(data);
        return uc;
    }
    std::string receiveData(std::string& buffer,int32_t timeoutSeconds=5) const {
        struct timeval tv;
        tv.tv_sec=timeoutSeconds;
        tv.tv_usec=0;
        setsockopt(sock_fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
        size_t maxLen=buffer.size();
        socklen_t addrLen=sizeof(dest_addr);
        ssize_t received=recvfrom(sock_fd, &buffer[0], maxLen, 0,
                                    (struct sockaddr*)&dest_addr, &addrLen);
        if (received<0) return "";
        buffer.resize(received);
        return buffer;
    }
    friend const UDPConnector& operator>>(const UDPConnector& uc,std::string& data) {
        uc.receiveData(data);
        return uc;
    }
    friend const UDPConnector& operator>>(const UDPConnector& uc,std::pair<std::string&,int32_t> data) {
        uc.receiveData(data.first,data.second);
        return uc;
    }
};
