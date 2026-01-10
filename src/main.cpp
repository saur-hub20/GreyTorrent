#include "torrent.hpp"
#include "trackerclient.hpp"
#include <fstream>
#include <ios>
#include <iostream>
int main(int argc, char** argv) {
    std::ifstream file(argv[1],std::ios::binary);
    TorrentFile tf(file);
    TrackerClient tc(tf);
}
