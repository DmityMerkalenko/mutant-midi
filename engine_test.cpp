#include "Engine.hpp"
#include <fstream>
#include <iostream>
using namespace mutant;
void require(bool b){if(!b)throw std::runtime_error("test failure");}
int main(int argc,char** argv){DNA d;for(int mode=0;mode<4;++mode)for(int bars:{1,4,16})for(int morph:{0,50,100}){d.mode=mode;d.bars=bars;auto s=compose(d,123,morph,40,70);for(auto& t:s.tracks){require(!t.empty());for(auto n:t)require(n.pitch>=0&&n.pitch<=127&&n.start>=0&&n.length>0&&n.start+n.length<=bar*bars); }for(int i=-1;i<4;++i){auto bytes=midi(s,i);require(bytes.size()>30&&bytes[0]=='M'&&bytes[11]==(i<0?5:2));}require(arrange(s,0).tracks[0].empty());}d=DNA{};auto s=compose(d,42);require(midi(s)==midi(compose(d,42)));require(midi(s)!=midi(compose(d,42,100)));try{d.bpm=1;check(d);return 1;}catch(const std::runtime_error&){}if(argc>1){auto b=midi(s);std::ofstream f(argv[1],std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());}std::cout<<"Engine tests passed\n";}
