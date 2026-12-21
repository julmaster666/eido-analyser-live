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
 return sprintf(dest,"[{\\"tag_name\\":\\"v0.7.0-beta\\",\\"body\\":\\"EXE-SHA256='''+h+'''\\"}]");
}
'''
    desktop.write_text(s[:s.index('static D getRemote')]+fixture+s[s.index('static int verified'):])
    subprocess.run(['python3',src/'build.py'],check=True)
    shutil.copy(Path(work)/'Eido Analyser.exe','UpdateFixture.exe')
