using System;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

namespace SuCursor {
    internal sealed class Install {
        [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint process);
        [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h,StringBuilder name,int cap);
        [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h,int msg,IntPtr a,IntPtr b);
        readonly Process owner;
        readonly IntPtr window;
        internal readonly string target,ini,work;
        internal readonly Version version;
        internal Install(int id,IntPtr handle,string config){
            owner=Process.GetProcessById(id);window=handle;
            work=AppDomain.CurrentDomain.BaseDirectory;
            target=Path.GetFullPath(Path.Combine(work,@"..\su-cursor.exe"));
            ini=Path.GetFullPath(config);
            if(!ValidOwner() || !String.Equals(Path.GetFullPath(owner.MainModule.FileName),target,StringComparison.OrdinalIgnoreCase))
                throw new InvalidOperationException("host");
            var v=FileVersionInfo.GetVersionInfo(target);
            if(v.ProductName!="su-cursor")throw new InvalidOperationException("product");
            version=new Version(v.FileMajorPart,v.FileMinorPart,v.FileBuildPart);
        }
        internal bool ValidOwner(){
            uint pid;var cls=new StringBuilder(128);
            return !owner.HasExited && GetWindowThreadProcessId(window,out pid)!=0 && pid==owner.Id &&
                GetClassName(window,cls,128)>0 && cls.ToString().StartsWith("SuCursorHost-",StringComparison.Ordinal);
        }
        internal void Report(LocalEvent code){
            if(ValidOwner())PostMessage(window,0x8000+95,new IntPtr(Process.GetCurrentProcess().Id),new IntPtr((int)code));
        }
        static Process Start(string program,string args){
            var info=new ProcessStartInfo(program,args){WorkingDirectory=Path.GetDirectoryName(program),UseShellExecute=false};
            return Process.Start(info);
        }
        internal static bool Launch(string program,string args,int timeout){
            string signal=@"Local\SUCursorReady-"+Guid.NewGuid().ToString("N");
            using(var ready=new EventWaitHandle(false,EventResetMode.ManualReset,signal)){
                using(var child=Start(program,args+" --update-ready "+signal)){
                    var clock=Stopwatch.StartNew();
                    while(clock.ElapsedMilliseconds<timeout){
                        if(child.HasExited)return false;
                        if(ready.WaitOne(125))return !child.WaitForExit(600);
                    }
                    if(!child.HasExited)child.CloseMainWindow();
                    if(!child.WaitForExit(3000))throw new TimeoutException("host still running");
                    return false;
                }
            }
        }
        static void Replace(string from,string to,string previous){
            for(int i=0;;++i){
                try{ File.Replace(from,to,previous);return; }
                catch(IOException e){
                    int code=e.HResult & 65535;
                    if(i>=9 || (code!=32&&code!=33))throw;
                    Thread.Sleep(180);
                }
            }
        }
        internal static bool Swap(string program,string staged,string backup,Func<bool> boot,Action recover){
            bool swapped=false;
            try{
                Replace(staged,program,backup);
                swapped=true;
                if(boot())return true;
            }catch(TimeoutException){throw;}
            catch(Exception){
                if(!swapped){
                    if(!File.Exists(program)&&File.Exists(backup))File.Move(backup,program);
                    recover();throw;
                }
            }
            Replace(backup,program,null);
            recover();
            return false;
        }
        internal bool Apply(Release release,Action<int> progress,Action installing){
            if(release.Version<=version)throw new InvalidDataException("version");
            return ApplyPackage(release,Release.Fetch(release.Url,release.Size,progress),installing);
        }
        internal bool ApplyPackage(Release release,byte[] bytes,Action installing){
            if(release.Version<=version)throw new InvalidDataException("version");
            string staged=Path.Combine(work,Guid.NewGuid().ToString("N")+".exe");
            string backup=Path.Combine(work,"Previous.exe");
            try{
                release.Stage(bytes,staged);
                installing();
                if(!ValidOwner()||!PostMessage(window,0x10,IntPtr.Zero,IntPtr.Zero)||!owner.WaitForExit(20000))
                    throw new InvalidOperationException("host");
                string args="--config \""+ini+"\"";
                return Swap(target,staged,backup,delegate{return Launch(target,args,30000);},
                    delegate{Start(target,args);});
            }finally{
                if(File.Exists(staged))File.Delete(staged);
            }
        }
    }
}
