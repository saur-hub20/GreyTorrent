#include "utils.hpp"
#include "torrent.hpp"
#include "trackerclient.hpp"
#include "downloadhandler.hpp"
#include <iostream>
#include <ostream>
int main(int argc, char** argv) {
    std::ifstream file(argv[1],std::ios::binary);
    std::cout<<"parsing file..."<<std::endl;
    TorrentFile tf(file);
    std::cout<<"parsed."<<std::endl;
    std::cout<<"fetching peers..."<<std::endl;
    Peers ps(tf);
    std::cout<<"fetched."<<std::endl;
    channel ch;
    std::thread t(handlePackets,std::ref(tf),std::ref(ch));
    DownloadHandler dh(ps,tf,ch);
    char c;
    std::cin>>c;
    t.join();
}
