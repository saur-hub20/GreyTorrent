#include "torrent.cpp"
#include <iostream>
#include <ostream>

int main(int argc,char** argv) {
    if (argc<2) return 1;
    std::ifstream file(argv[1],std::ios::binary);
    TorrentFile tf(file);
    std::cout<<tf;
    // TorrentFile tf(file);
}
