#include "run-scale.hpp"
#include <cassert>
#include <cstdio>
int main(){
    for(int hz:{30,60,90,120,144,165,240}){
        RunScale s;const double dt=1./hz;
        for(int i=0;i<3*hz;i++)assert(s.step(dt,.32,true)==1);
        float last=1;
        for(int i=0;i<hz;i++){
            float v=s.step(dt,.95,true);
            assert(v<=last&&last-v<.036f&&v>=.90f);last=v;
        }
        assert(last==.90f&&!s.settling());
        for(int i=0;i<hz*.055;i++)assert(s.step(dt,.1,true)==last);
        for(int i=0;i<2*hz;i++)assert(s.step(dt,.8,true,.66)==1);
        assert(s.step(dt,.8,true)==.90f);
        for(int i=0;i<hz;i++){
            float v=s.step(dt,0,true);
            assert(v>=last&&v-last<.03f&&v<=1);last=v;
        }
        assert(last==1&&!s.settling());
        for(int i=0;i<hz;i++)s.step(dt,.93,true);
        for(int i=0;i<hz;i++)last=s.step(dt,.97,false);
        assert(last==1&&!s.settling());
        for(int i=0;i<hz;i++)assert(s.step(dt,1,false)==1);
    }
    puts("PASS run scale at 30..240 Hz, menu precedence, short reversals, toggle and stop");
}