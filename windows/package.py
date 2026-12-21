from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

exe = Path('Eido Analyser.exe').read_bytes()
checksum = sha256(exe).hexdigest()+'  Eido Analyser.exe\n'
archive = Path('Eido-Analyser-0.6-Windows-x64.zip')
with ZipFile(archive,'w') as z:
    for name,data in [('Eido Analyser.exe',exe),('SHA256SUMS',checksum),('Notice.txt',Path('README.md').read_bytes())]:
        z.writestr(ZipInfo(name),data,compress_type=ZIP_DEFLATED,compresslevel=9)
print(sha256(archive.read_bytes()).hexdigest()+'  '+archive.name)
