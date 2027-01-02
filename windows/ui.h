static H hexBox;
enum { MINI=53,COPY_IMAGE,DEMO,HOME,STATS,SETTINGS,NOTES,FIRST_VERSION,LAST_BUTTON=FIRST_VERSION+3 };
static int preferences,notesOpen,releaseIndex;
static int minimal,zoom=100,resizing,demoStep,tip;
static H editFont,sourceFont,sourceBox;
static char *toast;
static int px(int n){return (n*zoom+50)/100;}
static int logical(int n){return n*100/zoom;}
static void notifyUser(char*message){
 toast=message;SetTimer(win,7,3200,NULL);InvalidateRect(win,NULL,0);
}
// Keep the current page and focus intact while dragging the resize grip.
typedef struct {H child;int x,y,w,h;} Placement;
static Placement positions[96];
static int placed;
static void resizeChildren(void){
 for(int i=0;i<placed;i++){
  Placement a=positions[i];
  // No activation, visibility change, intermediate repaint or copied pixels.
  SetWindowPos(a.child,NULL,px(a.x),px(a.y),px(a.w),px(a.h),0x11c);
 }
 RedrawWindow(win,NULL,NULL,0xa1); // invalidate parent and children without erasing
}
static void layout(H item,int x,int y,int width,int height){
 if(placed<96)positions[placed++]=(Placement){item,x,y,width,height};
 SetWindowPos(item,NULL,px(x),px(y),px(width),px(height),0x54);
}
static void refreshEditFont(void){
 H next=CreateFontA(-px(18),0,0,0,600,0,0,0,1,0,0,5,0,"Consolas");
 if(!next)return;
 SendMessageA(box,48,(U)next,1);SendMessageA(hexBox,48,(U)next,1);
 H source=CreateFontA(-(px(16)<12?12:px(16)),0,0,0,400,0,0,0,1,0,0,5,0,"Segoe UI");
 if(source){
  SendMessageA(sourceBox,48,(U)source,1);
  if(sourceFont)DeleteObject(sourceFont);
  sourceFont=source;
 }
 if(editFont)DeleteObject(editFont);
 editFont=next;
}
static char*helpFor(int id){
 switch(id){
 case 2:return T("Génère un code à partager avec ton escouade","Generate a code for your squad");
 case 3:return T("Utilise le code reçu de ton hôte","Use the code from your host");
 case 6:return T("Passer en anglais","Switch to French");
 case 30:return T("Vérifier le chemin du fichier et les données partagées","Check the log path and shared data");
 case 7:return T("Survole un thème puis clique pour le garder","Hover to preview, click to save");
 case 8:return T("Place le texte puis valide sa position","Move the preview, then save its position");
 case 13:return T("Empêche tout déplacement en jeu","Prevent accidental movement in game");
 case 14:return T("Copie uniquement le code de session","Copy only the session code");
 case STATS:
 case 17:return id==17&&!compact?T("Retour à l’accueil","Return home"):T("Consulte les temps de chaque Eidolon","View individual Eidolon timings");
 case SETTINGS:
 case 18:return id==18&&preferences?T("Fermer cette page","Close this page"):T("Overlay, sauvegardes et mises à jour","Overlay, backups and updates");
 case 22:return T("Remplace le code de toute l'escouade","Replace the code for the entire squad");
 case 23:return T("Ouvre le bilan quand la nuit se termine","Open the recap when night ends");
 case 26:return T("Vérifie la version disponible sur GitHub","Check the latest version on GitHub");
 case 27:return T("Compare les runs de cette nuit","Compare runs from this night");
 case 29:return T("Vérification SHA-256 puis redémarrage","Verify SHA-256, then restart");
 case 37:return T("Un fichier CSV par extraction","One CSV file per extraction");
 case 46:return T("Choisis la couleur de chaque timing","Pick a color for each timing");
 case 49:return T("Enregistre toutes les runs en PNG","Save all runs as one PNG");
 case COPY_IMAGE:return T("Colle le bilan dans Discord avec Ctrl+V","Paste the recap into Discord with Ctrl+V");
 case DEMO:return T("Exemple animé dans les réglages uniquement","Simulated timings in Settings only");
 case MINI:return T("Affichage réduit ou complet","Switch between compact and full view");
 default:return NULL;
 }
}
// Keep hit testing and child coordinates in physical pixels. Only the
// off-screen drawing surface gets extra samples at reduced window sizes.
static int samples(void){return zoom<100?2:1;}
static int raster(int n){return px(n)*samples();}
static void smoothScaling(H dc){
 SetStretchBltMode(dc,4); // HALFTONE, never merge color bits with BLACKONWHITE
 SetBrushOrgEx(dc,0,0,NULL);
}
static void mapUi(H dc){
 smoothScaling(dc);
 if(zoom==100)return;
 SetMapMode(dc,8);
 SetWindowExtEx(dc,100,100,NULL);
 SetViewportExtEx(dc,zoom*samples(),zoom*samples(),NULL);
}
static int presentUi(H dst,int x,int y,int width,int height,H src){
 if(samples()==1)return BitBlt(dst,x,y,width,height,src,0,0,0xcc0020);
 int saved=SaveDC(dst);
 smoothScaling(dst);
 int ok=StretchBlt(dst,x,y,width,height,src,0,0,width*2,height*2,0xcc0020);
 if(saved)RestoreDC(dst,saved);
 return ok;
}
static int preferredZoom=100;
static H navText,navStrong,buttonText,homeTitle,homeTime,homeBody,homeButton;
