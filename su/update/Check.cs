using System;
using System.Drawing;
using System.IO;
using System.Net;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace SuCursor {
    // The fixed dialog uses a 96 dpi design grid. Reapply the original bounds
    // at the window DPI instead of accumulating WinForms' font and DPI scaling.
    static class DialogLayout {
        internal static void Finish(Form form) {
            Size size=form.ClientSize;
            var rects=new System.Collections.Generic.Dictionary<Control,Rectangle>();
            foreach(Control c in form.Controls)rects.Add(c,c.Bounds);
            form.ResumeLayout(false);
            Action layout=delegate {
                if(form.IsDisposed)return;
                float ratio;
                using(var g=form.CreateGraphics())ratio=g.DpiX/96f;
                form.SuspendLayout();
                foreach(var pair in rects){
                    Rectangle b=pair.Value;
                    pair.Key.Bounds=Rectangle.Round(new RectangleF(b.X*ratio,b.Y*ratio,b.Width*ratio,b.Height*ratio));
                }
                form.ClientSize=new Size((int)Math.Round(size.Width*ratio),(int)Math.Round(size.Height*ratio));
                Rectangle area=Screen.FromControl(form).WorkingArea;
                form.AutoScroll=true;
                form.Size=new Size(Math.Min(area.Width,form.Width),Math.Min(area.Height,form.Height));
                form.ResumeLayout(true);
            };
            form.Load+=delegate {layout();};
            form.DpiChanged+=delegate {form.BeginInvoke(layout);};
        }
    }
    sealed class Check : Form {
        readonly Install host;
        readonly int language;
        readonly Label info=new Label(), heading=new Label(), version=new Label();
        readonly Button go=new Button(), close=new Button();
        readonly ProgressBar bar=new ProgressBar();
        Release update;
        bool busy,installing;
        [DllImport("user32.dll")]static extern bool SetProcessDpiAwarenessContext(IntPtr context);
        string T(string zh,string en,string ja,string fr,string es,string ko){
            return language==0?zh:language==2?ja:language==3?fr:language==4?es:language==7?ko:en;
        }
        Check(Install app,int lang,bool light){
            host=app;language=lang;
            // Calculate the 96-DPI layout only after adding all controls.
            SuspendLayout();
            Font=new Font("Microsoft YaHei UI",10);
            AutoScaleMode=AutoScaleMode.None;
            StartPosition=FormStartPosition.CenterScreen;FormBorderStyle=FormBorderStyle.FixedDialog;
            ClientSize=new Size(508,296);MaximizeBox=false;
            Icon=Icon.ExtractAssociatedIcon(host.target);
            Text=T("检查更新","Check updates","更新を確認","Mises à jour","Actualizar","업데이트 확인")+"   ·   su-cursor";
            BackColor=light?Color.FromArgb(243,248,252):Color.FromArgb(20,31,46);
            ForeColor=light?Color.FromArgb(26,48,70):Color.FromArgb(243,247,253);
            var accent=light?Color.FromArgb(0,107,113):Color.FromArgb(111,223,213);
            heading.SetBounds(24,21,460,42);heading.Font=new Font(Font.FontFamily,16,FontStyle.Bold);heading.ForeColor=accent;
            version.SetBounds(25,70,462,29);info.SetBounds(25,111,458,74);
            version.Text="su-cursor  "+Release.Display(host.version)+"     /     "+Release.Repo;
            bar.SetBounds(29,192,451,5);
            foreach(var button in new[]{close,go}){
                button.FlatStyle=FlatStyle.Flat;button.FlatAppearance.BorderSize=0;
            }
            go.SetBounds(247,221,234,48);go.BackColor=Color.FromArgb(96,219,211);go.ForeColor=Color.FromArgb(16,44,57);
            close.SetBounds(26,221,207,48);close.BackColor=light?Color.White:Color.FromArgb(37,55,76);
            close.Text=T("关闭","Close","閉じる","Fermer","Cerrar","닫기");CancelButton=close;
            close.Click+=delegate{Close();};
            go.Click+=delegate{if(!busy){if(update==null)Search();else Download();}};
            Controls.AddRange(new Control[]{heading,version,info,bar,go,close});
            FormClosing+=delegate(object sender,FormClosingEventArgs e){if(installing)e.Cancel=true;};
            Shown+=delegate{Search();};
            DialogLayout.Finish(this);
        }
        void Status(string title,string body,string action){
            if(IsDisposed)return;
            heading.Text=title;info.Text=body;
            go.Text=action??"";go.Visible=action!=null;go.Enabled=action!=null;
            busy=action==null;bar.Visible=busy;close.Enabled=!installing;
        }
        string Retry(){return T("重新检查","Check again","再確認","Vérifier","Revisar","다시 확인");}
        async void Search(){
            update=null;bar.Style=ProgressBarStyle.Marquee;
            Status(T("正在检查更新","Checking for updates","確認中","Recherche en cours","Buscando versiones","확인 중"),Release.Endpoint,null);
            try{
                update=await Task.Run(()=>Release.Latest(host.version));
                host.Report(update==null?LocalEvent.NoUpdate:LocalEvent.NewVersion);
                if(update==null)
                    Status(T("已是最新版本","Up to date","最新版です","À jour","Al día","최신 버전입니다"),"su-cursor  "+Release.Display(host.version),Retry());
                else
                    Status(T("发现新版本","Update available","新しいバージョン","Nouvelle version","Nueva versión","업데이트 가능")+"   "+Release.Display(update.Version),
                           T("安装时会重启随行小狐狸，保留设置、模型和色板。","The fox will restart. Your settings, models and palettes stay in place.","設定、モデル、配色を保持して再起動します。","Redémarrage avec vos réglages, modèles et couleurs.","Se reiniciará conservando ajustes, modelos y colores.","설정, 모델, 색상을 유지한 채 다시 시작합니다。"),
                           T("下载并安装","Download and install","ダウンロードして適用","Télécharger et installer","Descargar e instalar","다운로드 및 설치"));
            }catch(Exception e){Failure(e);}
        }
        void Failure(Exception e){
            var web=e as WebException;
            var response=web==null?null:web.Response as HttpWebResponse;
            var code=response!=null?(int)response.StatusCode:0;
            host.Report(code==404?LocalEvent.NoRelease:web!=null?LocalEvent.NetworkFailed:
                        e is InvalidDataException?LocalEvent.PackageRejected:LocalEvent.UpdateFailed);
            string reason=code==404?T("还没有可用的公开版本","No public release available","公開版がありません","Pas de version publique","Sin versión pública","공개 버전 없음"):
                code==403||code==429?T("请稍后再检查","Check again later","後でもう一度確認","Réessayez plus tard","Reinténtalo más tarde","잠시 후 다시 확인"):
                web!=null?T("无法连接 GitHub","Could not reach GitHub","GitHub に接続できません","GitHub inaccessible","GitHub no disponible","GitHub 연결 실패"):
                e is InvalidDataException?T("发布包校验失败","Invalid release package","検証エラー","Paquet non valide","Paquete no válido","업데이트 검증 실패"):
                T("更新未完成","Update incomplete","更新未完了","Mise à jour interrompue","Actualización incompleta","업데이트 미완료");
            if(response!=null)response.Close();
            if(installing){
                installing=false;
                Status(reason,T("请检查安装目录。旧版本保存在","Check the app folder. Previous version at","旧版の場所","Version précédente","Versión anterior","이전 버전 위치")+"  .su-cursor-update\\Previous.exe","");
                go.Visible=false;
            }else{
                update=null;
                Status(reason,code!=0?"GitHub   /   HTTP "+code+"     ·     "+Release.Repo:Release.Repo+"   /   "+Release.AssetName,Retry());
            }
        }
        async void Download(){
            host.Report(LocalEvent.Installing);
            installing=true;bar.Style=ProgressBarStyle.Continuous;bar.Value=0;
            Status(T("下载与校验","Downloading","ダウンロード","Téléchargement","Descargando","다운로드 중"),Release.AssetName,null);
            try{
                bool ok=await Task.Run(()=>host.Apply(update,p=>BeginInvoke((Action)(()=>bar.Value=p)),
                    ()=>BeginInvoke((Action)(()=>heading.Text=T("正在重启小狐狸","Restarting","再起動中","Redémarrage","Reiniciando","다시 시작 중")))));
                installing=false;
                if(ok){Close();return;}
                Status(T("已恢复旧版本","Previous version restored","復元しました","Version restaurée","Versión restaurada","이전 버전 복원"),"su-cursor  "+Release.Display(host.version),"");go.Visible=false;
            }catch(Exception e){if(bar.Value<100||e is InvalidDataException||e is WebException)installing=false;Failure(e);}
        }
        [STAThread]
        static int Main(string[] args){
            if(args.Length!=5&&args.Length!=6)return 2;
            try{
                SetProcessDpiAwarenessContext(new IntPtr(-4));
                ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
                var app=new Install(int.Parse(args[0]),new IntPtr(long.Parse(args[1])),args[3]);
                string mode=args.Length==6?args[5]:"check";
                if(mode=="remind"){
                    app.Report(SupportData.Probe(app.ini,app.version,Release.Latest));
                    return 0;
                }
                Application.EnableVisualStyles();
                if(mode=="help"||mode=="linked")Application.Run(new Support(app,int.Parse(args[2]),args[4]=="light",mode=="linked"));
                else if(mode=="check")Application.Run(new Check(app,int.Parse(args[2]),args[4]=="light"));
                else return 2;
                return 0;
            }catch(Exception){return 3;}
        }
    }
}
