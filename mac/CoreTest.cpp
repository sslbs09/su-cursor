#include "ParityTest.hpp"
#include <cassert>
#include <cstdio>
using namespace macfox;
#include <fstream>
#include "Version.hpp"
#include "Support.hpp"
static void checkSupport(){
    Journal j;
    j.restore("1700000000 5\n1700000001 23 private\n1700000002 999\n");
    assert(j.size==1&&j.format(true)=="2023-11-14T22:13:20Z  model.rejected\n");
    for(int i=0;i<100;i++)j.add(1700000000+i,Event::UpToDate);
    auto bytes=j.format(false);
    Journal roundtrip;roundtrip.restore(bytes);
    assert(roundtrip.size==Journal::limit&&roundtrip.format(true)==j.format(true));
    assert(roundtrip.records[0].when==1700000020);
    assert(!reminderDue(false,false,500000,0)&&!reminderDue(true,true,500000,0));
    assert(reminderDue(true,false,500000,0)&&!reminderDue(true,false,500000,413601));
    assert(reminderDue(true,false,500000,413600));
}
#ifdef __APPLE__
#include "Shelf.hpp"
#include <cstdlib>
static void checkFiles(const char* luna,const char* lily){
    char path[]="./models.XXXXXX";
    assert(mkdtemp(path));
    auto names=[](const std::string& s){return !s.empty();};
    Shelf first(path,names);
    assert(first.importFile(luna)==0&&first.importFile(luna)==0&&first.importFile(lily)==1);
    Shelf again(path,names);
    again.load();
    assert(again.items[0]&&again.items[0]->fox&&again.items[1]&&!again.items[1]->fox&&!again.items[2]);
    const auto link=again.path(2);
    assert(symlink(luna,link.c_str())==0);
    assert(again.importFile(link.c_str())==Shelf::Invalid);
    assert(!unlink(link.c_str()));
    for(int i=0;i<2;i++)assert(!unlink(again.path(i).c_str()));
    assert(!rmdir(path));
}
#endif
int main(int argc,char** argv){
    checkSupport();
    parityChecks();
    Player test;
    auto& w=test.wardrobe;
    w.day(2027,2,6);assert(w.outfit==7&&!w.allowed(6));
    w.day(2026,12,24);assert(w.selectOutfit(1)&&!w.selectOutfit(6));
    w.day(2026,12,25);assert(w.snowcap()&&w.outfit==1&&w.selectOutfit(6));
    w.day(2026,12,26);assert(!w.snowcap()&&w.outfit==1);
    Renderer worker;Frame f;
    int frames=0;
    for(int slot=0;slot<8;slot++){
        Player p;
        p.wardrobe.day(2026,12,slot==6?25:24);assert(p.wardrobe.selectOutfit(slot));
        double maxRun=0,maxWalk=0;bool left=false,right=false;
        for(int j=0;j<780;j++){
            if(j==350||j==550)p.gesture(j==350?Sequence::One:Sequence::Two);
            auto pose=p.step(1./60.,j<90?j*.7:j<180?63+(j-90)*6.:j<270?603-(j-180)*6.:63.,125.,j==311?1:j==314?2:0,80);
            maxRun=std::max(maxRun,pose.run);maxWalk=std::max(maxWalk,pose.walk);
            assert(std::isfinite(p.motion.x)&&std::isfinite(p.motion.y));
            left|=pose.left>.1;right|=pose.right>.1;
            if(j%65)continue;
            int n=j%2?160:80;
            worker.post(pose,slot,n);
            int loops=0;
            while(!worker.read(f)){assert(++loops<3000);std::this_thread::sleep_for(std::chrono::milliseconds(1));}
            assert(f.width==n&&f.slot==slot&&f.snow==(slot==6));
            int shown=0;
            for(auto pix:f.pixels){auto a=pix>>24;shown+=a>0;
                assert((pix&255)<=a&&((pix>>8)&255)<=a&&((pix>>16)&255)<=a);}
            assert(shown>n*n/100&&shown<n*n*9/10);frames++;
        }
        assert(maxRun>.85&&maxWalk>.9&&left&&right);
    }
    for(int k=Sequence::Nuzzle;k<=Sequence::Belly;k++){
        for(int dir:{-1,1}){
            Player p;
            p.wardrobe.day(2026,12,24);
            p.wardrobe.selectOutfit(1);
            p.gesture(k);
            double peak=0,rub=0,locked=0,cursor=dir*50;
            for(int j=0;j<285;j++){
                if(j<18)cursor+=dir;
                const double x=cursor+(k==Sequence::Belly&&j>175?(j%8-4)*.8:0);
                auto pose=p.step(1./60,x,-260,0,112,224,-150.,150.);
                if(j<=25)assert(!p.life.cue);
                assert(std::isfinite(p.cx)&&std::isfinite(p.cy));
                peak=std::max(peak,pose.contact);rub=std::max(rub,pose.petInput);
                if(pose.contact>.99){
                    auto target=pet3d::Cub::mouthTarget(pose);
                    auto f=112./pose.projectionSpan(224);
                    if(std::hypot(p.cx+target.x*f-cursor,p.cy-target.y*f+260)<1)locked++;
                }
                if(j==115){
                    worker.post(pose,1,224,105);
                    for(int i=0;!worker.read(f);i++){assert(i<3000);std::this_thread::sleep_for(std::chrono::milliseconds(1));}
                    assert(!f.pack&&f.generation==105&&f.pixels.size()==224*224);frames++;
                }
            }
            assert(peak>.99&&locked>3);
            if(k==Sequence::Belly)assert(rub>.15);
            for(int i=0;i<30;i++)p.step(1./60,600,-100,0,112);
            assert(!Sequence::atCursor(p.life.cue));
        }
    }
    Version current{},other{};
    assert(releaseNumber("1.0",current)&&releaseNumber("v1.0.0",other)&&other==current);
    assert(releaseNumber("v1.0.1",other)&&other>current);
    assert(releaseNumber("1.2",current)&&releaseNumber("v1.10",other)&&other>current);
    for(auto bad:{"","1.2.3-beta","v1..2","v1","v1.0.","v1.0-rc","v1.2.3.4","x2.3.4","999999999999.2.0"})assert(!releaseNumber(bad,other));
    assert(argc==3);
#ifdef __APPLE__
    checkFiles(argv[1],argv[2]);
#endif
    for(int i=1;i<argc;i++){
        std::ifstream input(argv[i],std::ios::binary);assert(input);
        std::string raw((std::istreambuf_iterator<char>(input)),{});
        unsigned line=0;
        Player p;
        p.pack=FoxPack::parse(raw,line);
        assert(p.pack&&p.pack->fox==(i==1));
        auto pose=p.step(1./60,400,-120,0,160,320);
        worker.post(pose,p.slot(),320,501+i);
        for(int j=0;!worker.read(f);j++){assert(j<5000);std::this_thread::sleep_for(std::chrono::milliseconds(1));}
        assert(f.generation==501u+i&&f.pack==p.pack&&f.width==320);
        assert(std::count_if(f.pixels.begin(),f.pixels.end(),[](auto v){return (v>>24)>0;})>1024);
        frames++;
    }
    printf("PASS 6240 outfit ticks, %d RGBA frames, 8 looks, 5 contact gestures on both sides, release, holiday rules, versions and 2 packs\n",frames);
}
