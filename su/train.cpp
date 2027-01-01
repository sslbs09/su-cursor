// Synthetic branch frequencies only. No desktop, clocks, input or user data.
#include "motion.hpp"
#include "draw.hpp"
int main(){
    for(int n:{80,160,96,256}){
        std::vector<uint32_t> frame(n*n);
        for(bool coat:{false,true}){
            Motion m;
            m.reset(300,340,n);
            for(int i=0;i<(n==256?54:174);++i){
                double t=i/60.;
                double x=i<90?300+t*(n*.54):400+260*sin(5*t);
                double y=i<90?340:340+92*cos(5*t);
                m.step(1./60,x,y,n,n*.67,1,60,0,0,0);
                drawSoftware(frame.data(),n,m.pose,coat);
            }
        }
    }
}
