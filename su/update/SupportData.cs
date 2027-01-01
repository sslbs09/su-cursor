using System;
using System.IO;
using System.Text;
using System.Globalization;
using System.Runtime.InteropServices;

namespace SuCursor {
    // Wire IDs from recent.hpp. Never emit text from a profile, a model or an exception.
    enum LocalEvent {
        Started=1, Linked=2, Ready=3, Stopped=4, WindowFailed=5, TimerFailed=6, WaitFailed=7,
        SaveFailed=8, SaveRecovered=9, StampFailed=10, InputFailed=11, GpuFailed=12, GpuReady=13,
        GpuFallback=14, HotkeyBusy=15,
        PackMissing=20, PackImported=21, PackDuplicate=22, PackInvalid=23, PackFull=24,
        PackWriteFailed=25, PackApplied=26, PackRemoved=27, PackRemoveFailed=28,
        UpdateStarted=30, UpdateReady=31, HelperFailed=32, HelpOpened=33,
        NoUpdate=40, NewVersion=41, NoRelease=42, NetworkFailed=43, PackageRejected=44,
        UpdateFailed=45, Installing=46, ReminderFailed=47, ReminderCurrent=48, ReminderNew=49
    }
    static class SupportData {
        [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]
        static extern int GetPrivateProfileInt(string section,string key,int fallback,string file);
        [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]
        static extern bool WritePrivateProfileString(string section,string key,string value,string file);
        internal static bool Enabled(string path){
            return GetPrivateProfileInt("su-reminders","enabled",0,path)==1;
        }
        internal static bool Save(string path,bool value){
            return WritePrivateProfileString("su-reminders","enabled",value?"1":"0",path)&&Enabled(path)==value;
        }
        internal static string Export(string path,Version version){
            var result=new StringBuilder("su-cursor  "+version+"  /  Windows x64\r\nUTC                     Event\r\n");
            var epoch=new DateTime(1970,1,1,0,0,0,DateTimeKind.Utc);
            int records=0;
            using(var input=new FileStream(path+".recent",FileMode.Open,FileAccess.Read,FileShare.ReadWrite))
            using(var b=new BinaryReader(input)){
                long length=input.Length;
                if(length<12||length>4+128*8||b.ReadUInt32()!=0x31525553)throw new InvalidDataException();
                while(input.Position+8<=length){
                    uint stamp=b.ReadUInt32(); int code=b.ReadInt32();
                    if(!Enum.IsDefined(typeof(LocalEvent),code))continue;
                    result.Append(epoch.AddSeconds(stamp).ToString("yyyy-MM-ddTHH:mm:ssZ",CultureInfo.InvariantCulture))
                          .Append("    ").AppendLine(((LocalEvent)code).ToString());
                    ++records;
                }
            }
            if(records==0)throw new InvalidDataException();
            return result.ToString();
        }
        // This path never reaches package download, staging or installation.
        internal static LocalEvent Probe(string path,Version current,Func<Version,Release> latest){
            try{
                if(!Enabled(path))return LocalEvent.ReminderCurrent;
                return latest(current)==null ? LocalEvent.ReminderCurrent : LocalEvent.ReminderNew;
            }catch(Exception){return LocalEvent.ReminderFailed;}
        }
    }
}
