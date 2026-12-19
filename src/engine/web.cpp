#include <emscripten.h>
EM_JS(void,driftProgress,(int n),{
 if(n!==Module.last){Module.last=n;postMessage({progress:Math.min(99,n)});}
});
#include "engine.h"
using namespace drift;
EM_JS(void,sendAudio,(const double* ptr,int n,int wet),{
 const v=ptr/8,L=new Float32Array(n),R=new Float32Array(n);
 for(let i=0;i<n;i++){L[i]=HEAPF64[v+2*i];R[i]=HEAPF64[v+2*i+1];}
 Module[wet?'wet':'dry']=[L,R];
});
EM_JS(void,stats,(const double* p),{Module.info=Array.from(HEAPF64.subarray(p/8,p/8+15));});
extern "C" EMSCRIPTEN_KEEPALIVE int render(int type,int intensity,int tone,int loud,int width,int bass,int dyn,float target){
 try{
 Job job; Meter m;Settings s{intensity,tone,loud,width,bass,dyn,target};
 auto file=type==1?"mix.mp3":type==2?"mix.flac":"mix.wav";
 auto a=decode(file,job);remove(file);
 Audio out; master(a,out,s,m,job);
 sendAudio(a[0].data(),a.size(),0);Audio().swap(a);
 sendAudio(out[0].data(),out.size(),1);
 double values[15]={m.input,m.output,m.tp,m.crest,m.limiting};
 copy(m.eq.begin(),m.eq.end(),values+5);copy(m.reduction.begin(),m.reduction.end(),values+11);stats(values);
 writeWav("out.wav",out);return 0;
 }catch(const std::exception&e){EM_ASM({Module.problem=UTF8ToString($0)},e.what());return 1;}
}
