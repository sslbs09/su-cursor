#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>
struct CueAudio {
    static void make(std::vector<unsigned char>& b,int k,int gain){
        constexpr int rate=22050;
        constexpr double lengths[]={.073,.112,.49,.28,.21,.17};
        int samples=int(rate*lengths[k]);
        b.resize(44+2*samples);
        auto put=[&](int i,unsigned v,int n=4){for(int j=0;j<n;j++)b[i+j]=unsigned(v>>(8*j))&255;};
        memcpy(b.data(),"RIFF....WAVEfmt ",16);
        put(4,36+samples*2);put(16,16);put(20,1,2);put(22,1,2);put(24,rate);
        put(28,rate*2);put(32,2,2);put(34,16,2);memcpy(b.data()+36,"data",4);put(40,2*samples);
        unsigned seed=823095;
        double phi=0,low=0;
        for(int i=0;i<samples;i++){
            double u=double(i)/samples,t=double(i)/rate;
            seed=seed*1664525u+1013904223u;
            double white=(seed>>16)/32768.-1;low+=.31*(white-low);
            double x=0;
            if(k<2)x=(.77*std::sin(6.283*t*((k?380:520)-u*160))+.42*low)*std::exp(-u*6);
            if(k==2)x=(.36*std::sin(6.283*t*96)+low)*(.47+.46*std::sin(t*147))*std::sin(u*3.14159);
            if(k==3)x=(.5*low+.32*std::sin(t*613))*std::exp(-u*5);
            if(k==4){phi+=6.283*(550+490*std::sin(u*3.78))/rate;x=(.44*std::sin(phi)+.11*std::sin(2*phi)+.15*low)*std::sin(u*3.14159);}
            if(k==5)x=low*std::sin(u*3.14159);
            double env=std::min(1.,i/54.)*std::min(1.,(samples-i)/132.);
            put(44+i*2,int(x*env*gain*196),2);
        }
    }
};
