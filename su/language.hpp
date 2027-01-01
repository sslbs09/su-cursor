#pragma once
// su-cursor translations are local. Text is interpreted only as UTF-8 labels.
std::map<wstring,wstring> customWords;
int languageId=0;
const wchar_t* localText(const wchar_t* zh,const wchar_t* en,const wchar_t* ja,const wchar_t* fr,const wchar_t* es,const wchar_t* ko){
    if(languageId==6){auto it=customWords.find(en);return it==customWords.end()?en:it->second.c_str();}
    return languageId==1?en:languageId==2?ja:languageId==3?fr:languageId==4?es:languageId==7?ko:zh;
}
wstring translationFile(){return ini+L".lang.txt";}
bool readWords(const wchar_t* path){
    FILE* f=_wfopen(path,L"rb");
    if(!f)return false;
    char bytes[131073];int len=int(fread(bytes,1,sizeof(bytes),f));fclose(f);
    if(!len||len>131072)return false;
    wstring file(len,0);
    int got=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,len,file.data(),len);
    if(!got)return false;
    file.resize(got);if(file[0]==0xfeff)file.erase(0,1);
    std::wistringstream in(file);wstring line;
    std::map<wstring,wstring> words;
    while(std::getline(in,line)){
        if(line.empty()||line[0]=='#')continue;
        if(line.back()=='\r')line.pop_back();
        auto eq=line.find(L'=');
        if(eq>120||!eq||eq+1>=line.size()||line.size()>220)continue;
        words[line.substr(0,eq)]=line.substr(eq+1);
    }
    if(words.empty())return false;
    customWords.swap(words);return true;
}
// 5 (system) and 6 (custom file) are part of the persisted format.
constexpr int Korean=7;
const wchar_t* tr(const wchar_t*);
wstring windowTitle;
constexpr const wchar_t* languages[]={L"简体中文",L"English",L"日本語",L"Français",L"Español",L"跟随系统",L"自定义语言",L"한국어"};
constexpr const wchar_t* localeCode[]={L"ZH",L"EN",L"JA",L"FR",L"ES",L"—",L"⋯",L"KO"};
constexpr int localeOrder[]={0,2,Korean,1,3,4,5};
constexpr int localeCount=int(sizeof(localeOrder)/sizeof(*localeOrder));
constexpr int systemLocale(LANGID lang){
    switch(PRIMARYLANGID(lang)){
        case LANG_CHINESE:return 0;
        case LANG_JAPANESE:return 2;
        case LANG_KOREAN:return Korean;
        case LANG_FRENCH:return 3;
        case LANG_SPANISH:return 4;
        default:return 1;
    }
}
void initLanguage(){
    languageId=opt.language==5?systemLocale(GetUserDefaultUILanguage()):opt.language;
    if(languageId==6&&!readWords(translationFile().c_str()))languageId=1;
    windowTitle=wstring(L"su-cursor · ")+tr(L"随行小狐狸");
    if(panel)SetWindowTextW(panel,windowTitle.c_str());
}
const wchar_t* tr(const wchar_t* id){
    struct Entry {const wchar_t *z,*e,*j,*f,*s,*k;};
    static const Entry bank[]={
        {L"蹭蹭脸",L"Cheek rub",L"すりすり",L"Joue contre toi",L"Caricia",L"볼 비비기"},
        {L"鼻尖轻拱",L"Nose boop",L"鼻でつんつん",L"Coup de nez",L"Toque de nariz",L"코로 콕콕"},
        {L"抱住不放",L"Snug hug",L"ぎゅっとハグ",L"Gros câlin",L"Abrazo fuerte",L"꼬옥 안기"},
        {L"撒娇后贴贴",L"Cuddles after play",L"甘えた後にくっつく",L"Câlins après le jeu",L"Mimos tras jugar",L"애교 후 달라붙기"},
        {L"摸肚子",L"Belly rub",L"お腹なで",L"Gratouilles",L"Barriguita",L"배 쓰담"},
        {L"误咬后舔舔",L"Nip & lick",L"甘噛みペロ",L"Mordille",L"Mordisquito",L"살짝 물고 핥기"},
        {L"撒娇后偶尔误咬",L"Occasional nips after play",L"甘えた後に時々甘噛み",L"Mordiller parfois après le jeu",L"Mordisquitos tras jugar",L"애교 후 가끔 살짝 물기"},
        {L"凶凶哈气",L"Hiss",L"シャーッ",L"Feuler",L"Bufar",L"하악질"},
        {L"连点哈气",L"Rapid-click hiss",L"連打で威嚇",L"Clics et souffle",L"Bufar al pulsar",L"연타 시 하악질"},
        {L"连点四次后停手触发，移动鼠标可打断",L"Click four times, then stop. Move to cancel.",L"4連打して止めると威嚇。マウス移動で中断",L"Quatre clics puis une pause. Bouger pour arrêter.",L"Cuatro clics y una pausa. Mueve para cancelar.",L"네 번 클릭하고 멈추세요. 마우스를 움직이면 취소돼요."},
#include "strings.hpp"
    };
    for(auto& r:bank)if(!wcscmp(r.z,id))return localText(r.z,r.e,r.j,r.f,r.s,r.k);
    return id;
}
const wchar_t* signatures[][2]={{L"把脉",L"安心礼"},{L"抖雪",L"暖爪"},{L"拨水",L"踏浪"},{L"潜伏",L"警戒"},{L"搜救",L"报平安"},{L"指挥",L"谢幕"},{L"听铃",L"平安巡诊"},{L"拜年",L"逗玉坠"}};
static_assert(sizeof(signatures)/sizeof(*signatures)==LastOutfit-FirstOutfit+1);
constexpr int closeMoves[]={Sequence::Cheek,Sequence::Boop,Sequence::Hug,Sequence::Belly,Sequence::Nuzzle};
const wchar_t* closeName(int k){
    switch(k){
    case Sequence::Cheek:return tr(L"蹭蹭脸");
    case Sequence::Boop:return tr(L"鼻尖轻拱");
    case Sequence::Belly:return tr(L"摸肚子");
    case Sequence::Hug:return tr(L"抱住不放");
    case Sequence::Nuzzle:return tr(L"误咬后舔舔");
    default:return L"";
    }
}
const wchar_t* moves[]={L"待机",L"左爪",L"右爪",L"轻晃撒娇",L"晃晕跌坐",L"陪你等待",L"小声应答",L"双拍治疗",L"提醒休息",L"抖落细雪",L"滚轮翻身",L"听声扑雪",L"追尾巴",L"嗅嗅风",L"整理耳帽",L"走路",L"奔跑",L"坐下",L"伸懒腰",L"睡觉",L"醒来",L"双爪",L"拖拽",L"凶凶哈气"};
static_assert(sizeof(moves)/sizeof(moves[0])==Life::Last);
const wchar_t* things[]={L"收起",L"毛线球",L"小老鼠",L"羽毛",L"小鱼",L"随机"};
const wchar_t* powers[]={L"经典",L"闪电",L"火花",L"冰晶",L"冲击波",L"残影",L"星尘"};
