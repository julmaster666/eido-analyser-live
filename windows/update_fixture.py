"""CI only. Build disposable Windows updater with a bundled offline response."""
from pathlib import Path
import tempfile, shutil, hashlib, subprocess
with tempfile.TemporaryDirectory() as work:
    src=Path(work)/'windows'
    shutil.copytree('windows',src)
    for name in ['cycle.h','roster.h','timing.h']:
        shutil.copy(name,work)
    data=Path('downloads/EidoAnalyser.exe').read_bytes()
    h=hashlib.sha256(data).hexdigest()
    desktop=src/'desktop.h'
    s=desktop.read_text()
    fixture='''static D getRemote(W*server,W*url,void*dest,D cap){
 static const unsigned char bytes[]={'''+','.join(map(str,data))+'''};
 if(dest==imageData){memcpy(dest,bytes,sizeof bytes);return sizeof bytes;}
 return sprintf(dest,"[{\\"tag_name\\":\\"v0.10.0-beta\\",\\"body\\":\\"EXE-SHA256='''+h+'''\\"}]");
}
'''
    desktop.write_text(s[:s.index('static D getRemote')]+fixture+s[s.index('static int verified'):])
    net=src/'net.h'
    net.write_text(net.read_text().replace('int ok=post(SERVER)', 'int ok=unused?post(SERVER):0'))
    main=src/'main.c'
    main.write_text(main.read_text().replace('static void tick(void){','''static void tick(void){
 char diag[160];sprintf(diag,"status %d error %u size %u",update,lastError,imageSize);SetWindowTextA(win,diag);'''))
    with (src/'api.h').open('a') as f:f.write('API(kernel32,D,GetLastError,void);\n')
    desktop.write_text('static D lastError;\n'+desktop.read_text().replace('DeleteFileW(tmp);return WRITE_ERROR;', 'lastError=GetLastError();DeleteFileW(tmp);return WRITE_ERROR;').replace('if(f==(H)-1)return WRITE_ERROR;', 'if(f==(H)-1){lastError=GetLastError();return WRITE_ERROR;}'))
    subprocess.run(['python3',src/'build.py'],check=True)
    shutil.copy(Path(work)/'Eido Analyser.exe','UpdateFixture.exe')
