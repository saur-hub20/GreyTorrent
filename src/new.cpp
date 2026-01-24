#include "requests.hpp"
#include <iostream>
#include <ostream>
#include <string>


int main() {
    TCPConnector tc("10.17.31.255",3030);
    tc<<"hello";
    std::string s="     ";
    tc>>s;
    std::cout<<s<<std::endl;
}

