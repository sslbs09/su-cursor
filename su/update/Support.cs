using System;
using System.Drawing;
using System.Diagnostics;
using System.IO;
using System.Text;
using System.Windows.Forms;

namespace SuCursor {
    // F9 lives in a separate, on-demand process just like the manual updater.
    sealed class Support : Form {
        const string Mail="1598184627@qq.com", Web="https://github.com/"+Release.Repo;
        readonly Install host;
        readonly int lang;
        readonly Color tile,accent,muted;
        readonly Label status;
        readonly Timer timer=new Timer();
        string T(string zh,string en,string ja,string fr,string es,string ko){
            return lang==0?zh:lang==2?ja:lang==3?fr:lang==4?es:lang==7?ko:en;
        }
        Label Line(int x,int y,int w,int h,string text,Color color){
            var label=new Label{Text=text,ForeColor=color,TextAlign=ContentAlignment.MiddleLeft,UseMnemonic=false};
            label.SetBounds(x,y,w,h);
            Controls.Add(label);
            return label;
        }
        Button ActionButton(int x,int y,int w,string text,Action run){
            var b=new Button{Text=text,BackColor=tile,FlatStyle=FlatStyle.Flat,UseMnemonic=false};
            b.FlatAppearance.BorderSize=0;b.SetBounds(x,y,w,40);
            b.Click+=delegate{try{run();}catch(Exception){Fail();}};
            Controls.Add(b);
            return b;
        }
        internal Support(Install app,int language,bool light,bool linked){
            host=app;lang=language;
            // Calculate the 96-DPI layout only after adding all controls.
            SuspendLayout();
            Font=new Font("Microsoft YaHei UI",10);
            AutoScaleMode=AutoScaleMode.None;
            StartPosition=FormStartPosition.CenterScreen;FormBorderStyle=FormBorderStyle.FixedDialog;
            ClientSize=new Size(624,486);MaximizeBox=false;AutoScroll=true;
            Icon=Icon.ExtractAssociatedIcon(host.target);
            string title=T("帮助与反馈","Help & feedback","ヘルプとご意見","Aide et avis","Ayuda y opinión","도움말 및 의견");
            Text=title+"   ·   su-cursor";
            BackColor=light?Color.FromArgb(246,245,250):Color.FromArgb(28,28,46);
            ForeColor=light?Color.FromArgb(39,36,57):Color.FromArgb(250,246,250);
            tile=light?Color.FromArgb(231,229,241):Color.FromArgb(49,49,73);
            muted=light?Color.FromArgb(83,79,105):Color.FromArgb(201,197,220);
            accent=light?Color.FromArgb(141,50,90):Color.FromArgb(255,186,212);
            Line(22,14,286,41,title,accent).Font=new Font(Font.FontFamily,16,FontStyle.Bold);
            Line(319,16,280,36,"su-cursor   "+host.version+"    /    Neatb",muted).TextAlign=ContentAlignment.MiddleRight;

            Line(24,60,576,47,T(
                "告诉我你做了什么、遇到什么问题。日志可以先导出查看，再决定是否发给我。",
                "What did you do and what happened? You can review the exported log before attaching it to your report.",
                "操作と症状をお知らせください。ログは書き出して確認し、必要に応じて添付できます。",
                "Décrivez vos actions et le résultat. Consultez le journal exporté avant de choisir de le joindre.",
                "Cuéntame qué hiciste y qué ocurrió. Revisa el registro exportado y decide si quieres adjuntarlo.",
                "어떤 작업을 했고 어떤 문제가 있었는지 알려 주세요. 로그를 내보낸 뒤 내용을 확인하고 직접 첨부할 수 있어요."),ForeColor);
            var export=ActionButton(24,115,196,T("导出最近日志","Export recent log","ログを書き出す","Exporter le journal","Exportar registro","최근 로그 내보내기"),Export);
            export.ForeColor=Color.FromArgb(22,45,47);export.BackColor=Color.FromArgb(146,227,209);
            ActionButton(230,115,180,T("复制邮箱","Copy email","メールをコピー","Copier l’adresse","Copiar correo","이메일 복사"),CopyMail);
            ActionButton(420,115,180,T("GitHub 反馈","GitHub issues","GitHub で報告","Signaler sur GitHub","Avisar en GitHub","GitHub에 제보"),()=>Open(Web+"/issues/new/choose"));
            Line(24,162,576,30,Mail+"     /     X  @xsxsslbs     /     B站  新手星",muted);
            ActionButton(24,201,196,T("模型自制教程","Model guide","モデル作成ガイド","Créer un modèle","Crear un modelo","모델 제작 가이드"),Guide);
            ActionButton(230,201,180,"X  @xsxsslbs",()=>Open("https://x.com/xsxsslbs"));
            ActionButton(420,201,180,"Bilibili  新手星",()=>Open("https://search.bilibili.com/upuser?keyword="+Uri.EscapeDataString("新手星")));

            Line(24,258,374,28,T("本机数据","Local data","ローカルデータ","Données locales","Datos locales","로컬 데이터"),accent).Font=new Font(Font.FontFamily,11,FontStyle.Bold);
            ActionButton(420,258,180,T("打开数据目录","Open data folder","保存先を開く","Ouvrir le dossier","Abrir carpeta","데이터 폴더 열기"),()=>Open(Path.GetDirectoryName(host.ini)));
            Line(24,293,576,49,T(
                "设置、模型、色板保存在本机。日志只记时间和事件，最多 128 条，不自动上传。",
                "Settings, models and palettes stay on this PC. The last 128 events contain only timestamps and event types. Logs are never uploaded automatically.",
                "設定、モデル、配色はこの端末に保存します。ログは時刻と種類のみ最大128件。自動送信はしません。",
                "Réglages, modèles et couleurs restent sur ce PC. Le journal garde au plus 128 dates et types d’événements, sans envoi automatique.",
                "Ajustes, modelos y colores se guardan en este PC. El registro conserva hasta 128 fechas y tipos de evento, sin envío automático.",
                "설정, 모델, 색상은 PC에 저장돼요. 로그에는 시간과 이벤트 종류만 최대 128건 남으며 자동 전송하지 않아요."),muted);
            var reminders=new CheckBox{Text=T("有新版本时提醒我","Notify me of updates","新しいバージョンを通知","Me signaler les mises à jour","Avisarme de nuevas versiones","새 버전 알림 받기"),
                Enabled=!linked,Checked=!linked&&SupportData.Enabled(host.ini),ForeColor=ForeColor,AutoSize=false};
            reminders.SetBounds(25,346,570,30);Controls.Add(reminders);
            reminders.Click+=delegate{
                if(!SupportData.Save(host.ini,reminders.Checked)){reminders.Checked=SupportData.Enabled(host.ini);Fail();}
                else status.Text="";
            };
            Line(24,376,576,49,linked?
                T("桌宠联动时，请在独立版设置更新提醒。","Set reminders in the standalone app.","単体版で通知を設定してください。","Réglez les alertes dans l’application autonome.","Configura avisos en la app independiente.","독립 실행 앱에서 설정하세요."):
                T("打开后，启动时每 24 小时最多向 GitHub 查询一次版本。随时可按 F7 检查，点「下载并安装」后才更新。",
                  "When enabled, startup checks GitHub at most once per 24 hours. F7 checks anytime. Download and install only when you choose.",
                  "有効時は起動時に24時間に1回まで GitHub を確認。F7 で手動確認。更新は選択時のみです。",
                  "Au lancement, GitHub est consulté au plus une fois par 24 h si activé. F7 pour vérifier. L’installation reste manuelle.",
                  "Al abrir, consulta GitHub como máximo cada 24 h si se activa. F7 para consultar. Tú decides si descargar e instalar.",
                  "켜면 시작 시 24시간에 한 번만 GitHub를 확인해요. F7로 직접 확인할 수 있고, 선택해야 설치돼요."),muted);
            status=Line(24,430,423,40,"",accent);
            CancelButton=ActionButton(460,430,140,T("关闭","Close","閉じる","Fermer","Cerrar","닫기"),Close);
            timer.Interval=1500;
            timer.Tick+=delegate{if(!host.ValidOwner()){timer.Stop();Close();}};
            Shown+=delegate{timer.Start();};
            FormClosed+=delegate{timer.Dispose();};
            DialogLayout.Finish(this);
        }
        void Fail(){
            status.Text=T("操作失败，请检查文件权限或默认应用。","Check file access or your default app.","ファイル権限か既定アプリを確認してください。","Vérifiez les droits ou l’appli par défaut.","Revisa los permisos o la app predeterminada.","권한이나 기본 앱을 확인하세요.");
        }
        void CopyMail(){
            Clipboard.SetText(Mail);
            status.Text=T("已复制邮箱","Email copied","コピーしました","Adresse copiée","Correo copiado","복사했어요")+"    "+Mail;
        }
        void Open(string location){
            Process.Start(new ProcessStartInfo(location){UseShellExecute=true});
            status.Text="";
        }
        void Guide(){
            string page=Path.Combine(Path.GetDirectoryName(host.target),@"Docs\Start.html");
            if(File.Exists(page)){
                try{Open(new Uri(page).AbsoluteUri+"#model");}
                catch(Exception){Open(page);}
            }else Open(Web+"/blob/main/docs/ModelPacks.md");
        }
        void Export(){
            string body=SupportData.Export(host.ini,host.version);
            using(var box=new SaveFileDialog()){
                box.Title=Text;
                box.Filter="TXT (*.txt)|*.txt";
                box.FileName="su-cursor-"+DateTime.Now.ToString("yyyyMMdd-HHmmss")+".txt";
                box.RestoreDirectory=true;
                if(box.ShowDialog(this)!=DialogResult.OK)return;
                if(!String.Equals(Path.GetExtension(box.FileName),".txt",StringComparison.OrdinalIgnoreCase)){Fail();return;}
                File.WriteAllText(box.FileName,body,new UTF8Encoding(false));
            }
            status.Text=T("日志已保存，可自行查看和发送。","Log saved. Review it before sharing.","ログを書き出しました。","Journal enregistré.","Registro guardado.","로그를 저장했어요.");
        }
    }
}
