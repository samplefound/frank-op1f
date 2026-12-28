#include "generate_int.h"
using namespace genfield; Groove G; lists_t L[2]; Player P; Settings S; int out;
extern "C" void frame(){ rebuild(G,S,L[0]); P.use(&L[0]); }
extern "C" void tick(i32 a,i32 t,const PadEvent*e,int n){ P.run(true,a,a+PULSE,t,e,n,[](i32 t,int p,int v){ out+=t+p+v; }); }
extern "C" void nm(){ out = mod(G.adj,70); }
