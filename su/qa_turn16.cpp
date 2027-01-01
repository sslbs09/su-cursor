// Deterministic replay of the 80 px reverse-and-walk path. No desktop input.
#include <motion.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
int main(){
    int missed=0;
    for(int n:{80,160,320})for(int hz:{60,120,165}){
        Motion m; m.reset(300,350,n);
        double dt=1./hz;
        for(int i=0;i<3*hz;i++)m.step(dt,300-round(i*.83*n/hz),350,n,.44*n,1,60,0,0,0);
        double last=m.x,total=0,low=1,maxStep=0,minSpeed=10,run=0;
        for(int i=1;i<=7*hz;i++){
            double x=300-round((3*hz-1)*.83*n/hz)+round(i*.42*n/hz);
            m.step(dt,x,350,n,.44*n,1,60,0,0,0);
            maxStep=std::max(maxStep,std::abs(last-m.x));last=m.x;
            if(i<=hz)continue;
            total+=m.pose.walk;low=std::min(low,m.pose.walk);run=std::max(run,m.pose.run);
            minSpeed=std::min(minSpeed,m.speedPixels()/n);
        }
        double average=total/(hz*6);
        printf("%d / %d walk %.4f min %.3f run %.3f slow %.4f step %.3f\n",n,hz,average,low,run,minSpeed,maxStep);
        if(average<.93||run>.25||maxStep>4)missed++;
    }
    Motion wheel;
    for(int i=0;i<80;i++){
        wheel.step(1./60,100,200,80,44,1,60,0,0,i%4?0:1,false);
        if(wheel.pose.wheel || wheel.act==Motion::Act::Wheel)missed++;
    }
    wheel.step(1./60,100,200,80,44,1,60,0,0,-1,true);
    if(wheel.act!=Motion::Act::Wheel)missed++;
    wheel.step(1./60,100,200,80,44,1,60,0,0,0,false);
    if(wheel.pose.wheel || wheel.act==Motion::Act::Wheel)missed++;
    printf("Turn and wheel failures %d\n",missed);
    return missed;
}