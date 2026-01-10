#include "utils.hpp"
#include "torrent.hpp"
#include "trackerclient.hpp"
#include <ostream>
int main(int argc, char** argv) {
    std::ifstream file(argv[1],std::ios::binary);
    TorrentFile tf(file);
    TrackerClient tc(tf);
    std::cout<<tc.fetchPeers(tf.announce[0][0])<<std::endl;
}
