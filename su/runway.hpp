#pragma once
// A preview cursor only. It never calls selectOutfit(), act() or save().
struct Runway {
    static constexpr int command=890;
    int look=-1,variant=0,first=0;
    double started=0;
    bool active()const{return look>=0;}
    int outfit()const{return active()?look:opt.outfit;}
    int cue()const{return Sequence::One+variant;}
    void stop(){look=-1;}
    static constexpr int base=900;
    static bool numbered(int id){return id>=base&&id<base+FoxStyle::outfitCount*2;}
    void pick(int slot,int act,double t){
        if(!active()||!opt.allowed(slot))return;
        first=look=slot;variant=act;started=t;
    }
    void toggle(double t){
        if(active()){stop();return;}
        first=look=opt.outfit;variant=0;started=t;
    }
    bool update(double t){
        if(!active())return false;
        if(opt.allowed(look)&&t-started<Sequence::span(cue(),look)+.86)return false;
        do{
            look=(look+1)%FoxStyle::outfitCount;
            if(look==first)variant^=1;
        }while(!opt.allowed(look));
        started=t;
        return true;
    }
    double phase(double t)const{
        return std::clamp((t-started-.35)/Sequence::span(cue(),look),0.,1.);
    }
    double yaw(double t)const{
        const double u=Life::ease(std::clamp((t-started)/(Sequence::span(cue(),look)+.86),0.,1.));
        const double side=(variant^(look==4))?1.:-1.;
        return side*(1.46-1.23*u);
    }
} runway;
