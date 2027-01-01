#pragma once
#include "Player.hpp"
#include <cassert>
namespace macfox {
inline void parityChecks(){
    Link link;
    std::vector<int> parsed;
    for(char ch:std::string("settings\npause\r\nresume\nxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxquit\nwrong\nbirthday\nanniversary\nfestival\nquit\n"))
        if(auto cmd=link.feed(ch))parsed.push_back(cmd);
    assert((parsed==std::vector<int>{Link::Open,Link::Pause,Link::Resume,Link::Birthday,Link::Anniversary,Link::Festival,Link::Quit}));
    link.queue(Link::Birthday,0);link.queue(Link::Birthday,1);
    link.queue(Link::Anniversary,0);link.queue(Link::Festival,0);
    assert(link.pop(2)==1&&link.pop(2)==2&&link.pop(2)==3&&link.pop(2)==0);
    link.queue(Link::Festival,2);assert(!link.pop(62));
    for(int i=0;i<3;i++){
        Player linked;linked.autoToy=0;
        linked.link.queue(Link::Request(Link::Birthday+i),0);
        for(int j=0;j<12;j++)linked.step(1./60,400,-300,1,80);
        assert(linked.life.cue!=Sequence::Birthday+i);
        bool played=false;
        for(int j=0;j<186;j++){
            linked.step(1./60,400,-300,0,80);
            played|=linked.life.cue==Sequence::Birthday+i;
        }
        assert(played);
    }
    std::puts("PASS parent commands, framing, expiry, deferred birthday / anniversary / festival");
    Player p;
    p.wardrobe.day(2027,4,17);p.wardrobe.selectOutfit(1);
    p.each([&](const char* key,int& dst,int lo,int hi){
        auto old=dst;
        assert(!p.set(key,lo-1)&&!p.set(key,hi+1)&&dst==old);
        assert(p.set(key,hi)&&p.set(key,lo)&&p.set(key,old));
    });
    assert(!p.set("nonexistent",1));
    auto& book=p.looks.book;
    assert(p.looks.edit(9,109)&&book.current==6&&book.cards[0].look.value[1]==100);
    assert(!p.looks.edit(9,110)&&!p.looks.edit(-1,1));
    book.cards[6].title=L"Su 1";book.cards[6].phrase=L"Hello";
    auto raw=StyleBook::encode(book.cards[6]);
    assert(book.append(raw)&&book.current==7&&book.cards[7].phrase==L"Hello");
    book.erase();assert(book.count==7);
    while(book.duplicate()){}
    assert(book.count==30&&book.current==29&&!book.duplicate());
    PaintSet sea;
    assert(sea.decode("SUCOLOR 1\nfur=#91CBD4\near=#FFDDDC\nshadow=#527391\nhighlight=#D8FBFF\n"));
    assert(!sea.decode("SUCOLOR 1\nfur=#111111\n"));
    auto c=sea.encode();assert(sea.decode(c)&&c==sea.encode());
    p.looks.coats[1]=sea;p.colorMode=2;
    assert(p.looks.style(1,p).rgb[0]==0x91cbd4&&p.looks.style(4,p).rgb[0]!=0x91cbd4);
    p.looks.coats[8]=sea;p.colorMode=1;assert(p.looks.style(4,p).rgb[0]==0x91cbd4);
    Stage stage;stage.tour(1,0);int visited=0;
    for(int i=0;i<500;i++){
        Overlay o;int slot=0;
        stage.sample(i*.15,192,p.wardrobe,p,p.looks,{},o,slot);
        assert(slot!=6&&p.wardrobe.outfit==1);visited|=1<<slot;
    }
    assert(visited==191);
    std::vector<uint32_t> img;toyart::Canvas painter;
    int count=0;
    for(int n:{32,80,160})for(int scale:{35,55,100})for(int k=1;k<=5;k++){
        Player a;
        a.autoToy=0;a.toySize=scale;a.toss(k);
        int drawn=0;double moved=0;
        for(int i=0;i<238;i++){
            auto pose=a.step(1./60,220.,-320.,0,n,2*n,-940,930,-680,0);
            auto frame=a.toys.snapshot();
            assert(std::isfinite(a.cx)&&std::isfinite(a.cy));
            if(i<13){assert(!frame.kind);continue;}
            assert(frame.kind>=1&&frame.kind<=4&&frame.side>=12&&frame.side<=std::max(32.,n*.56+1));
            assert(frame.x>=-940+frame.side*.5&&frame.x<=930-frame.side*.5&&frame.y<0&&frame.y>=-680);
            moved=std::max(moved,pose.left+pose.right+pose.pounce+pose.sit);
            if(i%50==0){
                Toys::draw(frame,2*frame.side,painter,img);drawn=0;
                for(auto rgba:img){
                    auto alpha=rgba>>24;
                    assert((rgba&255)<=alpha&&((rgba>>8)&255)<=alpha&&((rgba>>16)&255)<=alpha);
                    drawn+=alpha!=0;
                }
                assert(drawn>int(img.size()/25)&&drawn<int(img.size()*.9));count++;
            }
        }
        assert(drawn&&(k==1||moved>.25));
        a.toss(0);assert(!a.toys.offered());
    }
    Player ball;ball.autoToy=0;ball.toss(1);
    auto step=[&](double x,double y,int buttons){
        ball.step(1./60,x,y,buttons,80,160,0,640,-480,0);return ball.toys.snapshot();
    };
    for(int j=0;j<150;j++)step(300,-240,0);
    auto b=ball.toys.snapshot();assert(b.kind==1);
    b=step(b.x,b.y,1);assert(b.held);
    for(int j=0;j<8;j++)b=step(b.x+10,b.y,1);
    auto release=step(b.x,b.y,0);assert(!release.held&&release.x>b.x);
    auto moved=step(release.x,release.y,0);assert(moved.x>release.x);
    for(int j=0;j<210;j++)b=step(100,-150,0);
    assert(step(b.x,b.y,2).kind==0);
    Player idle;idle.autoToy=3;idle.special=0;
    for(int i=0;i<800;i++)idle.step(1./60,310,-180,0,80);
    assert(idle.toys.selected()==3);
    for(int i=0;i<20;i++)idle.step(1./60,440,-210,0,80);
    assert(idle.toys.selected()==0);
    std::vector<unsigned char> wav;
    for(int i=0;i<6;i++){CueAudio::make(wav,i,60);assert(wav.size()>44&&std::memcmp(wav.data(),"RIFF",4)==0);}
    for(int k=0;k<7;k++){
        auto o=ball.overlay();o.cue=1;o.phase=.32;o.theme=k;
        img.assign(160*160,0);o.apply(img.data(),160,Pose{},1);
        assert(std::count_if(img.begin(),img.end(),[](uint32_t v){return v!=0;})>12);
    }
    std::printf("PASS 45 toy configurations, %d samples, drag / fling / dismiss, idle, gallery, palettes, runway, sound + effects\n",count);
}
}
