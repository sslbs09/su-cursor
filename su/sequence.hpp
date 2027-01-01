#pragma once
#include "life.hpp"
#include "wardrobe.hpp"

// Outside the base list: the same two buttons follow the current outfit.
// Only the linked host can enqueue a calendar cue.
struct Sequence {
    enum { One=Life::Last, Two, Birthday, Anniversary, Festival, Nuzzle, Cheek, Boop, Hug, Belly, Limit };
    static bool atCursor(int k){return k>=Nuzzle&&k<Limit;}
    static double span(int cue,int slot){
        if(cue==Cheek)return 3.34;
        if(cue==Boop)return 2.46;
        if(cue==Hug)return 5.18;
        if(cue==Belly)return 6.50;
        if(cue==Nuzzle)return 3.72;
        if(cue==One||cue==Two)return wardrobe::span(slot,cue-One);
        return cue>=Birthday&&cue<=Festival ? (cue==Birthday?3.36:2.85) : Life::span(cue);
    }
    static void start(Life& a,int cue,int slot,double t,bool manual){
        a.play(cue,t,manual);a.duration=span(cue,slot);
    }
    // Celebrate with a double bow, a slow paw salute, or a little bound.
    // No date, name or personal information is present on the native side.
    static void celebrate(Pose& p,int k,double u,double weight){
        if(u<=0||u>=1)return;
        const double s=p.side,t=u*Life::tau;
        const double alpha=weight*Life::ease(u/.17)*Life::ease((1-u)/.18);
        auto mix=[&](double& value,double desired){value+=(desired-value)*alpha;};
        auto beat=[&](double at,double w){return Life::beat(u,at,w);};
        mix(p.sleep,0);mix(p.lie,0);mix(p.nest,0);mix(p.stretch,0);
        mix(p.curious,0);mix(p.rock,0);mix(p.sit,0);mix(p.greet,0);mix(p.wave,0);
        mix(p.headYaw,.13*s*std::sin(t));mix(p.ear,.64*std::sin(3*t));
        mix(p.tail,.84*std::sin(3*t-.71));mix(p.cape,.63*beat(.6,.36));
        if(k==Birthday){
            double bow=beat(.27,.137)+.83*beat(.52,.13);
            mix(p.pitch,.145-.34*bow);mix(p.blink,.92*bow);
            mix(p.roll,.126*s*beat(.77,.18));mix(p.bob,-.9*bow);
            mix(p.left,.71*beat(.715,.121));mix(p.right,.67*beat(.794,.11));
        }else if(k==Anniversary){
            mix(p.sit,.75);mix(p.greet,.85*Life::ease((u-.2)/.19)*Life::ease((.87-u)/.16));
            mix(p.wave,.45+.42*std::cos(3*t));mix(p.pitch,.1*std::sin(t));
            mix(p.roll,-s*.11);mix(p.blink,beat(.68,.17));
        }else{
            double bounce=beat(.36,.13)+.83*beat(.69,.14);
            mix(p.pitch,.16*bounce);mix(p.blink,.8*beat(.52,.09));
            mix(p.bob,.81*bounce);mix(p.hop,.086*bounce);
            mix(p.left,.4*bounce);mix(p.right,.4*bounce);
        }
    }
    // A playful snap, a brief startled pause, then two separate checking licks.
    // Contact drives only the pet window. The pointer and tracking spring stay live.
    static void nuzzle(Pose& p,double u,int sign,double weight){
        if(u<=0||u>=1)return;
        const double w=weight*Life::ease(u/.155)*Life::ease((1-u)/.15);
        auto mix=[&](double& a,double b){a+=(b-a)*w;};
        auto pulse=[&](double t,double width){return Life::beat(u,t,width);};
        auto span=[&](double t,double a,double b,double end){
            return Life::ease((u-t)/(a-t))*Life::ease((end-u)/(end-b));
        };
        double nip=span(.121,.184,.201,.241),jump=pulse(.302,.086);
        double worry=span(.245,.345,.446,.536),gentle=span(.405,.546,.775,.9);
        double first=span(.484,.551,.570,.626),second=span(.651,.732,.761,.825);
        double lap=first+second,press=pulse(.58,.059)+pulse(.758,.06);
        double close=span(.015,.186,.813,.994);
        double walk=.59*(span(.012,.068,.114,.20)+span(.835,.912,.934,.994));
        double aim=sign*.89;
        p.yaw+=std::remainder(aim-p.yaw,Life::tau)*w;
        mix(p.headYaw,sign*(-.193-.15*nip+.12*worry+.1*lap));
        mix(p.sit,0);mix(p.stretch,0);mix(p.lie,0);mix(p.sleep,0);mix(p.nest,0);
        mix(p.curious,0);mix(p.greet,0);mix(p.wave,0);mix(p.rock,0);
        mix(p.walk,walk);mix(p.run,0);mix(p.left,0);mix(p.right,0);
        p.phase+=w*Life::tau*(Life::ease(u/.21)+Life::ease((u-.81)/.19));
        mix(p.pounce,.89*pulse(.220,.083)+.23*lap);
        mix(p.pitch,.202+.115*nip-.042*pulse(.236,.051)+.175*jump-.035*worry+.015*lap+.091*press+.086*pulse(.86,.08));
        mix(p.roll,sign*(.068*nip+.105*worry+.015*gentle-.205*pulse(.851,.094)));
        mix(p.bob,.88*jump-.32*worry-.39*lap+.32*press);
        mix(p.ear,.68*pulse(.125,.099)-.84*jump+.51*pulse(.825,.103));
        mix(p.remorse,.34*jump+.49*worry+.30*gentle);
        mix(p.blink,.84*pulse(.235,.04)+.44*pulse(.448,.052)+.90*lap+.64*pulse(.87,.052));
        mix(p.hiss,0);mix(p.jaw,.96*nip+.485*lap);mix(p.lick,lap);
        mix(p.contact,close*(1-.29*jump-.22*worry));
        mix(p.lickReach,Life::ease((u-.242)/.11));
        mix(p.cape,.36*pulse(.266,.072));mix(p.hat,.39*jump-.23*lap);
    }
    // Positions are evaluated in normalized time, independently of render rate.
    // The face and both wrists use the same weights as the contact solver.
    static void affection(Pose& p,int k,double u,int sign,double weight){
        if(u<=0||u>=1)return;
        const double s=sign<0?-1.:1.;
        auto gate=[&](double a,double b,double c,double d){
            return Life::ease((u-a)/(b-a))*Life::ease((d-u)/(d-c));
        };
        auto beat=[&](double at,double width){return Life::beat(u,at,width);};
        double w=weight*gate(0,.164,.84,1);
        auto set=[&](double& v,double goal){v+=(goal-v)*w;};
        auto face=[&](double yaw){p.yaw+=std::remainder(s*yaw-p.yaw,Life::tau)*w;};
        const double in=gate(.008,.058,.112,.226),out=gate(.806,.884,.943,.996);
        for(auto key:{&Pose::sleep,&Pose::lie,&Pose::stretch,&Pose::greet,&Pose::wave,
                      &Pose::nest,&Pose::curious,&Pose::rock,&Pose::brake,&Pose::drag,
                      &Pose::jaw,&Pose::hiss,&Pose::lick,&Pose::wheel,&Pose::dizzy})set(p.*key,0);
        set(p.run,0);set(p.walk,.68*in+.50*out);
        set(p.left,0);set(p.right,0);
        p.phase+=w*Life::tau*(Life::ease(u/.238)+Life::ease((u-.80)/.20));
        if(k==Cheek){
            // Approach nose first, rotate into a slow cheek pass and rest
            // the side of the muzzle briefly against the hand.
            double settle=gate(.134,.32,.728,.9);
            double stroke=-.98+1.96*Life::ease((u-.248)/.292)-1.26*Life::ease((u-.606)/.149);
            double press=beat(.414,.183)+.64*beat(.701,.111);
            face(.76-.263*settle);
            set(p.cheek,s);set(p.rub,stroke);
            set(p.contact,gate(.015,.234,.762,.993));
            set(p.sit,.167*settle);set(p.pounce,.139*press);
            set(p.headYaw,s*(-.19-.335*settle-.176*stroke));
            set(p.pitch,.059+.159*stroke+.096*press+.096*beat(.829,.103));
            set(p.roll,.092+s*(.25*settle+.214*stroke-.12*beat(.815,.092)));
            set(p.bob,.36*stroke-.187*press);set(p.remorse,.25*settle);
            set(p.ear,s*(.67*beat(.202,.062)-.44*beat(.39,.101)+.52*beat(.72,.066)));
            set(p.blink,.97*gate(.236,.324,.695,.786)+.45*beat(.847,.043));
            set(p.cape,.23*press);set(p.hat,-.26*s*stroke*settle);
        }else if(k==Boop){
            // Sniff, nudge up from underneath, draw back, then a shorter tap.
            double sniff=beat(.106,.042)+.63*beat(.19,.038);
            double push=beat(.354,.122)+.76*beat(.689,.118);
            double spring=beat(.432,.109)+.56*beat(.727,.096);
            double retreat=beat(.551,.118);
            face(.997-.095*retreat);
            set(p.noseTouch,1);set(p.contact,gate(.021,.311,.76,.99)*(1-.257*retreat));
            set(p.sit,0);set(p.pounce,.693*push+.198*sniff);
            set(p.headYaw,s*(-.158-.143*retreat+.045*sniff));
            set(p.pitch,.08-.076*sniff-.127*push+.288*spring+.097*beat(.845,.092));
            set(p.roll,.104+s*(-.184*retreat+.131*spring-.126*beat(.844,.092)));
            set(p.bob,-.54*push+.378*spring);set(p.remorse,.12*push);
            set(p.ear,s*(.54*sniff-.684*spring+.433*beat(.833,.081)));
            set(p.blink,.71*beat(.407,.052)+.41*beat(.721,.054));
            set(p.hat,-.31*spring+.224*push);set(p.cape,.357*spring);
        }else if(k==Hug){
            // Place a paw, fold down between the wrists, settle the chin.
            // The forefeet stay planted while the head checks the hand.
            double down=gate(.115,.345,.80,.966);
            double gather=gate(.206,.39,.776,.903);
            double sq=beat(.436,.105)+.81*beat(.73,.086);
            double peek=beat(.586,.088);
            double rest=gate(.269,.436,.76,.866);
            double lead=gate(.092,.23,.814,.94);
            double follow=gate(.18,.319,.776,.897);
            face(.698-.242*gate(.109,.34,.791,.934));
            set(p.holding,down);set(p.clasp,gather);set(p.squeeze,sq);
            set(p.plantL,s>0?lead:follow);set(p.plantR,s>0?follow:lead);
            set(p.contact,gate(.022,.347,.765,.989));
            set(p.sit,0);set(p.lie,.826*down+.061*rest+.022*sq-.072*peek);
            set(p.stretch,.12*beat(.197,.109)+.08*beat(.87,.074));
            set(p.pounce,.07*down+.045*sq);
            set(p.headYaw,s*(-.129+.074*rest-.244*peek-.043*beat(.754,.093)));
            set(p.pitch,.053-.121*down-.081*rest-.043*sq+.242*peek+.117*beat(.872,.079));
            set(p.roll,.086*(1-down)+s*(.064*rest+.065*sq-.171*peek-.098*beat(.735,.123)));
            set(p.blink,.96*gate(.297,.408,.744,.829)*(1-.9*peek)+.357*beat(.188,.049));
            set(p.bob,.101*std::sin(3*Life::tau*u)-.13*sq);
            set(p.remorse,.122*gather+.085*sq);
            set(p.ear,s*(.47*beat(.234,.07)-.76*beat(.544,.048)+.49*beat(.82,.063)));
            set(p.cape,.19*sq);set(p.hat,-.19*sq+.13*peek);
        }else if(k==Belly){
            double lie=gate(.06,.2,.854,.972);
            double flip=gate(.133,.33,.772,.921);
            // Establish eye contact before the roll. Stay alert until a
            // real stroke arrives, then relax and look up again between rubs.
            double invite=beat(.367,.086)+.77*beat(.707,.093);
            double stroke=p.petInput<0?gate(.443,.501,.659,.739)*(.85-.15*std::cos(u*Life::tau*8)):p.petInput;
            double rub=flip*stroke;
            double ask=invite*flip*(1-rub);
            double pulse=std::sin(13*Life::tau*u);
            face(.729+.068*flip);
            set(p.sit,0);set(p.lie,.70*lie-.533*flip);
            p.rollFold=s*weight*gate(0,.091,.909,1);
            set(p.bank,s*(1.535*flip+.044*ask+.096*rub+.019*flip*std::sin(3*Life::tau*u)));
            set(p.tuck,.677*flip+.106*ask+.298*rub);set(p.kick,s*rub*pulse);
            set(p.contact,gate(.022,.328,.791,.987));
            set(p.headYaw,s*(-.13-.509*gate(.041,.158,.793,.897)-.054*flip+.034*ask+.066*rub));
            set(p.pitch,.064-.827*flip+.054*ask-.042*rub);
            set(p.roll,.097*flip+s*(-.539*flip-.108*ask+.106*rub+.082*beat(.119,.068)));
            set(p.ear,s*(.38*beat(.22,.062)-.36*beat(.412,.054)+.42*beat(.714,.06)-.28*rub));
            set(p.remorse,.076*flip);
            set(p.blink,.68*beat(.192,.045)+.96*rub+.67*beat(.88,.043));
            set(p.bob,-.23*ask+.18*rub);set(p.hat,-.32*ask);
        }
    }

    static void pose(Pose& p,int k,int slot,double u,int sign,bool manual,double weight=1.){
        if(k<One)Life::pose(p,k,u,sign,manual,weight);
        else if(k<=Two)wardrobe::pose(p,slot,k-One,u,weight);
        else if(k<=Festival)celebrate(p,k,u,weight);
        else if(k==Nuzzle)nuzzle(p,u,sign,weight);
        else if(k<Limit)affection(p,k,u,sign,weight);
    }
    int last=0,coat=-1;
    double began=-1,cut=-1,priorTime=-1;
    Pose shown{},from{};
    bool settling=false;
    void apply(Pose& p,Life& a,double now,int slot){
        const double baseYaw=p.yaw,basePhase=p.phase;
        if(coat!=slot&&a.cue>=One&&a.cue<=Two&&last==a.cue&&began==a.began){
            a.cue=0;a.manual=false;
        }
        bool changed=last!=a.cue || (a.cue&&began!=a.began);
        bool replace=last>Life::Other && now-priorTime<.24 && changed;
        if(replace){
            from=shown;cut=now;
        }
        double w=a.release<0?1.:1-Life::ease((now-a.release)/.11);
        pose(p,a.cue,slot,a.phase(now),a.sign,a.manual,w);
        // Preserve live pursuit through a change of cue. Blend yaw and gait
        // as offsets to the current motor, across the short arc at +/- pi.
        settling=cut>=0&&now-cut<.135;
        if(settling){
            double retain=1-Life::ease((now-cut)/.135);
            auto fade=[&](double& v,double prior){v+=(prior-v)*retain;};
            auto angle=[&](double& v,double prior){v+=std::remainder(prior-v,Life::tau)*retain;};
            angle(p.yaw,baseYaw+from.yaw);angle(p.phase,basePhase+from.phase);angle(p.turn,from.turn);
            for(auto key:{&Pose::headYaw,&Pose::pitch,&Pose::roll,&Pose::bob,&Pose::ear,&Pose::tail,
                &Pose::sit,&Pose::lie,&Pose::nest,&Pose::sleep,&Pose::blink,&Pose::stretch,&Pose::greet,
                &Pose::wave,&Pose::rock,&Pose::curious,&Pose::left,&Pose::right,&Pose::pounce,
                &Pose::cape,&Pose::hat,&Pose::hop,&Pose::hiss,&Pose::jaw,&Pose::lick,&Pose::remorse,&Pose::contact,&Pose::lickReach,
                &Pose::cheek,&Pose::rub,&Pose::noseTouch,&Pose::holding,&Pose::clasp,&Pose::squeeze,&Pose::plantL,&Pose::plantR,&Pose::rollFold,&Pose::bank,&Pose::tuck,&Pose::kick,&Pose::walk,&Pose::run})
                fade(p.*key,from.*key);
            if(p.sit+p.lie>.08 && from.sit+from.lie>.08)p.side=from.side;
        }
        if(a.cue>Life::Other||settling){
            shown=p;shown.yaw-=baseYaw;shown.phase-=basePhase;
        }
        last=a.cue;began=a.began;priorTime=now;coat=slot;
    }
};
static_assert(Sequence::One==24 && Sequence::Birthday==26);
