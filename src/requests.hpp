#pragma once
#include "utils.hpp"
#include <iostream>
#include <ostream>
struct url {
    std::string protocol;
    std::string domain;
    int32_t port;
    std::string page;
    std::vector<std::string> params;
};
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

class TCPConnector {
//    bool setDestination(url u) {
//        sockaddr_in new_dest_addr;
//        std::memset(&new_dest_addr, 0, sizeof(new_dest_addr));
//        new_dest_addr.sin_family = AF_INET;
//        new_dest_addr.sin_port = htons(u.port);
//        hostent* server=gethostbyname(u.domain.c_str());
//        if (!server) {
//            return 0;
//        }
//        std::memcpy(&new_dest_addr.sin_addr.s_addr,server->h_addr,server->h_length);
//        dest_addr=new_dest_addr;
//        return 1;
//    }
    // requests.hpp - Update TCPConnector or UDPConnector setDestination
    bool setDestination(url u) {
        sockaddr_in new_dest_addr;
        std::memset(&new_dest_addr, 0, sizeof(new_dest_addr));
        new_dest_addr.sin_family = AF_INET;
        new_dest_addr.sin_port = htons(u.port);
    
        struct addrinfo hints, *res;
        std::memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET; // Force IPv4 to match your struct
        hints.ai_socktype = (sock_fd == SOCK_DGRAM) ? SOCK_DGRAM : SOCK_STREAM;
    
        std::string portStr = std::to_string(u.port);
        int status = getaddrinfo(u.domain.c_str(), portStr.c_str(), &hints, &res);
        
        if (status != 0) {
            std::cerr << "DNS Lookup failed for " << u.domain << ": " << gai_strerror(status) << std::endl;
            return false;
        } else std::cout<< "DNS Lookup worked! " << u.domain << std::endl;
        // Copy the resolved address
        std::memcpy(&new_dest_addr, res->ai_addr, res->ai_addrlen);
        freeaddrinfo(res);
    
        dest_addr = new_dest_addr;
        return true;
    }
    bool setDestination(const std::string& ip, uint16_t port) {
        sockaddr_in new_dest_addr;
        std::memset(&new_dest_addr, 0, sizeof(new_dest_addr));
        new_dest_addr.sin_family = AF_INET;
        new_dest_addr.sin_port = htons(port);
        if (inet_pton(AF_INET, ip.c_str(), &new_dest_addr.sin_addr) <= 0) {
            return 0;
        }
        dest_addr=new_dest_addr;
        return 1;
    }
public:
    int32_t sock_fd=-1;
    sockaddr_in dest_addr;
    TCPConnector() {}
    TCPConnector(url u) {
        sock_fd=socket(AF_INET,SOCK_STREAM,0);
        if (sock_fd<0) {
            error("couldn't open socket");
        }

        assert(setDestination(u));
        assert(connect(sock_fd,(struct sockaddr*)&dest_addr,sizeof(dest_addr))>=0);
    }
    TCPConnector(std::string ip, int32_t port) {
        sock_fd = socket(AF_INET,SOCK_STREAM,0);
        if (sock_fd<0) {
            error("couldn't open socket");
        }
        assert(setDestination(ip,port));
        if (connect(sock_fd,(struct sockaddr*)&dest_addr,sizeof(dest_addr))<0) {
            std::cerr << "Connect failed to " << ip << ":" << port 
                  << " Error: " << strerror(errno) << std::endl;
        }
    }
    ~TCPConnector() {
        if (sock_fd>=0) {
            close(sock_fd);
        }
    }
    bool sendData(std::string buffer) const {
        // buffer+='\n';
        //
        std::cout<<"sending: "<<to_hex(buffer)<<std::endl;
        ssize_t sent=send(sock_fd,buffer.c_str(),buffer.length(),0);
        return sent==static_cast<ssize_t>(buffer.size());
    }
    friend const TCPConnector& operator<<(const TCPConnector& uc,std::string data) {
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
        ssize_t received=recv(sock_fd,&buffer[0],maxLen,0);
        if (received<0) {
            std::cerr << "recvfrom error: " << strerror(errno) << std::endl;
            buffer="";
            return "";
        }
        buffer.resize(received);
        return buffer;
    }
    friend const TCPConnector& operator>>(const TCPConnector& uc,std::string& data) {
        uc.receiveData(data);
        return uc;
    }
    friend const TCPConnector& operator>>(const TCPConnector& uc,std::pair<std::string&,int32_t> data) {
        uc.receiveData(data.first,data.second);
        return uc;
    }
};
class UDPConnector {
public:
    int32_t sock_fd=-1;
    sockaddr_in dest_addr;
    UDPConnector(url u) {
        sock_fd=socket(AF_INET,SOCK_DGRAM,0);
        if (sock_fd<0) {
            error("couldn't open socket");
        }
        assert(setDestination(u));
    }
// requests.hpp - Update TCPConnector or UDPConnector setDestination
    bool setDestination(url u) {
        sockaddr_in new_dest_addr;
        std::memset(&new_dest_addr, 0, sizeof(new_dest_addr));
        new_dest_addr.sin_family = AF_INET;
        new_dest_addr.sin_port = htons(u.port);
    
        struct addrinfo hints, *res;
        std::memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET; // Force IPv4 to match your struct
        hints.ai_socktype = (sock_fd == SOCK_DGRAM) ? SOCK_DGRAM : SOCK_STREAM;
    
        std::string portStr = std::to_string(u.port);
        int status = getaddrinfo(u.domain.c_str(), portStr.c_str(), &hints, &res);
        
        if (status != 0) {
            std::cerr << "DNS Lookup failed for " << u.domain << ": " << gai_strerror(status) << std::endl;
            return false;
        } else std::cout<< "DNS Lookup worked! " << u.domain << std::endl;
    
        // Copy the resolved address
        std::memcpy(&new_dest_addr, res->ai_addr, res->ai_addrlen);
        freeaddrinfo(res);
    
        dest_addr = new_dest_addr;
        return true;
    }
//    bool setDestination(url u) {
//        std::cout<<"name: "<<u.domain<<" port: "<<u.port<<std::endl;
//        sockaddr_in new_dest_addr;
//        std::memset(&new_dest_addr, 0, sizeof(new_dest_addr));
//        new_dest_addr.sin_family = AF_INET;
//        new_dest_addr.sin_port = htons(u.port);
//        hostent* server=gethostbyname(u.domain.c_str());
//        if (!server) {
//            std::cout<<"here"<<std::endl;
//            return 0;
//        }
//        std::memcpy(&new_dest_addr.sin_addr.s_addr,server->h_addr,server->h_length);
//        dest_addr=new_dest_addr;
//        return 1;
//    }
    UDPConnector(std::string ip, int32_t port) {
        sock_fd = socket(AF_INET,SOCK_DGRAM,0);
        if (sock_fd<0) {
            error("couldn't open socket");
        }
        assert(setDestination(ip,port));
    }
    bool setDestination(const std::string& ip, uint16_t port) {
        sockaddr_in new_dest_addr;
        std::memset(&new_dest_addr, 0, sizeof(new_dest_addr));
        new_dest_addr.sin_family = AF_INET;
        new_dest_addr.sin_port = htons(port);
        if (inet_pton(AF_INET, ip.c_str(), &new_dest_addr.sin_addr) <= 0) {
            return 0;
        }
        dest_addr=new_dest_addr;
        return 1;
    }
    ~UDPConnector() {
        if (sock_fd>=0) {
            close(sock_fd);
        }
    }
    bool sendData(std::string buffer) const {
        // buffer+='\n';
        std::cout<<"sending: "<<to_hex(buffer)<<std::endl;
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
        std::cout<<"received: "<<received<<" bytes "<<std::endl;
        if (received<0) {
            std::cerr << "recvfrom error: " << strerror(errno) << std::endl;
            buffer="";
            return "";
        }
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
