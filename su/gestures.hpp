#pragma once
// Preview commands are deliberately separate from host and calendar events.
struct Gesture {int cue;const wchar_t* label;};
inline Gesture gesture(int i){
    const Gesture all[]={
        {Life::Tap,localText(L"单击左键",L"Left click",L"左クリック",L"Clic gauche",L"Clic izquierdo",L"왼쪽 클릭")},
        {Life::Other,localText(L"单击右键",L"Right click",L"右クリック",L"Clic droit",L"Clic derecho",L"오른쪽 클릭")},
        {Life::Both,localText(L"按下中键",L"Middle click",L"中央クリック",L"Clic central",L"Clic central",L"휠 버튼 클릭")},
        {Life::Pull,localText(L"按住左键拖动",L"Hold and drag",L"左ドラッグ",L"Cliquer et glisser",L"Mantén y arrastra",L"왼쪽 버튼으로 끌기")},
        {Life::Roll,localText(L"上下滚动",L"Scroll wheel",L"スクロール",L"Molette",L"Rueda del ratón",L"휠 위아래로 돌리기")},
        {Life::Purr,localText(L"轻轻左右移动",L"Slow wiggle",L"左右になでる",L"Petit va-et-vient",L"Mueve con suavidad",L"좌우로 살살 흔들기")},
        {Life::Tumble,localText(L"快速大幅折返",L"Shake quickly",L"素早く振る",L"Secouer vite",L"Agita rápido",L"크고 빠르게 흔들기")},
        {Life::Hiss,localText(L"原地连点四次",L"Click four times",L"その場で4回",L"Quatre clics",L"Cuatro clics",L"제자리에서 네 번 클릭")},
        {Life::Wait,localText(L"指针忙碌",L"Busy cursor",L"待機中のポインター",L"Curseur occupé",L"Cursor ocupado",L"커서 로딩 중")},
        {Life::Voice,localText(L"调整系统音量",L"System volume",L"音量を変更",L"Volume système",L"Volumen del sistema",L"시스템 음량 조절")},
        {Life::Sleep,localText(L"长时间静止",L"Stay idle",L"しばらく待つ",L"Repos prolongé",L"Espera sin mover",L"오래 멈춰 있기")},
        {Sequence::Birthday,localText(L"联动 · 生日",L"Linked birthday",L"連携・誕生日",L"Anniversaire lié",L"Cumpleaños vinculado",L"연동 · 생일")},
        {Sequence::Anniversary,localText(L"联动 · 纪念日",L"Anniversary",L"連携・記念日",L"Date spéciale",L"Aniversario",L"연동 · 기념일")},
        {Sequence::Festival,localText(L"联动 · 节日",L"Holiday",L"連携・祝日",L"Fête",L"Festivo",L"연동 · 명절")}
    };
    return all[i];
}
inline const wchar_t* response(int k){
    if(k==Sequence::Birthday)return localText(L"庆生",L"Birthday",L"お祝い",L"Vœux",L"Fiesta",L"생일 축하");
    if(k==Sequence::Anniversary)return localText(L"致意",L"Salute",L"ご挨拶",L"Salut",L"Saludo",L"인사");
    if(k==Sequence::Festival)return localText(L"欢跃",L"Hop",L"ジャンプ",L"Saut",L"Salto",L"기쁨의 점프");
    return tr(moves[k]);
}
inline bool gestureOn(int k){
    switch(k){
        case Life::Roll:return opt.roll;
        case Life::Hiss:return opt.hiss;
        case Life::Wait:return opt.wait;
        case Life::Voice:return opt.respond;
        case Life::Sleep:return opt.naps;
        default:return k<Sequence::Birthday||(opt.special&&parent);
    }
}
