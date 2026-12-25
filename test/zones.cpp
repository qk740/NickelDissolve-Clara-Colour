#include "../src/zones.h"
#include "../src/gesture.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <array>
using Frame = std::array<uint32_t,9>;
static Frame base = {{0,0,1072,1448,10,1,42,0x600,3}};
static std::vector<Frame> sent;
static int failAt=-1, calls=0, fallback=0;
static uint32_t nds_ephemeral_marker=0xf0000000;
static long gseq=0, clock_s=100, nds_last_send_us=0;
static bool nds_verbose_enabled=true, enabled=true, reader=true;
static int nds_turn_dir=0;
static bool complete=false, layout_ok=true;
static unsigned total=0, cost=0;
static uint64_t micros=100;
static uint64_t nds_zone_clock(){return micros;}
static bool nds_global_config_bool(const char*,bool){return enabled;}
static const char* nds_global_config_get(const char*){return "touch";}
static int nds_delay_us(int d){return d;}
static const unsigned UPD_PARTIAL=0;
static unsigned nds_default_strip_wf(const void*,unsigned wf){return wf==9?9:8;}
static void fake_pause(unsigned us){total+=us;micros+=us;}
#define usleep fake_pause
static bool nds_panel_is_color(){return true;}
static long nds_now(){return clock_s;}
static long nds_now_us(){return clock_s*1000000;}
static bool nds_force_bw(){return false;}
static bool nds_rtl(){return true;}
int nds_reader_is_open(){return reader;}
static int tap_pos=-1, motion=0;
int nds_horizontal(){return motion;}
nds_gesture nds_gesture_last(long* t,int* x){*x=tap_pos;*t=clock_s;return motion?NDS_GESTURE_SWIPE:NDS_GESTURE_TAP;}
#include <cerrno>
#include <cstdarg>
static char report[1024];
static bool nds_probe_layout(int){return layout_ok;}
static void capture(const char* fmt,...){
    va_list args;va_start(args,fmt);vsnprintf(report,sizeof report,fmt,args);va_end(args);
}
#define NDS_LOG(...) capture(__VA_ARGS__)
static int real_ioctl(int,unsigned long req, void* arg) {
    if(arg==base.data()){fallback++;return 17;}
    if(++calls==failAt)return -1;
    micros+=cost;
    if(req==1){
        Frame f; memcpy(f.data(),arg,36);
        sent.push_back(f);
    }else{
        assert(req==((complete)?2u:3u));
        assert(!sent.empty() && sent.back()[6]==*(uint32_t*)arg);
        assert(sent.back()[6]!=42);
    }
    return 0;
}
static int run(bool armed=true){
    struct Platform{int cfa_field,size,wait_cmpl,wait_sub;} profile={1,36,2,complete?0:3};
    const Platform *plat=&profile;
    int fd=1,request=1;
    auto u=base.data();void* argp=u; unsigned wf=u[4];
    bool is_flash=wf==2||wf==8,settle=false,want_anim=armed;
    total=0;calls=0;fallback=0;sent.clear();
#include "../src/zones_dispatch.inc"
    return 99;
}
int main(int argc,char** argv){
    assert(run()==17);
    ++gseq;
    if(argc>2){
        failAt=atoi(argv[1]);base[4]=atoi(argv[2]);complete=argc>3;
        auto old=base;
        assert(run()==17 && fallback==1 && calls==failAt && old==base);
        ++gseq;assert(run()==17 && calls==0);
        return 0;
    }
    for(unsigned dither:{0u,0x102u})for(int side:{0,1}){
        auto saved=base;
        base[4]=4;base[7]=0;base[8]=dither;tap_pos=side?980:100;
        ++gseq;assert(run()==0 && sent.size()==12 && (sent.front()[1]>0)==bool(side));
        for(auto &part:sent)assert(part[7]==0xb00 && part[8]==dither && part[4]==8);
        base=saved;
    }
    unsigned checks=0;
    for(auto wf:{2u,3u,4u,9u,10u,11u})
    for(auto flags:{0u,1u,0x601u,0x8001u})
    for(bool layout:{true,false})for(bool wait:{true,false})
    for(bool verbose:{true,false})for(int dir:{0,1})for(int side:{0,1})
    for(bool swipe:{true,false})for(unsigned c:{0u,3000u,10000u}){
        ++gseq;cost=c;layout_ok=layout;complete=wait;nds_verbose_enabled=verbose;
        base[4]=wf;base[7]=flags;base[8]=flags?0x102:0;
        nds_turn_dir=dir;tap_pos=swipe?-1:(side?1000:100);motion=swipe?(side?-100:100):0;
        auto old=base;
        assert(run()==0 && old==base && sent.size()==12 && calls==23 && !fallback);
        unsigned mapped=flags;
        if(layout && !flags && (wf==2||wf==4||wf==10))mapped=0xb00;
        if(layout && flags==1 && (wf==2||wf==4||wf==10||wf==11))mapped=0xb01;
        unsigned x=0,expected=0;
        for(unsigned i=0;i<12;++i){
            auto f=sent[side?11-i:i];
            assert(f[1]==x && x%48==0 && f[2]>0 && f[7]==mapped && f[8]==old[8]);
            assert(f[0]==0 && f[3]==1448);
            x+=f[2];
            if(wf==3||wf==4||wf==9)assert(f[4]==(wf==9?9u:8u) && !f[5]);
            else assert(f[4]==wf && f[5]==1);
            if(i<11){
                assert(sent[i][6]>=0xf0000000u);
                unsigned step=nds_zone::interval(10000,12,i);
                if(step>2*c)expected+=step-2*c;
            }
        }
        assert(x==1072 && sent.back()[6]==42 && total==expected);
        assert(run()==17 && !calls);
        ++checks;
    }
    ++gseq;assert(run(false)==17);
    ++gseq;reader=false;assert(run()==17);reader=true;
    ++gseq;clock_s+=91;assert(run()==17);
    ++gseq;enabled=false;assert(run()==99);enabled=true;
    for(int i:{0,1,2,3,5,6}){
        auto saved=base;base[i]=i>=5?0:123;
        ++gseq;assert(run()==17 && !calls);base=saved;
    }
    ++gseq;base[4]=8;assert(run()==99 && !calls);
    ++gseq;base[4]=4;base[5]=0;assert(run()==0 && sent.size()==12);
    printf("%u twelve-strip tests plus native guards passed\n",checks);
}
