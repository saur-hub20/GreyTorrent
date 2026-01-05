#include <cassert>
#include <cctype>
#include <fstream>
#include <ios>
#include <iostream>
#include <iterator>
#include <map>
#include <ostream>
#include <string>
#include <utility>
#include <vector>
enum class TorrentObjectType {
    INT,
    DICT,
    LIST,
    STR,
    END,
    INVALID,
};
void printBinString(std::ostream& out,const std::string& str) {
    for (auto c:str) {
        if (std::isprint(c)) {
            out<<c;
        } else {
            // out<<"\\0x"<<std::hex<<(int)(unsigned char)c<<std::dec;
            out<<'.';
        }
    }
}
class TorrentObject;
class TorrentObject {
public:
    TorrentObjectType tot=TorrentObjectType::INVALID;
    size_t value_int;
    std::string value_str;
    std::map<std::string, TorrentObject> value_dict;
    std::vector<TorrentObject> value_list;
    friend std::ifstream& operator>>(std::ifstream& file,TorrentObject& to) {
        char c;
        file>>c;
        if (c=='i') {
            to.tot=TorrentObjectType::INT;
            file>>to.value_int;
            file>>c;
            assert(c=='e');
        } else if (c=='d') {
            to.tot=TorrentObjectType::DICT;
            while (true) {
                TorrentObject key;
                file>>key;
                if (key.tot==TorrentObjectType::END) {
                    break;
                } else {
                    assert(key.tot==TorrentObjectType::STR);
                    TorrentObject value;
                    file>>value;
                    to.value_dict[key.value_str]=value;
                }
            }
        } else if (c=='l') {
            to.tot=TorrentObjectType::LIST;
            TorrentObject t;
            do {
                file>>t;
                to.value_list.push_back(t);
            } while (t.tot!=TorrentObjectType::END);
            assert(to.value_list.size()!=0);
            to.value_list.pop_back();
        } else if (c>='0'&&c<='9') {
            to.tot=TorrentObjectType::STR;
            size_t str_size=c-'0';
            while (file>>c&&c!=':') {
                assert(c>='0'&&c<='9');
                str_size*=10;
                str_size+=c-'0';
            }
            to.value_str.resize(str_size);
            file.read(&to.value_str[0],str_size);
            std::streamsize actual = file.gcount();
            assert(actual==str_size);

        } else if (c=='e') {
            to.tot=TorrentObjectType::END;
        } else {
            std::cout<<"\""<<c<<"\""<<std::endl;
            assert(false);
        }
        return file;
    }
    void print(std::ostream& out,int pad=0) const {
        std::string padding;
        padding.resize(pad);
        for (int i=0;i<padding.size();i++) padding[i]=' ';
        assert(tot!=TorrentObjectType::INVALID);
        if (tot==TorrentObjectType::DICT) {
            out<<padding<<"{\n";
            for (auto&& i:value_dict) {
                out<<"    "<<padding;
                printBinString(out,i.first);
                out<<":\n";
                i.second.print(out,pad+4);
                out<<'\n';
            }
            out<<padding<<"}";
        } else if (tot==TorrentObjectType::INT) out<<padding<<value_int;
        else if (tot==TorrentObjectType::STR) {
            out<<padding;
            printBinString(out,value_str);
        } else if (tot==TorrentObjectType::END) out<<padding<<"END";
        else if (tot==TorrentObjectType::LIST) {
            out<<padding<<"[\n";
            for (auto&& i:value_list) {
                i.print(out,pad+4);
                out<<"\n";
            }
            out<<padding<<"]";
        }
    }
    friend std::ostream& operator<<(std::ostream& out,const TorrentObject& to) {
        to.print(out);
        return out;
    }
};
