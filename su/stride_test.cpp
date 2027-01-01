#include "stride.hpp"
#include <cassert>
#include <cstdio>
using pet3d::Stride;
int main(){
    int total=0;
    constexpr int n=4000;
    for(int transition=0;transition<=20;transition++){
        float speed=transition/20.f;
        int quiet=0,flights=0;
        bool lastContact=false;
        for(int i=0;i<=n;i++){
            Stride s{float(i)/n,speed},old{float(i-1)/n,speed};
            for(bool right:{false,true}){
                float gap=1.011f+s.paw(true,right).forward-s.paw(false,right).forward;
                assert(gap>.319f);
            }
            int contact=0;
            for(bool fore:{false,true})for(bool right:{false,true}){
                auto p=s.paw(fore,right),q=old.paw(fore,right);
                assert(std::isfinite(p.forward+p.lift+p.pitch));
                assert(p.lift>=0&&p.lift<.19f&&std::abs(p.forward)<.48f);
                assert(std::abs(p.forward-q.forward)<.0015f);
                assert(std::abs(p.lift-q.lift)<.0006f);
                if(!p.lift){
                    contact++;
                    assert(p.pitch==0);
                    if(!q.lift)assert(p.forward<q.forward);
                }
                total++;
            }
            if(!contact){quiet++;if(i&&lastContact)flights++;}
            lastContact=contact>0;
        }
        if(transition==0)assert(quiet==0);
        if(transition==20)assert(flights==2&&quiet>n*.30&&quiet<n*.38);
    }
    std::printf("PASS %d paw samples, backward support, contact continuity, two gallop suspensions\n",total);
}