'use strict';
Object.assign(labels,{
  '帮助与反馈':['帮助与反馈','Help & feedback','ヘルプとご意見','Aide et avis','Ayuda y opinión','도움말 및 의견'],
  '导出最近日志':['导出最近日志','Export recent log','ログを書き出す','Exporter le journal','Exportar registro','최근 로그 내보내기'],
  '复制邮箱':['复制邮箱','Copy email','アドレスをコピー','Copier l’adresse','Copiar correo','이메일 복사'],
  '自制模型教程':['自制模型教程','Make a model','モデル作成ガイド','Créer un modèle','Crear un modelo','모델 제작 안내'],
  '新版提醒':['新版提醒','Update reminders','新着通知','Alertes de mise à jour','Avisos de versión','새 버전 알림'],
  '本机日志说明':[
    '遇到问题时，请写下复现步骤和发生时间。可导出最近 80 条应用事件，检查后自行发送给 Neatb。',
    'Tell Neatb what happened, when and how to reproduce it. You can export, review and send the last 80 app events yourself.',
    '発生時刻と再現手順を Neatb にお知らせください。直近 80 件のアプリ記録を書き出し、確認してから送信できます。',
    'Indiquez à Neatb l’heure et les étapes du problème. Vous pouvez exporter les 80 derniers événements, les vérifier et les envoyer vous-même.',
    'Indica a Neatb la hora y los pasos para reproducir el fallo. Puedes exportar los últimos 80 eventos, revisarlos y enviarlos tú mismo.',
    '문제가 발생한 시간과 재현 방법을 Neatb에게 알려 주세요. 최근 앱 이벤트 80건을 내보내고 검토한 뒤 직접 보낼 수 있어요.'
  ],
  '本机数据说明':[
    '设置、造型和日志保存在这台 Mac 的用户偏好中。导入的模型存放在下方目录。',
    'Settings, looks and logs stay in user preferences on this Mac. Imported models are stored here.',
    '設定、スタイル、ログはこの Mac のユーザ設定に保存されます。モデルの保存先は下記です。',
    'Réglages, styles et journal restent dans vos préférences sur ce Mac. Les modèles importés se trouvent ici.',
    'Los ajustes, estilos y registros se guardan en las preferencias de este Mac. Aquí se almacenan los modelos.',
    '설정, 스타일, 로그는 이 Mac의 사용자 환경설정에 저장돼요. 가져온 모델은 아래 폴더에 있어요.'
  ],
  '新版提醒说明':[
    '开启后，独立版启动时向 GitHub 查询版本，每 24 小时最多一次。下载前会征求你的确认。',
    'When enabled, standalone launches check GitHub at most once per 24 hours. Downloads require your approval.',
    'オンにすると単体版の起動時に 24 時間に 1 回まで GitHub で確認します。ダウンロード前に確認します。',
    'Si activé, le mode autonome consulte GitHub au démarrage, une fois par 24 h au plus. Le téléchargement nécessite votre accord.',
    'Si lo activas, el modo independiente consulta GitHub al iniciar, como máximo una vez cada 24 h. Tú confirmas la descarga.',
    '켜면 단독 실행 시 24시간에 한 번만 GitHub에서 버전을 확인해요. 다운로드 전에 승인이 필요해요.'
  ]
});
const $=id=>document.getElementById(id);
const names=['原皮','冬装','泳装','迷彩','救援','乐团','圣诞','旗袍'];
const moves=['把脉','安心礼','抖雪','暖爪','拨水','踏浪','潜伏','警戒','搜救','报平安','指挥','谢幕','听铃','平安巡诊','拜年','逗玉坠'];
const acts=['待机','左爪','右爪','轻晃撒娇','晃晕跌坐','陪你等待','小声应答','双拍治疗','提醒休息','抖落细雪','滚轮翻身','听声扑雪','追尾巴','嗅嗅风','整理耳帽','走路','奔跑','坐下','伸懒腰','睡觉','醒来','双爪','拖拽','凶凶哈气','服装专属','服装专属','庆生','致意','欢跃','误咬后舔舔','蹭蹭脸','鼻尖轻拱','抱住不放','摸肚子'];
const toys=['收起','毛线球','小老鼠','羽毛','小鱼','随机'];
const colors=['毛色','花纹','内耳','虹膜','瞳孔','鼻尖','耳饰','描边'];
const measures=['身形','头部','耳长','尾粗','毛长','眼睛','瞳孔','描边'];
const bases=['原装 · 樱粉','枫糖','初雪','暮星','紫藤','杏仁酥'];
const languages=['简体中文','English','日本語','Français','Español','한국어'];
const pages=['跟随','衣橱','动作与玩具','造型','偏好'];
const accents=['#69d1d1','#f47b91','#75cbea','#c4cb8a','#98d7ba','#edbb91','#f87a84','#f27d78'];
const ink=['#157981','#c84c71','#3374aa','#747832','#357762','#a96333','#b63e57','#b34350'];
const icons={
 globe:'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0M3 12h18M12 3c-5 2-5 16 0 18 5-2 5-16 0-18',
 arrow:'M4 3l16 7-7 2-3 8zM13 13l7 7',
 hanger:'M10 6a2 2 0 1 1 2 2v2L2 17v2h20v-2l-10-7',
 paw:'M8 13c-6 7 3 8 4 6 2 1 10 1 4-6-2-3-6-3-8 0zM4 9a1.5 2 0 1 0 0 .1M10 5a1.5 2 0 1 0 0 .1M17 5a1.5 2 0 1 0 0 .1M22 9a1.5 2 0 1 0 0 .1',
 style:'M21 12c0-12-18-12-18 0 0 6 5 10 11 9 5-1-2-5 2-6 2-1 5 1 5-3M8 10h.5M11 7h.5M15 8h.5M8 15h.5',
 settings:'M3 7h3m4 0h11M6 7a2 2 0 1 0 4 0 2 2 0 1 0-4 0M3 16h11m4 0h3m-7 0a2 2 0 1 0 4 0 2 2 0 1 0-4 0',
 moon:'M20 15A9 9 0 0 1 9 4 9 9 0 1 0 20 15',
 sun:'M17 12a5 5 0 1 0-10 0 5 5 0 1 0 10 0M12 2v2M12 20v2M2 12h2M20 12h2M5 5l1 1M18 18l1 1M5 19l1-1M18 6l1-1',
 pause:'M8 5v14M16 5v14',play:'M6 4l13 8-13 8z',exit:'M11 3H4v18h7m-1-9h11m-5-5 5 5-5 5',
 turn:'M6 6c-8 3-4 12 6 12s14-9 6-12M10 2l5 4-5 4',reset:'M4 4v6h6m-6 0a8 8 0 1 1 1 8',
 star:'M12 2l2.5 7.5L22 12l-7.5 2.5L12 22l-2.5-7.5L2 12l7.5-2.5z',
 size:'M4 10V4h6M4 4l6 6m10 4v6h-6m6 0-6-6',target:'M21 12a9 9 0 1 0-18 0 9 9 0 1 0 18 0M15 12a3 3 0 1 0-6 0 3 3 0 1 0 6 0',
 speed:'M3 17a9 9 0 1 1 18 0H3m9-3 5-6',drop:'M12 2Q-3 21 12 21T12 2M9 16l1 1',
 none:'M21 12a9 9 0 1 0-18 0 9 9 0 1 0 18 0M5 19 19 5',
 yarn:'M20 13a8 8 0 1 0-8 7c6 0 4-4 10-1M15 6C4 8 6 21 17 15 23 12 14 4 11 14',
 mouse:'M5 14c0-7 10-8 15 1 1 5-16 7-15-1zM10 10a4 4 0 1 0-4 2m10 2h.5',
 feather:'M3 21 18 6M4 19C5 6 16 3 21 3c0 10-7 15-17 16',
 fish:'M17 12C10 2-2 12 6 16q6 4 11-4l5 6V6zM7 12h.5',dice:'M4 4h16v16H4zM8 8h.4m7.6 8h.4M12 12h.4'};
const icon=id=>id?'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+icons[id]+'"/></svg>':'';
const esc=t=>String(t??'').replace(/[&<>"']/g,k=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[k]));
let s=null,page=0,group=0,paint=false,guide=false,edit='',confirm='',custom={},toastTimer=0,dragging=false;
const raw=k=>custom[labels[k]?.[1]]||labels[k]?.[s.lang]||k;
const tr=k=>esc(raw(k));
const post=(op,a=0,b=0,value='')=>window.webkit.messageHandlers.su.postMessage([op,String(a),String(b),String(value)]);
const swatch=c=>'<i class="swatch" style="background:'+hex(c)+'"></i>';
const hex=c=>'#'+(Number(c)&0xffffff).toString(16).padStart(6,'0');
const btn=(id,label,on=false,glyph='',off=false)=>'<button data-id="'+id+'" class="'+(on?'active':'')+'" '+(off?'disabled':'')+'>'+icon(glyph)+label+'</button>';
const toggle=(id,text)=>'<button '+(s.linked&&['Login','Hotkey','Enabled','Reminders'].includes(id)?'disabled':id==='Login'&&s.canLogin===0?'disabled title="macOS 13+"':'')+' role="switch" aria-checked="'+!!s[id]+'" data-id="set:'+id+'" class="toggle '+(s[id]?'on':'')+'">'+tr(text)+'<i></i></button>';
const div=(cls,html)=>'<div class="'+cls+'">'+html+'</div>';
const row=h=>div('row',h),card=h=>div('card',h),grid=(h,c='')=>div('grid '+c,h),chips=(key,list,n)=>div('segments',list.map((a,i)=>btn(key+':'+i,tr(a),i===n)).join(''));
const head=(name,h='')=>div('heading','<strong>'+tr(name)+'</strong>'+h);
const pick=(name,key,list,v)=>'<label class="pick">'+tr(name)+'<select data-pick="'+key+'">'+list.map((e,i)=>'<option value="'+i+'" '+(i===v?'selected':'')+'>'+tr(e)+'</option>').join('')+'</select></label>';
let colorKey='',colorName='',editingColor=0;
function inputColor(name,key,c){
  return '<button class="pick" data-palette="'+key+'" data-label="'+esc(name)+'" data-value="'+c+'">'+swatch(c)+tr(name)+'</button>';
}
function colorEditor(){
  const channels=['R','G','B'].map((name,i)=>slider('rgb'+i,name,(editingColor>>((2-i)*8))&255,0,255,''));
  return head('手动调色')+card(row('<span id="sample" style="width:58px;height:40px;border:1px solid var(--line);border-radius:10px;background:'+hex(editingColor)+'"></span><strong>'+tr(colorName)+'</strong><input id="colorHex" class="flex" type="text" spellcheck="false" maxlength="7" value="'+hex(editingColor)+'">')+
    div('line',channels.join(''))+row(btn('cancel',tr('取消'))+btn('ok',tr('确定'),true)));
}
function slider(key,name,value,min,max,unit,glyph=''){
  const cmd=(delta,char)=>btn('step:'+key+':'+delta,char);
  return div('range','<span>'+icon(glyph)+tr(name)+'</span><input type="range" data-key="'+key+'" aria-label="'+tr(name)+'" min="'+min+'" max="'+max+'" value="'+value+'" style="--pct:'+((value-min)*100/(max-min))+'%">'+(glyph?cmd(-1,'−'):'')+'<output data-unit="'+unit+'">'+value+unit+'</output>'+(glyph?cmd(1,'+'):''));
}
const thumb=i=>'<img class="thumb" alt="" src="Look'+i+'.png">';
const locked=i=>i===6&&!s.holiday;
const toyKeys=['none','yarn','mouse','feather','fish','dice'];
function chrome(){
  const lc=['zh','en','ja','fr','es','ko'][s.lang],accent=(s.Light?ink:accents)[s.outfit];
  document.documentElement.lang=lc;$('app').dataset.lang=lc;
  document.documentElement.classList.toggle('light',!!s.Light);
  document.documentElement.style.setProperty('--a',accent);
  document.documentElement.style.setProperty('--glow',accent+(s.Light?'20':'2e'));
  document.documentElement.style.setProperty('--tint',accent+(s.Light?'15':'23'));
  $('badge').innerHTML=tr('随行小狐狸');$('by').innerHTML=tr('苏苏洛')+' · '+tr('作者')+' Neatb';
  $('globe').innerHTML=icon('globe');
  $('language').innerHTML=['跟随系统',...languages].map((name,i)=>'<option value="'+i+'" '+(s.MenuLanguage===i?'selected':'')+'>'+tr(name)+'</option>').join('');
  const code=Object.keys(custom).length?'⋯':['ZH','EN','JA','FR','ES','KO'][s.lang];
  $('language').parentElement.dataset.code=code;
  $('controls').innerHTML=btn('set:Light',tr(s.Light?'浅色':'深色'),false,s.Light?'sun':'moon')+toggle('Enabled',s.Enabled?'已启用':'已关闭')+btn('pause',tr(s.paused?'继续跟随':'立即暂停'),false,s.paused?'play':'pause');
  $('name').textContent=raw('苏苏洛');document.querySelector('.status').classList.toggle('off',!!s.paused||!s.Enabled);
  $('coat').textContent=s.touring>=0?raw(names[s.touring]):s.previewName||(s.preview===-1?'':s.modelName)||raw(names[s.outfit]);$('coat').className='active';
  $('turn').innerHTML=icon('turn')+tr(s.spin?'停止旋转':'点击旋转 · 拖动查看');
  $('tour').innerHTML=btn('runway',tr(s.touring>=0?'结束巡演  Esc':'衣橱巡演  F5'),s.touring>=0,'star')+btn('paint',swatch(s.coat[0])+tr(s.tone>=0?['樱粉','浅樱粉','淡粉紫','浅樱粉','浅樱粉','暮金粉','浅樱粉','浅樱粉'][s.tone]:'自选色'));
  $('looks').innerHTML=names.map((name,i)=>btn('outfit:'+i,thumb(i)+(locked(i)?'12/25':tr(name)),s.outfit===i&&s.active<0,'',locked(i))).join('');
  $('footer').innerHTML=tr('su-cursor · 作者 Neatb');$('quit').innerHTML=icon('exit')+tr('退出随行小狐狸');
  $('pages').innerHTML=pages.map((k,i)=>btn('page:'+i,tr(k),page===i,['arrow','hanger','paw','style','settings'][i])).join('');
}
function follow(){
  const rows=[['Size','狐狸大小',32,160,' pt','size'],['Distance','跟随距离',32,150,'%','target'],['Sensitivity','灵敏度',50,200,'%','speed'],['Opacity','不透明度',20,100,'%','drop'],['Sleep','入睡时间',5,600,' s','moon']];
  return head('跟随与显示','<small><span class="dash">✓ </span>'+tr('设置自动保存')+'</small>'+btn('reset',tr('恢复默认设置'),false,'reset'))+
    div('card ranges',rows.map(([key,name,min,max,u,g])=>slider(key,name,s[key],min,max,u,g)).join(''))+
    card(div('between',tr('显示模式')+chips('ring',['普通跟随','沉浸 · 定位环'],s.Ring))+
    grid(toggle('RunScale','奔跑缩小')+toggle('Typing','打字时隐藏'),'line triggers')+
    grid(toggle('Fullscreen','全屏时隐藏')+toggle('Eco','节能待机'),'line triggers')+
    div('between chip line',row(swatch(s.coat[0])+'<b>'+tr('毛色方案')+'</b><small>'+tr(['默认配色','全部统一','逐套设置'][s.ColorMode])+'</small>')+btn('paint',tr('自定义 ›'))));
}
function wardrobe(){
  return head('苏苏洛的衣橱',btn('models',tr('狐狸与服装'))+btn('runway',tr('衣橱巡演')))+
    grid(names.map((name,i)=>div('suit '+(i===s.outfit&&s.active<0?'active':''),
      btn('outfit:'+i,thumb(i)+tr(name),false,'',locked(i))+
      '<div>'+[0,1].map(j=>btn('signature:'+i+':'+j,tr(moves[2*i+j]),false,'',locked(i))).join('')+'</div>')).join(''))+
    div('gap','')+div('chip between',tr(s.touring>=0?'仅预览 · 不改桌面':'春节自动换穿旗袍 · 圣诞节解锁圣诞限定与圣诞帽联动')+btn('runway',tr(s.touring>=0?'结束 Esc':'衣橱巡演  F5'),s.touring>=0,'star'));
}
function play(){
  const move=(i,name)=>btn('act:'+i,tr(name||acts[i]),s.action===i,i>=29?'paw':'star');
  const list=a=>grid(a.map(i=>move(i)).join(''),'move g3');
  const triggers=card(div('between','<strong>'+icon('star')+' '+tr('桌面自动触发开关')+'</strong><small>'+tr('独立于上方预览 · 实时生效')+'</small>')+
    grid(toggle('Special','特色动作')+toggle('Roll','滚轮翻身')+toggle('Naps','空闲打盹'),'triggers line g3')+
    grid(toggle('Hiss','连点哈气')+toggle('Affection','撒娇后贴贴')+toggle('Nip','撒娇后误咬'),'triggers line g3'));
  let body=chips('group',['亲密与专属','日常与睡眠','趣味特殊','桌面玩具'],group);
  if(guide)body=grid(['单击左键','单击右键','按住左键拖动','上下滚动','轻轻左右移动','快速大幅折返','原地连点四次','长时间静止'].map((key,j)=>btn('demo:'+ [1,2,22,10,3,4,23,19][j],tr(key)+' › '+tr(acts[[1,2,22,10,3,4,23,19][j]]))).join(''))+div('gap','')+div('chip',tr('只在左侧预览'));
  else if(group===0){
    if(s.active<0)body+='<h4 class="tint">'+tr('服装专属')+' · '+tr(names[s.outfit])+'</h4>'+grid(move(24,moves[s.outfit*2])+move(25,moves[s.outfit*2+1]),'move');
    body+='<h4>'+tr('亲密与专属')+'</h4>'+list([30,31,32,33,29,23])+div('gap','')+div('chip',tr('停住鼠标，等它靠过来。轻挠肚子时不用按键。'));
  }else if(group===3){
    body+='<h4>'+tr('现在投放')+'</h4>'+grid(toys.map((a,i)=>btn('toy:'+i,tr(a),s.toy===i,toyKeys[i]).replace('class="','class="toy ')).join(''),'g6')+
      div('between line',tr('闲置玩具')+chips('auto',toys,s.AutoToy))+
      slider('ToySize','玩具大小',s.ToySize,35,100,'%')+div('chip',tr('拖动毛线球后松手抛出，右键收起。点击会穿透到桌面。'));
  }else body+=div('gap','')+list(group===1?[1,2,21,22,15,16,17,18,19,20,13,14]:[3,4,5,6,7,8,9,10,11,12,26,27,28]);
  return head('动作与玩具',btn('guide',tr(guide?'返回动作':'互动指南'))+btn('rig',tr('骨骼'),s.rig))+card(body)+triggers;
}
function style(){
  const header=head('造型工坊',chips('paintTab',['造型与体型','毛色方案'],+paint));
  if(paint){
    let presets=[['樱粉',0,0xffb2c3],['浅樱粉',1,0xffcada],['淡粉紫',2,0xd7b6e3],['暮金粉',5,0xf5a0ac],['玫瑰粉',8,0xf095b8],['豆沙粉',9,0xd99ca7],['雾粉紫',10,0xc8a2ce],['奶杏',11,0xffdfbd]];
    return header+card(chips('mode',['默认配色','全部统一','逐套设置'],s.ColorMode)+
      '<h4>'+tr('经典候选')+' · '+tr(names[s.outfit])+'</h4>'+grid(presets.map(([key,i,c])=>btn('coatPreset:'+i,swatch(c)+tr(key),s.coat[0]===c)).join(''))+
      div('between line',tr('手动调色')+btn('clearFur',tr('重置这套')))+div('gap','')+
      grid(['毛色','内耳','阴影','高光'].map((t,i)=>inputColor(t,'fur:'+i,s.coat[i])).join(''),'g4'))+
      card(row(btn('importColor',tr('导入毛色'))+btn('exportColor',tr('导出毛色'))+toggle('Match','匹配发色')));
  }
  const fixed=s.current<6;
  const book=s.titles.map((k,i)=>i<6?bases[i]:k);
  return header+row(btn('prev','‹')+pick((s.current+1)+'/'+book.length,'style',book,s.current)+btn('next','›')+btn('copy',tr('复制'),false,'',book.length>=30)+btn('random',tr('随机'))+btn('rename',tr('命名'),false,'',fixed)+btn('delete',tr('删除'),false,'',fixed))+
    card(row(pick('花纹','v:16',['素面','额心','细纹','斑块','眼罩','雀斑'],s.values[16])+pick('耳饰','v:17',['无','蝴蝶结','小花','雪花'],s.values[17]))+
    grid(colors.map((t,i)=>inputColor(t,'v:'+i,s.values[i])).join(''),'g4'))+
    card(grid(measures.map((key,i)=>slider('v:'+ (8+i),key,s.values[8+i],[90,90,81,82,60,82,65,0][i],[112,109,112,119,156,117,138,2][i],i===7?'':'%')).join(''),'pair'))+
    card(row(btn('phrase',tr('专属短句'))+inputColor('粒子色','accent',s.accent)+btn('defaultFeedback',tr('恢复共用'),false,'',fixed)+btn('importStyle',tr('导入'))+btn('exportStyle',tr('导出'))));
}
function more(){
  return head('偏好与系统','<small>su-cursor 41.2.0 · macOS · Neatb</small>'+btn('help',tr('帮助与反馈')+'  F9'))+
    card(grid(toggle('Wait','忙碌等待')+toggle('SmallMenu','菜单避让')+toggle('Volume','音量响应'),'triggers g3')+
      row(toggle('Sound','动作音效')+div('flex',slider('Gain','音效音量',s.Gain,0,100,'%')))+
      row(toggle('Effects','光效')+pick('主题','Theme',['经典','闪电','火花','冰晶','冲击波','残影','星尘'],s.Theme)))+
    card(row(btn('word',esc(s.word)||tr('点击短句'))+btn('sticker',tr('自选贴纸')+(s.sticker?' ✓':''))+btn('clear',tr('清除')))+div('note center',tr('短句优先于贴纸')))+
    card(div('between',tr('界面主题')+chips('light',['深色','浅色'],s.Light)+btn('language','Language · '+esc(languages[s.lang])))+
      row(tr('自定义翻译')+btn('importLang',tr('导入语言'))+btn('exportLang',tr('导出模板'))))+
    card(grid(toggle('Login','开机启动')+toggle('Hotkey','Ctrl + Option + Shift + C'),'triggers')+
      row(btn('models',tr('狐狸与服装'),'','hanger')+btn('update',tr('检查更新'),false,'reset')));
}
function support(){
  return head('帮助与反馈','<small>su-cursor 41.2.0 · macOS · Neatb</small>'+btn('page:4',tr('返回')))+
    card(div('note',tr('本机日志说明'))+
      row(btn('exportLog',tr('导出最近日志'),true)+btn('issues','GitHub Issues'))+
      row(btn('mail','1598184627@qq.com')+btn('copyMail',tr('复制邮箱')))+
      row(btn('xProfile','X · @xsxsslbs')+btn('bilibili','Bilibili · 新手星')))+
    card(div('note',tr('本机数据说明'))+div('path','~/Library/Application Support/su-cursor/')+
      row(btn('folder',tr('模型文件夹'))+btn('modelGuide',tr('自制模型教程'))+btn('models',tr('狐狸与服装'))))+
    card(row(toggle('Reminders','新版提醒')+btn('update',tr('检查更新'),false,'reset',!!s.linked))+
      div('note',tr('新版提醒说明')));
}
function models(){
  return head('狐狸与服装',btn('back',tr('返回'))+btn('importModel',tr('导入')))+
   card(div('note',tr('选中后点使用，保留桌面当前装扮直到确认。'))+
    div('gap','')+grid([[-1,raw('内置狐狸')],...s.packs].map(([id,k])=>btn('preview:'+id,esc(k)+(id===s.active?' ✓':''),s.preview===id,'paw')).join(''))+
    row(btn('demo:0',tr('待机'))+btn('demo:32',tr('抱住不放'))+btn('demo:19',tr('睡觉')))+
    row(btn('folder',tr('模型文件夹'))+btn('remove',tr('移出模型库'),false,'',s.preview<0)+btn('use',tr('使用'),true)));
}
function modal(){
  if(edit==='color')return colorEditor();
  const text=({word:'点击短句',phrase:'专属短句',rename:'命名',remove:'移出模型库？',delete:'永久删除这个造型？',reset:'恢复跟随与显示的默认设置？'})[edit];
  return head(text)+card((confirm?'':'<input id="text" type="text" maxlength="24" value="'+esc(({word:s.word,phrase:s.phrase,rename:s.titles[s.current]})[edit])+'">')+
    div('gap','')+row(btn('cancel',tr('取消'))+btn('ok',tr('确定'),true)));
}
let back=0;
function render(reset=false){
  if(!s)return;
  $('body').dataset.page=page;
  const top=reset?0:$('body').scrollTop;
  chrome();
  $('body').innerHTML=edit?modal():[follow,wardrobe,play,style,more,models,support][page]();
  $('body').scrollTop=top;
  if(edit&&$('text'))$('text').focus();
}
function receive(next){
  if(!next)return;
  const fresh=!s;
  s=next;custom=s.custom||{};
  if(s.openHelp)return route(6);
  if(!dragging&&!edit)render(fresh);
}
function notify(text){
  clearTimeout(toastTimer);$('toast').textContent=text;$('toast').className='show';
  toastTimer=setTimeout(()=>$('toast').className='',2600);
}
function route(n){
  if(page===5&&n!==5)post('leaveLibrary');
  if(n===5){if(page!==5)back=page;post('models');}
  page=n;guide=false;edit=confirm='';render(true);
}
function change(key,value){
  if(key.startsWith('v:')){const k=Number(key.slice(2));s.values[k]=value;post('v',k,value);}
  else if(key.startsWith('fur:'))post('fur',Number(key.slice(4)),value);
  else if(key==='accent'||key==='style')post(key,value);
  else{s[key]=value;post('set',key,value);}
}
function command(cmd){
  const [op,id,rest]=cmd.split(':'),n=Number(id);
  switch(op){
    case 'page':return route(n);
    case 'back':return route(back);
    case 'models':return route(5);
    case 'help':return route(6);
    case 'group':group=n;guide=false;break;
    case 'paint':paint=true;return route(3);
    case 'paintTab':paint=!!n;break;
    case 'guide':guide=!guide;break;
    case 'set':change(id,+!s[id]);break;
    case 'ring':change('Ring',n);break;
    case 'light':change('Light',n);break;
    case 'mode':change('ColorMode',n);break;
    case 'auto':change('AutoToy',n);break;
    case 'language':$('language').focus();if($('language').showPicker)$('language').showPicker();return;
    case 'exportLang':{
      const keys=Object.keys(labels).map(k=>labels[k][1]+'='+raw(k)).join('\n');
      post('exportLang',0,0,keys+'\n');return;
    }
    case 'step':{const v=document.querySelector('input[data-key="'+id+'"]');v.value=+v.value+Number(rest);v.dispatchEvent(new Event('input',{bubbles:true}));return;}
    case 'prev':case 'next':change('style',(s.current+s.titles.length+(op==='prev'?-1:1))%s.titles.length);return;
    case 'reset':case 'remove':case 'delete':confirm=op;edit=op;break;
    case 'rename':case 'phrase':case 'word':edit=op;break;
    case 'ok':{
      if(edit==='color'){
        if(!/^#?[\da-f]{6}$/i.test($('colorHex').value)){$('colorHex').focus();return;}
        change(colorKey,parseInt($('colorHex').value.replace('#',''),16));edit='';break;
      }
      const text=$('text')?.value.trim()||'';
      if(edit==='rename'&&!text)return;
      post(edit,0,0,text);edit=confirm='';break;
    }
    case 'cancel':confirm=edit='';break;
    case 'signature':post(op,n,Number(rest));return;
    case 'act':case 'preview':case 'demo':case 'toy':case 'coatPreset':case 'outfit':post(op,n);return;
    default:post(op);return;
  }
  render();
}
document.addEventListener('click',e=>{
  const color=e.target.closest('button[data-palette]');
  if(color){
    colorKey=color.dataset.palette;colorName=color.dataset.label;editingColor=Number(color.dataset.value);
    edit='color';render(true);return;
  }
  const b=e.target.closest('button[data-id]');if(b)command(b.dataset.id)});
document.addEventListener('input',e=>{
  const c=e.target;
  if(c.id==='colorHex'&&/^#?[\da-f]{6}$/i.test(c.value)){
    editingColor=parseInt(c.value.replace('#',''),16);$('sample').style.background=hex(editingColor);
    document.querySelectorAll('input[type=range]').forEach((r,i)=>{
      r.value=editingColor>>((2-i)*8)&255;r.style.setProperty('--pct',r.value/2.55+'%');r.parentNode.querySelector('output').textContent=r.value;
    });
  }
  if(c.type==='range'){
    c.style.setProperty('--pct',(c.value-c.min)*100/(c.max-c.min)+'%');
    const out=c.parentNode.querySelector('output');out.textContent=c.value+out.dataset.unit;
    if(edit==='color'){
      editingColor=Array.from(document.querySelectorAll('input[type=range]')).reduce((a,b)=>a*256+Number(b.value),0);
      $('sample').style.background=$('colorHex').value=hex(editingColor);
    }else change(c.dataset.key,+c.value);
  }
});
document.addEventListener('change',e=>{
  const c=e.target;
  if(c.id==='language')change('MenuLanguage',+c.value);
  if(c.dataset.pick)change(c.dataset.pick,+c.value);
});
document.addEventListener('keydown',e=>{
  if(edit){
    if(e.key==='Escape')command('cancel');
    else if(e.key==='Enter')command('ok');
    return;
  }
  if(e.metaKey&&e.key.toLowerCase()==='w'){post('close');return;}
  const cmd=({F1:'page:0',F2:'page:2',F3:'page:3',F4:'page:4',F5:'runway',F6:'models',F7:'update',F8:'page:1',F9:'help'})[e.key];
  if(cmd){e.preventDefault();command(cmd);}
  else if(e.key==='Escape'){e.preventDefault();if(page===5)route(back);else if(page===6)route(4);else post('stopStage');}
  else if((e.metaKey||e.ctrlKey)&&e.key.toLowerCase()==='l'){e.preventDefault();command('language');}
  else if(e.key===' '&&e.target===$('stage'))post('spin');
});
$('quit').onclick=()=>post('quit');$('coat').onclick=()=>route(1);$('turn').onclick=()=>post('spin');
let down=null;
$('stage').onpointerdown=e=>{down={x:e.clientX,moved:false};e.target.setPointerCapture(e.pointerId)};
$('stage').onpointermove=e=>{
  if(!down)return;
  let dx=e.clientX-down.x;
  if(Math.abs(dx)>=2||down.moved){down.moved=true;down.x=e.clientX;post('turn',Math.round(dx*12));}
};
$('stage').onpointerup=()=>{if(down&&!down.moved)post('spin');down=null};
$('stage').onpointercancel=()=>down=null;
document.addEventListener('pointerdown',e=>{if(e.target.type==='range')dragging=true});
function endDrag(){if(dragging){dragging=false;post('sync')}}
document.addEventListener('pointerup',endDrag);document.addEventListener('pointercancel',endDrag);
function layout(){
  $('app').style.transform='scale('+Math.min(innerWidth/1088,innerHeight/728)+')';
  const r=$('stage').getBoundingClientRect();
  post('layout',Math.round(r.x),Math.round(r.y),Math.round(r.width));
}
window.addEventListener('resize',layout);layout();post('ready');
