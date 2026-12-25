#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace nds_zone {
inline bool direction(bool fallback, const char *mode, bool fresh, unsigned width, int x, int dx) {
    if (!fresh || width!=1072 || !mode || strcmp(mode,"touch")) return fallback;
    if (x>=0 && x<1072) return x>=536;
    if (dx>=40 || dx<=-40) return dx<0;
    return fallback;
}
constexpr unsigned strips=12;
inline bool grey(unsigned wf){return wf==3 || wf==4 || wf==9;}
inline bool supported(unsigned wf){return grey(wf) || wf==2 || wf==10 || wf==11;}
inline bool eligible(const uint32_t *u) {
    return !u[0] && !u[1] && u[2]==1072 && u[3]==1448 && supported(u[4]) &&
        (u[5]==1 || (grey(u[4]) && !u[5])) && u[6] && u[6]<0xf0000000u;
}
// Preserve dithering and explicit driver modes. Only select NTX_SF on observed layouts.
inline uint32_t mapped_flags(const uint32_t *u,bool layout) {
    if (layout && (u[4]==2 || u[4]==10 || u[4]==11 || u[4]==4)) {
        // GLR16 text turns had no explicit CFA selection in either direction.
        // Select NTX_SF without changing the separate dither word.
        if (u[4]==4 && !u[7]) return 0xb00;
        if ((u[4]==2 || u[4]==10) && !u[7] && !u[8]) return 0xb00;
        if (u[7]==1 && u[8]==0x102) return 0xb01;
    }
    return u[7];
}
// Smoothstep on each half of the sweep: 120% at the edges, 80% at
// the centre. Use fixed-point math, with no accumulated backlog.
inline unsigned interval(unsigned base,unsigned n,unsigned gap) {
    const unsigned last=n-2;
    const unsigned dist=gap*2>last ? gap*2-last : last-gap*2;
    const unsigned t=1000*dist/last;
    const unsigned ease=t*t*(3000-2*t)/1000000;
    return base*(800+ease*2/5)/1000;
}
// Round interior edges to 48px. Keep both outer edges exact.
inline unsigned edge(unsigned i) {
    return i==strips ? 1072u : ((1072*i+strips*24)/(strips*48))*48;
}
template<class Send,class Wait>
bool submit(const uint32_t *u,bool rtl,uint32_t &next,Send send,Wait wait) {
    if (next<0xf0000000u || next>0xfffffff0u) return false;
    for(unsigned i=0;i<strips;++i){
        uint32_t part[9];
        memcpy(part,u,sizeof part);
        const unsigned k=rtl?strips-1-i:i;
        part[1]=edge(k);
        part[2]=edge(k+1)-part[1];
        const bool last=i+1==strips;
        const uint32_t marker=last?u[6]:next++;
        part[6]=marker;
        if(!send(part) || (!last && !wait(marker,i)))return false;
    }
    return true;
}
}
