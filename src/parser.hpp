#pragma once
#include <cassert>
#include <cctype>
#include <fstream>
#include <ios>
#include <iostream>
#include <istream>
#include <iterator>
#include <map>
#include <ostream>
#include <sstream>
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
inline std::ostream& operator<<(std::ostream& out,TorrentObjectType tot) {
    switch (tot) {
        case TorrentObjectType::INT:
            out<<"INT"<<std::endl;
            break;
        case TorrentObjectType::DICT:
            out<<"DICT"<<std::endl;
            break;
        case TorrentObjectType::LIST:
            out<<"LIST"<<std::endl;
            break;
        case TorrentObjectType::STR:
            out<<"STR"<<std::endl;
            break;
        case TorrentObjectType::END:
            out<<"END"<<std::endl;
            break;
        case TorrentObjectType::INVALID:
            out<<"INVALID"<<std::endl;
            break;
    }
    return out;
}
inline void printBinString(std::ostream& out,const std::string& str) {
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
    size_t value_int;
    std::string value_str;
    std::map<std::string, TorrentObject> value_dict;
    std::vector<TorrentObject> value_list;
public:
    TorrentObjectType tot=TorrentObjectType::INVALID;
    operator size_t() const {
        assert(tot==TorrentObjectType::INT);
        return value_int;
    }
    const std::map<std::string, TorrentObject>& dict() const {
        assert(tot==TorrentObjectType::DICT);
        return value_dict;
    }
    const std::vector<TorrentObject>& list() const {
        assert(tot==TorrentObjectType::LIST);
        return value_list;
    }
    const TorrentObject& operator[](const char* s) const {
        assert(tot==TorrentObjectType::DICT);
        if (!value_dict.count(s)) {
            std::cout<<"the key: \""<<s<<"\" doesn't exist, keys are: "<<std::endl;
            for (auto&& i:value_dict) {
                std::cout<<"- "<<'"'<<i.first<<'"'<<std::endl;
            }
        } 
        assert(value_dict.count(s));
        return value_dict.at(s);
    }
    const TorrentObject& operator[](std::string s) const {
        assert(tot==TorrentObjectType::DICT);
        if (!value_dict.count(s)) {
            std::cout<<"the key: \""<<s<<"\" doesn't exist, keys are: "<<std::endl;
            for (auto&& i:value_dict) {
                std::cout<<"- "<<'"'<<i.first<<'"'<<std::endl;
            }
        } 
        assert(value_dict.count(s));
        return value_dict.at(s);
    }
    const TorrentObject& operator[](size_t s) const {
        assert(tot==TorrentObjectType::LIST);
        return value_list.at(s);
    }
    operator std::string() const {
        assert(tot==TorrentObjectType::STR);
        return value_str;
    }
    std::string get_bencode() const {
        std::stringstream ss;
        switch (tot) {
            case TorrentObjectType::INT:
                ss<<'i'<<value_int<<'e';
                break;
            case TorrentObjectType::DICT:
                ss<<'d';
                for (auto&& i:value_dict) {
                    ss<<i.first.length()<<':'<<i.first;
                    ss<<i.second.get_bencode();
                }
                ss<<'e';
                break;
            case TorrentObjectType::LIST:
                ss<<'l';
                for (auto&& i:value_list) {
                    ss<<i.get_bencode();
                }
                ss<<'e';
                break;
            case TorrentObjectType::STR:
                ss<<value_str.size()<<':'<<value_str;
                break;
            default:
                assert(0);
        }
        return ss.str();
    }
    void decode(const std::string& str) {
        std::stringstream ss;
        ss<<str;
        ss>>(*(this));
    }
    friend std::istream& operator>>(std::istream& in,TorrentObject& to) {
        char c;
        in>>c;
        if (c=='i') {
            to.tot=TorrentObjectType::INT;
            in>>to.value_int;
            in>>c;
            assert(c=='e');
        } else if (c=='d') {
            to.tot=TorrentObjectType::DICT;
            while (true) {
                TorrentObject key;
                in>>key;
                if (key.tot==TorrentObjectType::END) {
                    break;
                } else {
                    assert(key.tot==TorrentObjectType::STR);
                    TorrentObject value;
                    in>>value;
                    to.value_dict[key.value_str]=value;
                }
            }
        } else if (c=='l') {
            to.tot=TorrentObjectType::LIST;
            TorrentObject t;
            do {
                in>>t;
                to.value_list.push_back(t);
            } while (t.tot!=TorrentObjectType::END);
            assert(to.value_list.size()!=0);
            to.value_list.pop_back();
        } else if (c>='0'&&c<='9') {
            to.tot=TorrentObjectType::STR;
            size_t str_size=c-'0';
            while (in>>c&&c!=':') {
                assert(c>='0'&&c<='9');
                str_size*=10;
                str_size+=c-'0';
            }
            to.value_str.resize(str_size);
            in.read(&to.value_str[0],str_size);
            std::streamsize actual = in.gcount();
            assert(actual==str_size);

        } else if (c=='e') {
            to.tot=TorrentObjectType::END;
        } else {
            std::cout<<"\""<<c<<"\""<<std::endl;
            assert(false);
        }
        return in;
    }
    void print(std::ostream& out,size_t pad=0) const {
        std::string padding;
        padding.resize(pad);
        for (size_t i=0;i<padding.size();i++) padding[i]=' ';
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
