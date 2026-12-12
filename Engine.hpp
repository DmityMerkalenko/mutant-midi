#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
namespace mutant {
constexpr int ppq=480;
constexpr int step=120;
constexpr int bar=1920;
inline constexpr std::array<const char*,4> names{"Lead","Bass","Chords","Arp"};
struct Note { int pitch,start,length,velocity; };
using Track=std::vector<Note>;
struct DNA { int bpm=132, tonic=9, mode=0, bars=4, density=3; std::vector<int> progression{0,5,2,6}, motif{0,-1,2,4,-1,2,1,-1,0,2,-1,4,5,-1,2,-1}; };
struct Song { DNA dna; std::array<Track,4> tracks; };
inline void check(const DNA& d){if(d.bpm<40||d.bpm>240||d.tonic<0||d.tonic>11||d.mode<0||d.mode>3||d.bars<1||d.bars>16||d.density<1||d.density>4||d.progression.empty()||d.progression.size()>16||d.motif.empty()||d.motif.size()>32)throw std::runtime_error("Invalid DNA values");for(int x:d.progression)if(x<0||x>6)throw std::runtime_error("Invalid chord degree");for(int x:d.motif)if(x<-1||x>13)throw std::runtime_error("Invalid motif degree");if(std::all_of(d.motif.begin(),d.motif.end(),[](int x){return x<0;}))throw std::runtime_error("Empty motif");}
inline int pitch(const DNA& d,int degree,int octave){static constexpr int scales[4][7]={{0,2,3,5,7,8,10},{0,2,4,5,7,9,11},{0,2,3,5,7,9,10},{0,1,3,5,7,8,10}};int oct=degree/7, idx=degree%7;if(idx<0){idx+=7;--oct;}return std::clamp(octave+d.tonic+12*oct+scales[d.mode][idx],0,127);}
inline void add(Track& t,int p,int st,int len,int vel,int limit){if(st>=0&&st<limit&&len>0)t.push_back({std::clamp(p,0,127),st,std::min(len,limit-st),std::clamp(vel,1,127)});}
inline void normalise(Track& t,int limit){Track out;std::sort(t.begin(),t.end(),[](auto a,auto b){return a.start==b.start?a.pitch<b.pitch:a.start<b.start;});std::array<int,128> prev;prev.fill(-1);for(auto n:t){if(n.pitch<0||n.pitch>127||n.start<0||n.start>=limit||n.length<1)continue;n.length=std::min(n.length,limit-n.start);n.velocity=std::clamp(n.velocity,1,127);auto& i=prev[n.pitch];if(i>=0){auto& old=out[size_t(i)];if(old.start==n.start){old.length=std::max(old.length,n.length);old.velocity=std::max(old.velocity,n.velocity);continue;}old.length=std::min(old.length,n.start-old.start);}i=int(out.size());out.push_back(n);}t=std::move(out);}
inline Song compose(DNA d,unsigned seed,int morph=0,int darkness=0,int chaos=0){check(d);Song s;s.dna=d;std::mt19937 rng(seed);auto roll=[&](int n){return int(rng()%unsigned(n));};int limit=d.bars*bar; morph=std::clamp(morph,0,100);darkness=std::clamp(darkness,0,100);chaos=std::clamp(chaos,0,100);for(int b=0;b<d.bars;++b){int root=d.progression[size_t(b)%d.progression.size()],base=b*bar;for(int q=0;q<3+(darkness<35?1:0);++q)add(s.tracks[2],pitch(d,root+q*2,48),base,bar-30,73+roll(9),limit);for(int i=0;i<16;++i){int at=base+i*step;int m=d.motif[(size_t(i)+size_t(b)*16)%d.motif.size()];int rv=roll(100);if(m>=0){int deg=root+m;if(rv<morph)deg+=((i%3)==0?2:-2);if(i%4==0)deg=root+2*((deg-root)/2%3);int offset=(roll(100)<chaos)?roll(23)-11:0;add(s.tracks[0],pitch(d,deg,60),std::max(base,at+offset),i%4==0?225:105,91+roll(23),limit);}else if(morph>65&&rv<morph-60)add(s.tracks[0],pitch(d,root+4,60),at,90,75,limit);
if(i%4==0||(d.density>=3&&i%4==2))add(s.tracks[1],pitch(d,root+(i==14&&morph>45?4:0),24),at,d.density>=3?210:390,101+roll(12),limit);
if(i%(d.density==1?4:d.density==2?2:1)==0){int deg=root+2*((i+(morph>=50?b:0))%3)+(i%8>=4?7:0);add(s.tracks[3],pitch(d,deg,48+(darkness>60?0:12)),at,95,67+roll(22),limit);}}
}for(auto& t:s.tracks)normalise(t,limit);return s;}
inline Song arrange(const Song& in,int section){Song s=in;for(size_t k=0;k<4;++k){auto& t=s.tracks[k];if((section==0&&(k==0||k==1))||(section==1&&k==1)||(section==3&&(k==1||k==3))||(section==4&&(k==0||k==3)))t.clear();else if(section==0||section==3)for(auto& n:t)n.velocity=std::max(1,n.velocity-18);else if(section==1)for(auto& n:t)n.velocity=std::min(127,n.velocity+n.start*18/(s.dna.bars*bar));}return s;}
using Bytes=std::vector<uint8_t>;
inline void be(Bytes& b,unsigned n,int len){for(int i=len-1;i>=0;--i)b.push_back(uint8_t(n>>(8*i)));}
inline void vlq(Bytes& b,unsigned n){uint8_t a[4];int k=0;a[k++]=uint8_t(n&127);while((n>>=7))a[k++]=uint8_t((n&127)|128);while(k)b.push_back(a[--k]);}
inline void tag(Bytes& b,const char* s){for(int i=0;i<4;++i)b.push_back(uint8_t(s[i]));}
inline void chunk(Bytes& b,const Bytes& t){tag(b,"MTrk");be(b,unsigned(t.size()),4);b.insert(b.end(),t.begin(),t.end());}
inline void metaName(Bytes& b,const std::string& n){b.insert(b.end(),{0,255,3});vlq(b,unsigned(n.size()));b.insert(b.end(),n.begin(),n.end());}
inline Bytes midi(const Song& s,int which=-1){check(s.dna);if(which<-1||which>3)throw std::runtime_error("Invalid track");Bytes out;tag(out,"MThd");be(out,6,4);be(out,1,2);be(out,which<0?5:2,2);be(out,ppq,2);Bytes tempo{0,255,81,3};be(tempo,60000000u/unsigned(s.dna.bpm),3);tempo.insert(tempo.end(),{0,255,88,4,4,2,24,8});vlq(tempo,unsigned(s.dna.bars*bar));tempo.insert(tempo.end(),{255,47,0});chunk(out,tempo);for(int k=0;k<4;++k){if(which>=0&&k!=which)continue;Bytes t;metaName(t,names[size_t(k)]);struct Event{int tick,p,v;bool on;};std::vector<Event> ev;auto notes=s.tracks[size_t(k)];normalise(notes,s.dna.bars*bar);for(auto n:notes){ev.push_back({n.start,n.pitch,n.velocity,true});ev.push_back({n.start+n.length,n.pitch,0,false});}std::sort(ev.begin(),ev.end(),[](auto a,auto b){return a.tick==b.tick?a.on<b.on:a.tick<b.tick;});int last=0;for(auto e:ev){vlq(t,unsigned(e.tick-last));t.push_back(uint8_t((e.on?0x90:0x80)|(which<0?k:0)));t.push_back(uint8_t(e.p));t.push_back(uint8_t(e.v));last=e.tick;}vlq(t,unsigned(s.dna.bars*bar-last));t.insert(t.end(),{255,47,0});chunk(out,t);}return out;}
}
