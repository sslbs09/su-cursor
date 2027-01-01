#pragma once
#include "pose.hpp"
#include <algorithm>
#include <cmath>

// The host owns the clock and the input pose. All curves are sampled from u,
// so interruption, a reverse seek or a different display rate cannot leave
// a paw, hat or shoulder in a previous action.
namespace wardrobe {
inline double span(int outfit,int variant){
    constexpr double seconds[][2]={
        {2.42,2.18},{1.90,2.56},{2.32,2.12},
        {2.70,2.36},{2.58,2.22},{2.68,2.48},{2.26,2.8},{2.48,2.16}
    };
    return unsigned(outfit)<sizeof(seconds)/sizeof(*seconds) && unsigned(variant)<2 ? seconds[outfit][variant] : 0.;
}

inline void pose(Pose& p,int outfit,int variant,double u,double weight){
    if(!span(outfit,variant) || !(u>0 && u<1 && weight>0))return;
    auto ease=[](double t){
        t=std::clamp(t,0.,1.);
        return t*t*(3-2*t);
    };
    auto rise=[&](double a,double b){return ease((u-a)/(b-a));};
    auto hold=[&](double a,double b,double c,double d){
        return rise(a,b)*(1-rise(c,d));
    };
    auto beat=[&](double at,double half){return ease(1-std::abs(u-at)/half);};
    // Give a live click or moving foot priority, without rotating the fox,
    // advancing its phase or blending away contact with the desktop.
    double input=std::max({p.left,p.right,p.drag,p.walk,p.dizzy,p.hiss});
    double mix=std::min(1.,weight)*hold(0,.17,.82,1)*(1-ease(input*1.42));
    if(mix<=0)return;
    const double a=6.283185307179586*u,s=p.side;
    Pose q;
    switch(outfit*2+variant){
    case 0:{ // Pulse check: cock one ear, hold a paw still, feel two beats.
        double feel=hold(.11,.29,.68,.83);
        double pulse=beat(.39,.069)+.84*beat(.602,.064);
        q.curious=.88*feel;
        q.headYaw=s*(.18*feel-.13*beat(.81,.16));
        q.roll=s*(-.194*beat(.22,.16)+.078*pulse);
        q.pitch=-.125*feel-.094*pulse+.166*beat(.82,.14);
        q.ear=s*(.78*beat(.16,.105)+.52*pulse-.49*beat(.78,.13));
        q.cape=.31*feel+.21*pulse;
        q.tail=-.37*feel+.73*beat(.81,.16);
        q.blink=.85*beat(.72,.052);
        break;}
    case 1:{ // Reassure: a slow reach, a soft double pat and a nod.
        double pat=beat(.37,.117)+.78*beat(.57,.093);
        double arm=hold(.085,.28,.61,.79);
        (s>0?q.left:q.right)=.74*arm-.28*pat;
        q.pounce=.3*pat;q.bob=.36*beat(.21,.13)-.49*pat;
        q.headYaw=-s*.112*arm;q.roll=-s*.134*arm;
        q.pitch=.114*arm-.217*beat(.76,.14);
        q.blink=.92*beat(.763,.099);q.ear=.36*s*beat(.84,.088);
        q.tail=.66*std::sin(1.76*a-.92);q.cape=.57*arm+.19*pat;
        break;}
    case 2:{ // Snow shake: cap follows the head, then settles on its own.
        double rattle=hold(.1,.23,.54,.76);
        double wave=4.22*a;
        q.roll=s*.198*rattle*std::sin(wave);
        q.headYaw=-s*.26*rattle*std::sin(wave-.54);
        q.hat=s*(.86*rattle*std::sin(wave-1.12)+.39*beat(.803,.074));
        q.ear=-s*.82*rattle*std::sin(wave-1.67);
        q.tail=.64*rattle*std::sin(wave-2.13);
        q.pitch=-.163*beat(.159,.115)+.117*beat(.78,.135);
        q.blink=.947*rattle;q.bob=.39*rattle*std::sin(wave+.22);
        q.cape=.33*rattle;
        break;}
    case 3:{ // Warm paws: bring each cuff up, tuck the chin and breathe.
        double paws=hold(.16,.34,.68,.8);
        double puff=beat(.444,.124)+.89*beat(.628,.105);
        q.sit=.75;
        q.left=.49*paws+.14*beat(.343,.093);
        q.right=.49*paws+.14*beat(.567,.093);
        q.pitch=-.218*paws+.062*puff;q.roll=s*.092*std::sin(a);
        q.ear=-s*.33*puff;q.hat=.37*std::sin(2*a-.69)*paws;
        q.bob=.58*puff-.27*paws;q.blink=.79*puff;
        q.tail=-.44*std::cos(a);
        break;}
    case 4:{ // Paddle: load the opposite shoulder ahead of each stroke.
        double first=beat(.213,.156)+.91*beat(.569,.154);
        double second=beat(.39,.158)+.84*beat(.748,.156);
        q.left=.69*(s>0?first:second);
        q.right=.69*(s>0?second:first);
        q.roll=s*.153*(first-second);q.headYaw=-q.roll*.9;
        q.pitch=.095-.12*(first+second);
        q.bob=.49*std::sin(2.82*a+.21);
        q.cape=.26+.59*(first+second);q.hat=.68*std::sin(2.82*a-1.16);
        q.tail=.8*std::sin(1.43*a-1.36);q.ear=.41*q.hat;
        break;}
    case 5:{ // Surf: brace, ride two crests, let the bow lag the landing.
        double crest=beat(.323,.165)+.73*beat(.697,.154);
        double land=beat(.49,.112)+.74*beat(.828,.099);
        q.rock=.49*beat(.134,.116)+.73*land;
        q.bob=.81*crest-.57*land;
        q.left=.58*crest;q.right=.58*crest;
        q.pitch=.177*crest-.132*land;q.roll=-s*.133*std::sin(1.53*a);
        q.tail=-.76*std::sin(2.62*a-.23);
        q.cape=.85*crest+.1*land;q.hat=.9*std::sin(2.62*a-.86);
        q.ear=-.53*land;q.blink=.88*beat(.486,.055);
        break;}
    case 6:{ // Stalk: melt into cover, freeze, then peek over the grass.
        double low=hold(.06,.31,.56,.777);
        double peek=beat(.798,.154);
        q.lie=.61*low;q.pounce=.63*low;
        q.curious=.57*peek;
        q.pitch=-.086*low+.196*peek;
        q.headYaw=s*(-.183*low+.23*peek);
        q.ear=s*(.88*beat(.408,.069)-.71*beat(.564,.068)+.6*peek);
        q.blink=beat(.261,.061);q.tail=-.44*low+.63*peek;
        q.cape=.44*beat(.235,.159)+.31*peek;
        break;}
    case 7:{ // Sentry: one ear leads each deliberate change of focus.
        double scan=hold(.081,.243,.339,.515)-hold(.355,.55,.697,.847);
        q.headYaw=s*.406*scan;q.roll=-s*.116*scan;
        q.pitch=.079+.102*beat(.628,.216);
        q.ear=s*(.91*beat(.126,.093)-.86*beat(.446,.107)+.54*beat(.765,.084));
        q.bob=.38*std::abs(scan);q.tail=-.51*scan;
        q.hat=.55*beat(.273,.134)-.62*beat(.579,.133);
        q.blink=.75*beat(.423,.055);
        break;}
    case 8:{ // Find a trail: three uneven sniffs, then lift into the scent.
        double nose=beat(.231,.079)+.89*beat(.389,.086)+.96*beat(.557,.094);
        double bend=hold(.06,.24,.529,.727);
        double find=beat(.766,.16);
        q.stretch=.61*bend;q.rock=.42*nose;
        q.pitch=-.113*bend-.072*nose+.19*find;
        q.headYaw=s*(.121*std::sin(1.63*a)*bend+.205*find);
        q.ear=.72*s*find-.26*s*nose;q.bob=-.36*nose;
        q.hat=.38*nose-.54*find;q.cape=.42*bend+.24*nose;
        q.tail=.65*std::sin(1.91*a-.63);
        break;}
    case 9:{ // All clear: raise one paw in a single signal, lower, confirm.
        double signal=hold(.132,.337,.504,.707);
        q.sit=.98;q.greet=.92*signal;
        q.wave=.27*signal+.55*beat(.396,.113);
        q.headYaw=-s*.101*signal;
        q.pitch=.149*signal-.172*beat(.727,.107);
        q.ear=.75*s*beat(.21,.127)-.52*s*beat(.634,.128);
        q.blink=.89*beat(.73,.064);q.roll=-s*.06*signal;
        q.hat=.59*beat(.422,.18)-.44*beat(.735,.141);
        q.tail=.76*std::sin(1.52*a-.81);q.cape=.34*signal;
        break;}
    case 10:{ // Conduct: upbeat, downbeat, rebound and a held cutoff.
        double up=beat(.273,.108)+.85*beat(.491,.105)+.96*beat(.718,.136);
        double down=beat(.372,.081)+.84*beat(.592,.085)+.53*beat(.812,.074);
        double arm=hold(.08,.219,.731,.86);
        q.sit=.76;q.greet=arm*(.653+.307*up-.19*down);
        q.wave=arm*(.186+.756*up);
        q.pitch=.097*up-.158*down;q.roll=s*.109*std::sin(2.13*a);
        q.headYaw=-s*.124*arm;
        q.bob=.4*up-.49*down;q.ear=s*(.43*up-.31*down);
        q.cape=.23*arm+.56*up;q.tail=.72*std::sin(2.25*a-1.21);
        break;}
    case 11:{ // Curtain call: hold the bow, lift the head, acknowledge.
        double bow=hold(.115,.337,.521,.745);
        double nod=beat(.791,.086);
        q.stretch=.913*bow;q.rock=.46*bow+.22*nod;
        q.pitch=.068-.256*bow-.163*nod;q.roll=s*.058*bow;
        q.blink=.93*hold(.21,.307,.547,.676);
        q.ear=-s*.38*bow+s*.67*beat(.707,.115);
        q.cape=.85*beat(.29,.192)+.46*beat(.673,.147);
        q.tail=-.63*bow+.78*beat(.751,.141);
        break;}
    case 12:{ // Test the chime, then listen. The pom settles a beat later.
        double lift=hold(.08,.27,.65,.83);
        double ring=beat(.29,.102)-.86*beat(.42,.09)+.42*beat(.53,.083);
        q.curious=.67*lift;q.roll=s*(.22*ring-.145*lift);q.pitch=-.114*lift+.142*beat(.69,.13);
        q.headYaw=s*.134*lift;q.hat=s*(.81*beat(.36,.107)-.69*beat(.485,.102));
        q.ear=s*.76*beat(.71,.11);q.bob=.29*ring;q.cape=.22*lift;
        q.blink=.83*beat(.306,.059);break;}
    case 13:{ // A house call: offer the paw, take two readings and nod.
        double offer=hold(.08,.33,.64,.85);
        double pulse=beat(.39,.068)+.85*beat(.566,.072);
        q.sit=.78*hold(.04,.23,.75,.95);q.greet=.71*offer;q.wave=.28*offer+.39*pulse;
        q.roll=-s*.098*offer;q.headYaw=s*.093*offer;
        q.pitch=.116*offer-.226*beat(.76,.127);q.blink=.92*beat(.765,.117);
        q.ear=-s*.41*pulse;q.cape=.27*offer;q.hat=.44*beat(.823,.076);break;}
    case 14:{ // New Year greeting, paws together with two short nods.
        double paws=hold(.09,.264,.685,.85);
        double bow=beat(.375,.105)+.78*beat(.605,.104);
        q.sit=.92*hold(.02,.21,.78,.95);
        q.left=q.right=.62*paws-.17*bow;q.pitch=.09*paws-.241*bow;
        q.blink=.9*bow;q.ear=s*.44*beat(.72,.107);q.bob=-.41*bow;
        q.hat=.54*beat(.43,.101)-.4*beat(.68,.108);q.cape=.29*bow;break;}
    case 15:{ // Notice the swinging jade drop, listen, then lift a paw.
        double lean=hold(.12,.31,.48,.7),offer=beat(.715,.17);
        q.headYaw=-s*(.176*lean-.108*offer);q.roll=s*(.21*lean-.14*offer);
        q.curious=.58*lean;q.pitch=-.124*lean+.113*offer;
        q.ear=s*.75*beat(.492,.13);q.hat=.8*std::sin(a*2.3);
        (s>0?q.left:q.right)=.66*offer;q.blink=.76*beat(.835,.08);break;}
    }
    // Use one weight for the entire stance partition and both arms.
    auto blend=[&](double& v,double target){v+=(target-v)*mix;};
    blend(p.sit,q.sit);blend(p.stretch,q.stretch);blend(p.lie,q.lie);
    blend(p.sleep,0);blend(p.nest,0);blend(p.curious,q.curious);
    blend(p.greet,q.greet);blend(p.wave,q.wave);blend(p.rock,q.rock);
    blend(p.left,q.left);blend(p.right,q.right);blend(p.pounce,q.pounce);
    blend(p.headYaw,q.headYaw);blend(p.pitch,q.pitch);blend(p.roll,q.roll);
    blend(p.ear,q.ear);blend(p.bob,q.bob);blend(p.tail,q.tail);
    blend(p.cape,q.cape);blend(p.hat,q.hat);
    p.blink=std::max(p.blink,q.blink*mix);
}
} // namespace wardrobe
