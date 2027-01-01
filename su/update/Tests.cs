using System;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Reflection;
using System.Threading;
using System.Diagnostics;
using System.Web.Script.Serialization;

namespace SuCursor {
    static class UpdateTests {
        static void Test(bool ok,string why){if(!ok)throw new Exception(why);}
        static void Reject(Action action){
            try {action();} catch(InvalidDataException){return;}
            throw new Exception("should have been rejected");
        }
        static void TestSupport(string dir,Version current,Release next){
            string profile=Path.Combine(dir,"reminders.ini");
            File.WriteAllText(profile,"[su]\r\nwinter=2\r\nphrase=PrivateText\r\n");
            int calls=0;
            Func<Version,Release> provider=v=>{++calls;return next;};
            SupportData.Probe(profile,current,provider);
            Test(calls==0&&!SupportData.Enabled(profile),"disabled on a fresh profile");
            Test(SupportData.Save(profile,true),"opt in");
            Test(SupportData.Probe(profile,current,provider)==LocalEvent.ReminderNew&&calls==1,"new release notice");
            Test(SupportData.Probe(profile,current,v=>null)==LocalEvent.ReminderCurrent,"current release silent");
            Test(SupportData.Probe(profile,current,v=>{throw new IOException();})==LocalEvent.ReminderFailed,"offline silent");
            Test(SupportData.Save(profile,false),"opt out");
            SupportData.Probe(profile,current,provider);
            Test(calls==1&&File.ReadAllText(profile).Contains("winter=2"),"no request after opt out");
            using(var writer=new BinaryWriter(File.Create(profile+".recent"))){
                writer.Write(0x31525553);
                writer.Write(1767225600);writer.Write((int)LocalEvent.PackInvalid);
                writer.Write(1767225601);writer.Write(123456);
                writer.Write(1767225602);writer.Write((int)LocalEvent.SaveFailed);
            }
            var text=SupportData.Export(profile,current);
            Test(text.Contains("2026-01-01T00:00:00Z")&&text.Contains("PackInvalid")&&text.Contains("SaveFailed"),"events");
            Test(!text.Contains("123456")&&!text.Contains("PrivateText")&&!text.Contains(dir),"allowlist export");
            File.WriteAllText(profile+".recent","private text here");
            Reject(()=>SupportData.Export(profile,current));
            File.WriteAllBytes(profile+".recent",new byte[4+129*8]);
            Reject(()=>SupportData.Export(profile,current));
            Console.WriteLine("PASS local log filtering, UTC, corruption, reminder consent and offline handling");
        }
        static byte[] Fixture(string entry, byte[] bytes, bool duplicate){
            using(var f=new MemoryStream()){
                using(var z=new ZipArchive(f,ZipArchiveMode.Create,true)){
                    for(int i=0;i<(duplicate?2:1);++i)
                        using(var s=z.CreateEntry(entry).Open())s.Write(bytes,0,bytes.Length);
                }
                return f.ToArray();
            }
        }
        static int Main(string[] args){try { return Run(args); } catch(Exception e){ Console.WriteLine(e.GetType().FullName+" "+e.HResult.ToString("X"));try{Console.WriteLine(e.Message);}catch{}try{Console.WriteLine(e.StackTrace);}catch{}return 1;} }
        static int Run(string[] args){
            if(args.Length>0&&args[0]=="--probe"){
                if(args[1]=="fail")return 10;
                using(var ready=EventWaitHandle.OpenExisting(args[3]))ready.Set();
                Thread.Sleep(890);return 0;
            }
            var data=File.ReadAllBytes(args[0]);
            var info=FileVersionInfo.GetVersionInfo(args[1]);
            var version=new Version(info.FileMajorPart,info.FileMinorPart,info.FileBuildPart);
            var old=new Version(0,1,0);
            var dir=Path.GetFullPath(args[2]);
            var current=Path.Combine(dir,"su-cursor.exe");
            var staged=Path.Combine(dir,"New.exe");
            var backup=Path.Combine(dir,"Previous.exe");
            if(Directory.Exists(dir))throw new InvalidOperationException("Use an empty test path");
            Directory.CreateDirectory(dir);
            string tag="v"+Release.Display(version);
            var url="https://github.com/"+Release.Repo+"/releases/download/"+tag+"/"+Release.AssetName;
            var digest=Release.Digest(data);
            string manifest=new JavaScriptSerializer().Serialize(new {tag_name=tag,draft=false,prerelease=false,
                assets=new[]{new{name=Release.AssetName,state="uploaded",size=data.Length,digest="sha256:"+digest,browser_download_url=url}}});
            var release=Release.Parse(manifest,old);
            TestSupport(dir,old,release);
            var manifestPath=Path.Combine(Path.GetDirectoryName(Path.GetFullPath(args[0])),"su-cursor-Windows-x64.json");
            var real=Release.Parse(File.ReadAllText(manifestPath),old);
            Test(real.Version==release.Version && real.Url==url && real.Size==data.Length && real.Hash.ToUpperInvariant()==digest,"fallback file");
            Test(Release.Parse(manifest,version)==null && Release.Parse(manifest,new Version(99,0,0))==null,"no downgrade");
            Test(Release.ReadVersion("v1.10")>Release.ReadVersion("1.2.0"),"numeric comparison");
            Test(Release.ReadVersion("v1.0")==Release.ReadVersion("1.0.0"),"short tag");
            Test(Release.Display(Release.ReadVersion("1.0.0"))=="1.0","product version");
            Test(Release.Display(Release.ReadVersion("1.0.1"))=="1.0.1","patch version");
            Reject(()=>Release.ReadVersion("v1.0-beta.1"));
            Reject(()=>Release.Parse(manifest.Replace("false","true"),old));
            Reject(()=>Release.Parse(manifest.Replace("github.com/","github.com.evil/"),old));
            Reject(()=>Release.Parse(manifest.Replace("sha256:",""),old));
            Test(Release.Allowed(new Uri(Release.Endpoint))&&Release.Allowed(new Uri("https://release-assets.githubusercontent.com/asset")),"hosts");
            Test(!Release.Allowed(new Uri("http://github.com/download"))&&!Release.Allowed(new Uri("https://github.com.example.org/")),"redirect");
            Console.WriteLine("PASS repository, release channel, version order, redirects, digest schema");
            var bad=(byte[])data.Clone();bad[0]^=1;
            Reject(()=>release.Unpack(bad));
            foreach(byte[] raw in new[]{Fixture("../su-cursor.exe",data,false),Fixture("su-cursor.exe",data,true),Fixture("su-cursor.exe",data,false)})
                Reject(()=>new Release(version,url,Release.Digest(raw),raw.Length).Unpack(raw));
            Reject(()=>new Release(old,url,digest,data.Length).Stage(data,staged));
            File.Delete(staged);
            release.Stage(data,staged);
            var expected=Release.Digest(File.ReadAllBytes(args[1]));
            Test(Release.Digest(File.ReadAllBytes(staged))==expected,"wrong executable");
            Console.WriteLine("PASS checksum, ZIP path, duplicate, PE type, product version, package extraction");
            string[] keep={"su-cursor.ini","su-cursor.ini.lang.txt",@"SuPacks\pet.supack",@"SuColors\pet.sucolor"};
            foreach(string name in keep){
                string path=Path.Combine(dir,name);Directory.CreateDirectory(Path.GetDirectoryName(path));
                File.WriteAllText(path,name);
            }
            File.WriteAllText(current,"previous host");
            var probe=Assembly.GetExecutingAssembly().Location;
            int recovered=0;
            Test(Install.Swap(current,staged,backup,()=>Install.Launch(probe,"--probe ready",5000),()=>recovered++),"positive launch");
            Test(Release.Digest(File.ReadAllBytes(current))==expected&&File.ReadAllText(backup)=="previous host","switch");
            File.WriteAllText(staged,"unbootable");
            Test(!Install.Swap(current,staged,backup,()=>Install.Launch(probe,"--probe fail",5000),()=>recovered++),"negative launch");
            Test(Release.Digest(File.ReadAllBytes(current))==expected&&recovered==1,"rollback");
            foreach(string name in keep)Test(File.ReadAllText(Path.Combine(dir,name))==name,"personal file "+name);
            Console.WriteLine("PASS real NTFS replacement, ready signal, rollback and all four user files preserved");
            if(args.Length>3&&args[3]=="--live"){
                ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
                try{
                    var remote=Release.Latest(version);
                    Console.WriteLine(remote==null?"LIVE current":"LIVE update "+remote.Version);
                }catch(WebException e){
                    var r=e.Response as HttpWebResponse;
                    if(r==null||r.StatusCode!=HttpStatusCode.NotFound)throw;
                    Console.WriteLine("LIVE GitHub 404 - no published release");r.Close();
                }
            }
            return 0;
        }
    }
}
