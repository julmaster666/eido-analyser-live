import os,re,subprocess,tempfile,pathlib
os.chdir(pathlib.Path(__file__).parent)
with tempfile.TemporaryDirectory() as d:
 import base64,zlib
 art=zlib.decompress(base64.b64decode(pathlib.Path("cetus/scene.b64").read_bytes()))
 offset=2*(768+576*169)
 for _ in range(48*64):
  left,count=art[offset:offset+2]
  assert left+count<=64
  offset+=2+count
 assert offset==len(art)
 pathlib.Path(d+"/scene.bin").write_bytes(art)
 libs={}
 for dll,fn in re.findall(r'^API\((\w+),[^,]+,(\w+),',open('api.h').read(),re.M):
  libs.setdefault(dll,[]).append(fn)
 archives=[]
 for dll,names in libs.items():
  path=d+'/'+dll
  open(path+'.def','w').write('LIBRARY '+dll+'.dll\nEXPORTS\n'+'\n'.join(names)+'\n')
  # Generate only the import archive; no local DLL implementation required.
  r=subprocess.run(['ld','-mi386pep','--dll','--out-implib',path+'.a',path+'.def','-o',path+'.dll'],capture_output=True)
  if not os.path.isfile(path+'.a'):raise RuntimeError(r.stderr)
  archives.append(path+'.a')
 flags='-fexec-charset=WINDOWS-1252 -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-parameter -fshort-wchar -mabi=ms -mno-red-zone -fno-ident -fno-asynchronous-unwind-tables -fstack-protector-strong -mstack-protector-guard=global -fno-jump-tables -fno-tree-switch-conversion -ffreestanding -fpie -fno-merge-constants -Wframe-larger-than=3000'.split()
 subprocess.run(['gcc',*flags,'-c','main.c','-o',d+'/main.o'],check=True)
 from resources import resources
 rva=0
 for attempt in range(2):
  open(d+'/res.bin','wb').write(resources(rva))
  subprocess.run(['as','-o',d+'/res.o'],input=f'.section .rodata,"a"\n.global cetusArt\ncetusArt:\n.incbin "{d}/scene.bin"\n.section .rsrc,"a"\n.incbin "{d}/res.bin"\n',text=True,check=True)
  subprocess.run(['ld','-mi386pep','--no-insert-timestamp','--subsystem','windows:6.02','--nxcompat','--dynamicbase','--high-entropy-va','-e','start','-s',d+'/main.o',d+'/res.o',*archives,'-o','../Eido Analyser.exe'],check=True)
  sections=subprocess.check_output(['objdump','-p','../Eido Analyser.exe'],text=True)
  addr=int(re.search(r'Entry 2 ([0-9a-f]+)',sections)[1],16)
  if attempt:assert addr and addr==rva
  rva=addr
