import os,re,subprocess,tempfile,pathlib
os.chdir(pathlib.Path(__file__).parent)
with tempfile.TemporaryDirectory() as d:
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
 flags='-fexec-charset=WINDOWS-1252 -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-parameter -fshort-wchar -mabi=ms -mno-red-zone -fno-ident -fno-asynchronous-unwind-tables -fno-stack-protector -fno-jump-tables -fno-tree-switch-conversion -ffreestanding -fpie -fno-merge-constants -Wframe-larger-than=3000'.split()
 subprocess.run(['gcc',*flags,'-c','main.c','-o',d+'/main.o'],check=True)
 subprocess.run(['ld','-mi386pep','--no-insert-timestamp','--subsystem','windows:6.02','--nxcompat','--dynamicbase','--high-entropy-va','-e','start','-s',d+'/main.o',*archives,'-o','../Eido Analyser.exe'],check=True)
