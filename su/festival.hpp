#pragma once
// Local civil days. Jan/Feb ordinals are independent of leap years.
// Rebuild with [Globalization.ChineseLunisolarCalendar]::new().ToDateTime(year,1,1,0,0,0,0).DayOfYear
namespace festival {
constexpr int christmas=6, qipao=7;
constexpr unsigned char firstDay[]={
    36,24,43,32,22,40,29,49,38,26,45,34,23,41,31,50,39,28,47,36,
    25,43,32,22,41,29,48,37,26,44,34,23,42,31,50,39,28,46,35,24,
    43,32,22,41,30,48,37,26,45,33,23,42,32,50,39,28,46,35,24,43,
    33,21,40,29,48,36,26,45,34,23,42,31,50,38,27,46,36,24,43,33,
    22,40,29,48,37,26,45,34,24,41,30,49,38,27,46,36,25,43,32,21,40
};
static_assert(sizeof(firstDay)==101);
enum Day { Normal, Christmas, NewYear };
constexpr Day occasion(int year,int month,int day){
    if(month==12&&day==25)return Christmas;
    if(unsigned(year-2000)<sizeof(firstDay)&&(month==1||month==2)&&
        firstDay[year-2000]==(month-1)*31+day)return NewYear;
    return Normal;
}
struct Wardrobe {
    // Persist a regular outfit and a dated choice separately. An old 6
    // represented a Christmas default. No old profile can bypass the date.
    int everyday=0,autoNoel=1,overrideDate=0,overrideLook=0;
    int outfit=0,date=0;
    Day occasionToday=Normal;
    bool snowcap()const{return occasionToday==Christmas;}
    bool allowed(int id)const{return id>=0&&id<=qipao&&(id!=christmas||snowcap());}
    void day(int y,int m,int d){
        date=y*10000+m*100+d;
        occasionToday=occasion(y,m,d);
        if(everyday==christmas){everyday=0;autoNoel=1;}
        outfit=occasionToday==NewYear?qipao:snowcap()&&autoNoel?christmas:everyday;
        if(occasionToday!=Normal&&date==overrideDate&&allowed(overrideLook))outfit=overrideLook;
    }
    bool selectOutfit(int id){
        if(!allowed(id))return false;
        if(occasionToday==Normal){everyday=id;autoNoel=0;}
        else {overrideDate=date;overrideLook=id;}
        outfit=id;return true;
    }
    int nextOutfit()const{
        int next=(outfit+1)%(qipao+1);
        return allowed(next)?next:qipao;
    }
};
} // namespace festival
