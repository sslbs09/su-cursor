"""Build a local, signed Android package with the Android SDK and NDK."""
import hashlib, json, os, platform, secrets, shutil, subprocess, sys, tempfile, zipfile
import xml.etree.ElementTree as ET
from pathlib import Path
here=Path(__file__).resolve().parent
root=here.parent
sdk=Path(os.environ['ANDROID_HOME'])
bt=sdk/'build-tools'/'36.0.0'
platform_jar=sdk/'platforms/android-36/android.jar'
ndk=Path(os.environ.get('ANDROID_NDK_HOME',sdk/'ndk/28.2.13676358'))
windows=os.name=='nt'
host={'Windows':'windows','Darwin':'darwin','Linux':'linux'}[platform.system()]+'-x86_64'
def exe(path):
    return str(path)+('.exe' if windows else '')
cc=exe(ndk/'toolchains/llvm/prebuilt'/host/'bin/clang++')
out=Path(os.environ.get('SU_ANDROID_OUT',here/'build')).resolve()
out.mkdir(exist_ok=True,parents=True)
def run(*args):
    subprocess.run([str(a) for a in args],check=True,cwd=out)
libs=[]
sources=[here/'native.cpp',*root.glob('su/*.hpp'),*root.glob('mac/*.hpp'),here/'build.py']
for abi,triple in [('arm64-v8a','aarch64'),('x86_64','x86_64'),('armeabi-v7a','armv7a')]:
    target=out/'lib'/abi/'libsu.so'
    target.parent.mkdir(exist_ok=True,parents=True)
    libs.append(target)
    if target.is_file() and all(f.stat().st_mtime<=target.stat().st_mtime for f in sources):continue
    print('Building',abi,flush=True)
    run(cc,'--target='+triple+'-linux-android' + ('eabi' if abi=='armeabi-v7a' else '')+'26',
        '-std=c++17','-fPIC','-fvisibility=hidden','-shared','-static-libstdc++','-O3',
        '-ffp-contract=off','-Wl,-z,max-page-size=16384','-Wl,--no-undefined','-Wl,-soname,libsu.so',
        '-Wl,--gc-sections','-ffunction-sections','-fdata-sections','-s','-I'+str(root/'su'),
        '-I'+str(root/'mac'),here/'native.cpp','-ljnigraphics','-landroid','-o',target)
if '--native' in sys.argv:sys.exit()
with tempfile.TemporaryDirectory(dir=out) as td:
    t=Path(td); gen=t/'gen';res=t/'res';classes=t/'classes';dex=t/'dex'
    for path in [gen,classes,dex]:path.mkdir()
    shutil.copytree(here/'res',res)
    pictures=res/'drawable-nodpi';pictures.mkdir(exist_ok=True)
    for name in ['Mark']+['Look'+str(n) for n in range(8)]:
        shutil.copyfile(root/'mac'/(name+'.png'),pictures/(name.lower()+'.png'))
    labels=(root/'mac/Labels.js').read_text(encoding='utf-8')
    text=json.loads(labels[labels.index('{'):labels.rindex('}')+1])
    for line in (here/'mobile.txt').read_text(encoding='utf-8').splitlines():
        if not line:continue
        key,*words=line.split('|')
        assert len(words)==6 and all(words),key
        text[key]=words
    assert not any(len(v)!=6 for v in text.values())
    (res/'raw').mkdir()
    for name in ('Luna','Lily'):
        shutil.copyfile(root/'examples'/'SuPacks'/(name+'.supack'),res/'raw'/(name.lower()+'.supack'))
    (res/'raw/words.json').write_text(json.dumps(text,ensure_ascii=False),encoding='utf-8')
    aapt=exe(bt/'aapt2')
    assets=t/'assets';assets.mkdir()
    shutil.copyfile(root/'docs/Start.html',assets/'Start.html')
    run(aapt,'compile','--dir',res,'-o',t/'compiled.zip')
    run(aapt,'link','-I',platform_jar,'--manifest',here/'AndroidManifest.xml','--java',gen,'-A',assets,
        '--min-sdk-version','26','--target-sdk-version','36','-o',t/'resources.apk',t/'compiled.zip')
    src=[*here.glob('src/**/*.java'),*gen.glob('**/*.java')]
    run('javac','-encoding','UTF-8','-source','8','-target','8','-Xlint:-options','-bootclasspath',
        os.pathsep.join(map(str,[platform_jar,bt/'core-lambda-stubs.jar'])),'-d',classes,*src)
    run('jar','cf',t/'classes.jar','-C',classes,'.')
    run('java','-cp',bt/'lib/d8.jar','com.android.tools.r8.D8','--min-api','26',
        '--release','--lib',platform_jar,'--output',dex,t/'classes.jar')
    apk=t/'unsigned.apk'
    shutil.copyfile(t/'resources.apk',apk)
    with zipfile.ZipFile(apk,'a') as z:
        for source in dex.glob('*.dex'):z.write(source,source.name,compress_type=zipfile.ZIP_DEFLATED)
        for lib in libs:z.write(lib,lib.relative_to(out).as_posix(),compress_type=zipfile.ZIP_STORED)
    run(exe(bt/'zipalign'),'-P','16','-f','4',apk,t/'aligned.apk')
    store=out/'local-test.p12'
    pwd=out/'local-test.password'
    if not store.exists():
        pwd.write_text(secrets.token_hex(24),encoding='ascii')
        if not windows:pwd.chmod(0o600)
        run('keytool','-genkeypair','-storetype','PKCS12','-keystore',store,'-storepass:file',pwd,
            '-keyalg','RSA','-keysize','3072','-validity','7300','-alias','preview',
            '-dname','CN=su-cursor Android local preview, O=Neatb')
        if not windows:store.chmod(0o600)
    signer=['java','-jar',bt/'lib/apksigner.jar']
    signed=t/'su-cursor-Android.apk'
    run(*signer,'sign','--ks',store,'--ks-pass','file:'+str(pwd),'--out',signed,t/'aligned.apk')
    run(*signer,'verify','--verbose',signed)
    run(exe(bt/'zipalign'),'-c','-P','16','4',signed)
    final=out/signed.name
    signed.replace(final)
    manifest=ET.parse(here/'AndroidManifest.xml').getroot()
    android='{http://schemas.android.com/apk/res/android}'
    release={'file':final.name,'packageName':manifest.attrib['package'],
             'versionCode':int(manifest.attrib[android+'versionCode']),
             'versionName':manifest.attrib[android+'versionName'],'size':final.stat().st_size,
             'sha256':hashlib.sha256(final.read_bytes()).hexdigest()}
    descriptor=t/'su-cursor-Android.json'
    descriptor.write_text(json.dumps(release,indent=2)+'\n',encoding='utf-8')
    descriptor.replace(final.with_suffix('.json'))
    print(final,release['size'],release['sha256'])
