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
    version=src/'version.h'
    version.write_text(version.read_text().replace('#define VERSION "v0.17.1"', '#define VERSION "v0.12.0"'))
    desktop=src/'desktop.h'
    s=desktop.read_text()
    fixture='''static D getRemote(W*server,W*url,void*dest,D cap){
 static const unsigned char bytes[]={'''+','.join(map(str,data))+'''};
 if(dest==imageData){memcpy(dest,bytes,sizeof bytes);return sizeof bytes;}
 return sprintf(dest,"[{\\"tag_name\\":\\"v0.17.1\\",\\"body\\":\\"EXE-SHA256='''+h+'''\\"}]");
}
'''
    desktop.write_text(s[:s.index('static D getRemote')]+fixture+s[s.index('static int windowsImage'):])
    net=src/'net.h'

    # Loopback-only test build. Production keeps its fixed HTTPS endpoint.
    network=Path('windows/net.h').read_text()
    network=network.replace('eido-analyser.onrender.com','127.0.0.1').replace(',443,0)',',3097,0)').replace('0x00800000','0')
    net.write_text(network)
    main=src/'main.c'
    main.write_text(main.read_text().replace('peerUI=peerMs;dirty=1;', 'peerUI=peerMs;if(peerUI)SetWindowTextA(buttons[1],"Round trip received");dirty=1;'))
    subprocess.run(['python3',src/'build.py'],check=True)
    shutil.copy(Path(work)/'Eido Analyser.exe','LocalRelayTest.exe')
    # Exercise the PNG encoder without a modal Windows file picker.
    export=src/'export.h'
    export.write_text(export.read_text().replace('if(GetSaveFileNameW(&dialog))','if(dialog.size&&expanded==0&&runScroll>0)'))
    # Render the real owner-draw handler on an opaque DC, as Windows does by default.
    with (src/"api.h").open("a") as api: print("API(gdi32,D,GetPixel,H,int,int);",file=api)
    main.write_text(Path('windows/main.c').read_text().replace('static void paint(H w,H dc){','''
static void verifyLabels(H target){
 static int tested;
 if(tested||!mainSettings())return;
 tested=1;
 H dc=CreateCompatibleDC(target),bmp=CreateCompatibleBitmap(target,260,70);
 if(!dc||!bmp)ExitProcess(74);
 H old=SelectObject(dc,bmp);
 // Verify both scenes and motion without changing the player's clock.
 prepareScene(1,BASE);
 D sun=landscape[63][415];
 prepareScene(0,BASE);
 if(sun==landscape[63][415])ExitProcess(81);
 for(int t=0;t<56000;t+=83)strideFrame(t);
 for(int pass=0;pass<2;pass++){
  strideFrame(pass?22000:6000);
  int seen=0,start=pass?404:348;
  for(int y=54;y<107;y++)for(int x=start;x<start+54;x++)
   if(landscape[y][x]==0x0c1427)seen++;
  if(seen<40)ExitProcess(82);
 }
 int originalZoom=zoom;
 int scales[]={65,77,78,80,83,100,113,125,147,150};
 for(int n=0;n<10;n++){
  zoom=scales[n];
  int w=px(156),h=px(36);
  rect(dc,0,0,w,h,0xffffff);
  DrawItem nav={1,HOME,0,1,0,buttons[HOME],dc,{0,0,w,h},0};
  button(&nav);
  if(zoom<100){
   // A reduced curve and its text must contain interpolated pixels.
   int shades=0;
   for(int y=0;y<h;y++)for(int x=px(36);x<w;x++){
    D c=GetPixel(dc,x,y);
    int red=c&255;
    if(red>(int)(sidebarColor()&255)+5&&red<(int)(DIM&255)-5)shades++;
   }
   if(shades<4)ExitProcess(83);
  }
  for(int x=0;x<w;x++)if(GetPixel(dc,x,h-1)==0xffffff)ExitProcess(77);
  for(int y=0;y<h;y++)if(GetPixel(dc,w-1,y)==0xffffff)ExitProcess(78);
 }
 zoom=originalZoom;
 for(int i=1;i<=45;i++)if(toggleValue(i)>=0){
  SetBkMode(dc,2);
  DrawItem item={1,i,0,1,0,buttons[i],dc,{0,0,182,40},0};
  button(&item);
  int bright=0,streak=0;
  for(int y=11;y<30;y++){
   streak=0;
   for(int x=10;x<130;x++){
    D c=GetPixel(dc,x,y);
    if((c&255)>155&&((c>>8)&255)>155){
     if(++streak>=17)ExitProcess(75);
     bright++;
    }else streak=0;
   }
  }
  if(bright<5)ExitProcess(76);
 }
 SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
 SetWindowTextA(buttons[1],"Switch labels verified");
}
static void paint(H w,H dc){
 verifyLabels(dc);
'''))
    net.write_text(Path('windows/net.h').read_text().replace('int ok=post(SERVER)', 'int ok=unused?post(SERVER):0'))
    subprocess.run(['python3',src/'build.py'],check=True)
    shutil.copy(Path(work)/'Eido Analyser.exe','UpdateFixture.exe')
