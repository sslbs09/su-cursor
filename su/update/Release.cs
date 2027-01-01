using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;

namespace SuCursor {
    internal sealed class Release {
        internal const string Repo = "sslbs09/su-cursor";
        internal const string AssetName = "su-cursor-Windows-x64.zip";
        internal const string Endpoint = "https://api.github.com/repos/" + Repo + "/releases/latest";
        internal const string LatestAsset = "https://github.com/"+Repo+"/releases/latest/download/su-cursor-Windows-x64.json";
        internal const int Limit = 64 * 1024 * 1024;
        public sealed class Asset {
            public string name, digest, state, browser_download_url;
            public long size;
        }
        public sealed class Record {
            public string tag_name;
            public bool prerelease, draft;
            public Asset[] assets;
        }
        internal readonly Version Version;
        internal readonly string Url, Hash;
        internal readonly long Size;
        internal Release(Version version, string url, string hash, long size) {
            Version=version; Url=url; Hash=hash; Size=size;
        }
        internal static string Display(Version version) {
            return version.ToString(version.Build > 0 ? 3 : 2);
        }
        internal static Version ReadVersion(string tag) {
            if (!Regex.IsMatch(tag ?? "", @"\Av?(0|[1-9][0-9]{0,4})\.(0|[1-9][0-9]{0,4})(\.(0|[1-9][0-9]{0,4}))?\z"))
                throw new InvalidDataException("tag");
            Version v=new Version(tag.TrimStart('v'));
            if(v.Major>65535 || v.Minor>65535 || v.Build>65535) throw new InvalidDataException("version");
            return new Version(v.Major,v.Minor,Math.Max(v.Build,0));
        }
        internal static Release Parse(string json, Version current) {
            var r=new JavaScriptSerializer { MaxJsonLength=1024*1024, RecursionLimit=32 }.Deserialize<Record>(json);
            if(r==null || r.draft || r.prerelease)throw new InvalidDataException("not a stable release");
            var version=ReadVersion(r.tag_name);
            if(version<=current)return null;
            var url="https://github.com/"+Repo+"/releases/download/"+r.tag_name+"/"+AssetName;
            Release chosen=null;
            foreach(var a in r.assets ?? new Asset[0]){
                if(a.name!=AssetName)continue;
                if(chosen!=null || a.state!="uploaded" || a.size<1 || a.size>Limit ||
                    a.browser_download_url!=url || !Regex.IsMatch(a.digest ?? "",@"\Asha256:[0-9a-fA-F]{64}\z"))
                    throw new InvalidDataException("asset");
                chosen=new Release(version,url,a.digest.Substring(7),a.size);
            }
            if(chosen==null)throw new InvalidDataException("no Windows package");
            return chosen;
        }
        internal static bool Allowed(Uri url) {
            return url!=null && url.IsAbsoluteUri && url.Scheme=="https" && url.Port==443 &&
                url.UserInfo=="" && (url.Host=="api.github.com" || url.Host=="github.com" ||
                url.Host=="release-assets.githubusercontent.com" || url.Host=="objects.githubusercontent.com" ||
                url.Host=="github-releases.githubusercontent.com");
        }
        internal static byte[] Fetch(string address,long limit, Action<int> progress) {
            Uri uri = new Uri(address);
            var timer=Stopwatch.StartNew();
            for(int hop=0;hop<5 && Allowed(uri);hop++){
                var request=(HttpWebRequest)WebRequest.Create(uri);
                request.AllowAutoRedirect=false;
                request.UserAgent="su-cursor/Windows";request.CachePolicy=new System.Net.Cache.RequestCachePolicy(System.Net.Cache.RequestCacheLevel.NoCacheNoStore);
                request.Accept=uri.Host=="api.github.com"?"application/vnd.github+json":"application/octet-stream";
                request.Timeout=15000; request.ReadWriteTimeout=20000;
                using(var response=(HttpWebResponse)request.GetResponse()){
                    if((int)response.StatusCode>=300 && (int)response.StatusCode<400){
                        uri=new Uri(uri,response.Headers["Location"]);continue;
                    }
                    if(response.StatusCode!=HttpStatusCode.OK || response.ContentLength>limit)
                        throw new InvalidDataException("HTTP");
                    using(var src=response.GetResponseStream())
                    using(var buf=new MemoryStream()){
                        byte[] chunk=new byte[32768];int n,percent=-1;
                        while((n=src.Read(chunk,0,chunk.Length))>0){
                            if(buf.Length+n>limit || timer.Elapsed.TotalMinutes>5)throw new InvalidDataException("download size or deadline");
                            buf.Write(chunk,0,n);
                            int next=(int)(buf.Length*100/limit);
                            if(next!=percent && progress!=null)progress(next);
                            percent=next;
                        }
                        return buf.ToArray();
                    }
                }
            }
            throw new InvalidDataException("redirect");
        }
        internal static Release Latest(Version current) {
            var utf8=new UTF8Encoding(false,true);
            try{return Parse(utf8.GetString(Fetch(Endpoint,1024*1024,null)),current);}
            catch(WebException e){
                var r=e.Response as HttpWebResponse;
                if(r==null || ((int)r.StatusCode!=403 && (int)r.StatusCode!=429))throw;
                r.Close();
                // Same repository, same validation and pinned asset URL.
                return Parse(utf8.GetString(Fetch(LatestAsset,16384,null)),current);
            }
        }
        internal static string Digest(byte[] b){
            using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(b)).Replace("-","");
        }
        internal byte[] Unpack(byte[] raw){
            if(raw.LongLength!=Size || !String.Equals(Digest(raw),Hash,StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("checksum");
            using(var stream=new MemoryStream(raw,false))
            using(var zip=new ZipArchive(stream,ZipArchiveMode.Read)){
                ZipArchiveEntry found=null;
                if(zip.Entries.Count>100)throw new InvalidDataException("too many entries");
                foreach(var entry in zip.Entries){
                    if(!String.Equals(entry.FullName,"su-cursor.exe",StringComparison.OrdinalIgnoreCase))continue;
                    if(found!=null || entry.Name!="su-cursor.exe" || entry.Length<1024 || entry.Length>Limit)
                        throw new InvalidDataException("executable");
                    found=entry;
                }
                if(found==null)throw new InvalidDataException("expected su-cursor.exe");
                var file=new byte[(int)found.Length];
                using(var input=found.Open()){
                    for(int pos=0;pos<file.Length;){
                        int n=input.Read(file,pos,file.Length-pos);
                        if(n<1)throw new InvalidDataException("truncated");
                        pos+=n;
                    }
                    if(input.ReadByte()!=-1)throw new InvalidDataException("length");
                }
                int offset=BitConverter.ToInt32(file,60);
                if(file[0]!=77 || file[1]!=90 || offset<64 || offset>file.Length-26 ||
                    BitConverter.ToUInt32(file,offset)!=0x4550 || BitConverter.ToUInt16(file,offset+4)!=0x8664 ||
                    BitConverter.ToUInt16(file,offset+24)!=0x20b)throw new InvalidDataException("expected AMD64 executable");
                return file;
            }
        }
        internal void Stage(byte[] raw,string path){
            var data=Unpack(raw);
            using(var stream=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                stream.Write(data,0,data.Length);stream.Flush(true);
            }
            var info=FileVersionInfo.GetVersionInfo(path);
            if(info.ProductName!="su-cursor" || info.OriginalFilename!="su-cursor.exe" ||
               new Version(info.FileMajorPart,info.FileMinorPart,info.FileBuildPart)!=Version)
                throw new InvalidDataException("package version or product");
        }
    }
}
