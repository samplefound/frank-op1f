// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Paints 6,000 pages across the grooves, Takes, Feels, punch-ins and states, and prints one sum for them all. The drawing
// may be made faster, but the sum in pictures.txt must stay: a new one means a picture changed.
#include <cstdio>
#include <cstring>
static unsigned char counts_in;
#define COUNTS_IN counts_in
#include "../frank.cpp"
extern "C" { extern const Op1fCard op1f_card_frank OP1F_NAMED("op1f_card_frank"); const Op1fCard op1f_card_frank = {}; }
static unsigned short two[2][480*224],*fb=two[0];      // the display's two pictures, each kept from two frames before as the base keeps them
extern "C" unsigned op1f_mask(){return 0;} extern "C" void op1f_unmask(unsigned){} extern "C" void op1f_log(int,const char*,int,const char*,...){}
extern "C" int op1f_note_on(const Op1fCard*,unsigned,unsigned,unsigned){return 1;} extern "C" int op1f_note_off(const Op1fCard*,unsigned,unsigned){return 1;}
extern "C" int op1f_page_stand_in(const Op1fCard*,unsigned,void*){return 1;}
extern "C" int op1f_value_get(const Op1fCard*,unsigned,unsigned,const char*,char*,unsigned){return OP1F_NO_FILE;} extern "C" int op1f_value_set(const Op1fCard*,unsigned,unsigned,const char*,const char*){return 0;}
extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" void op1f_paint_block(void*,int x,int y,int w,int h,const unsigned short*p,int st,int key){for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(p[j*st+i]!=key)fb[(y+j)*480+x+i]=p[j*st+i];}
int main(int argc,char**){u32 all=2166136261u;Op1fFrame f={};f.bytes=40;f.page=&op1f_card_frank;f.canvas=&f;frank_shown(1,OP1F_SHOWN_UP);frank_frame(&f);
 u32 r=5;for(int n=0;n<6000;n++){r=genfield::mix32(r+n);set.groove=genfield::mod(r,100);set.feel=genfield::mod(r>>7,5);for(int d=0;d<4;d++){u32 q=genfield::mix32(r+d+1);set.take[d]=genfield::mod(q,genfield::TAKES);set.mute[d]=!(q>>20&7);}
  if(!(n&15))work_out(); creature::Look k;k.set=&set;k.g=&groove;k.on=(n>>5&7)!=0;k.pos=genfield::mix32(r^9)>>12;k.step=genfield::mix32(r^3)&8191;k.nfx=0;k.held=n>>3&1;if(n&1)k.fx[k.nfx++]=genfield::mod(r>>3,13);if((n&3)==3)k.fx[k.nfx++]=genfield::mod(r>>9,13);
  if(!(n%97))creature::life.jolt=22;if(!(n%3))creature::hit(genfield::mod(r>>5,13),(r>>11&127),!(n&7)); if(!(n%50))creature::tell(n&3,"take 7");
  fb=two[n&1];unsigned held=n%50>3;if(!held)memset(fb,0,sizeof two[0]);creature::paint(&f,k,held,n&1);u32 h=2166136261u;for(int i=0;i<480*224;i++)h=(h^fb[i])*16777619u;all=(all^h)*16777619u;if(argc>1)printf("%d %08x\n",n,h);}printf("%08x\n",all);}
