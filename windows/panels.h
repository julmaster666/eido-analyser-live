static void roundBox(H dc,int x,int y,int w,int h,D fill,D edge){
 H brush=CreateSolidBrush(fill),pen=CreatePen(0,1,edge);
 H prevBrush=SelectObject(dc,brush),prevPen=SelectObject(dc,pen);
 int diameter=h<=22?h:(w>360&&h>100)?24:16;
 RoundRect(dc,x,y,x+w,y+h,diameter,diameter);
 SelectObject(dc,prevBrush);SelectObject(dc,prevPen);DeleteObject(brush);DeleteObject(pen);
}

#include "color_panel.h"
static int privacy,priorPreferences,priorNotes,priorBrowsing,priorColors;
static int badCode;
static H fieldBrush;
static char opacity[24];
static char *caption(int id){
 switch(id){
 case 2:return T("Créer une session","Create session");
 case 3:return T("Rejoindre","Join session");
 case 4:return mode==1?T("Révoquer le code","Revoke code"):joining?T("Annuler","Cancel"):T("Quitter","Leave session");
 case 5:return autoHud?T("Affichage auto · Oui","Auto overlay · On"):T("Affichage auto · Non","Auto overlay · Off");
 case 6:return english?"English":"Français";
 case 7:return themeName(theme);
 case 22:return T("Nouveau code","New code");
 case 30:return T("Confidentialité et sécurité","Privacy && Security");
 case 31:return !privacy?"GitHub":T("Code source GitHub","GitHub source");
 case 32:return privacy?T("Retour","Back"):T("Voir le chemin","View log path");
 case 33:return T("Réduire","Minimize");
 case 34:return T("Fermer","Close");
 case 23:return autoNight?T("Activé","On"):T("Désactivé","Off");
 case 24:return toTray?T("Activé","On"):T("Désactivé","Off");
 case 25:return diagnostics?T("Activé","On"):T("Désactivé","Off");
 case 28:return autoCheck?T("Au démarrage · Oui","On startup · On"):T("Au démarrage · Non","On startup · Off");
 case 29:return update==INSTALLED?T("Relancer","Restart"):update==READY||update==WRITE_ERROR?T("Installer","Install"):T("Mettre à jour","Update now");
 case 26:if(update==CHECKING)return T("Recherche...","Checking...");if(update==CURRENT)return T("À jour","Up to date");return T("Vérifier les mises à jour","Check for updates");
 case 27:return summary?T("Retour","Back"):T("Bilan de nuit","Night summary");
 case 8:return locked?T("Position verrouillée","Position locked"):placing?T("Valider la position","Save position"):T("Placer sur l'écran","Place on screen");
 case 35:return T("Choisir le dossier","Choose folder");
 case 36:return T("Ouvrir le dossier","Open folder");
 case 40:return showLast?T("Last Limb · Oui","Last Limb · On"):T("Last Limb · Non","Last Limb · Off");
 case 41:return showShrine?T("Autel · Oui","Shrine · On"):T("Autel · Non","Shrine · Off");
 case 39:{static char sizeLabel[40];sprintf(sizeLabel,T("Taille · %d %%","Size · %d%%"),scales[scaleIndex]);return sizeLabel;}
 case 38:return standby?T("Avant la chasse · Oui","Before hunt · On"):T("Avant la chasse · Non","Before hunt · Off");
 case 37:return saveRuns?T("Sauvegarde activée","Saving on"):T("Sauvegarde désactivée","Saving off");
 case 9:return "<";
 case 10:return ">";
 case 11:return T("Dernier","Latest");
 case 12:sprintf(opacity,T("Opacité · %d %%","Opacity · %d%%"),(alpha*100+127)/255);return opacity;
 case 13:return locked?T("Verrouillée","Locked"):T("Libre","Movable");
 case 14:return copiedId==-1?T("Échec copie","Copy failed"):copiedId==14?T("Copié !","Copied!"):T("Copier le code","Copy code");
 case 15:return T("Coller","Paste code");
 case 16:return T("Reconnecter","Reconnect");
 case 17:return compact?T("Statistiques","Statistics"):!hist.count?T("Accueil","Home"):T("Réduire","Collapse");
 case 42:return T("Historique","History");
 case 43:return T("Plus ancien","Older");
 case 44:return T("Plus récent","Newer");
 case 46:return colorsOpen?T("Général","General"):T("Couleurs","Colors");
 case 47:return T("Couleur par défaut","Reset color");
 case 48:return T("Tout réinitialiser","Reset all colors");
 case NOTES:return T("Notes de version","Release notes");
 case FIRST_VERSION:return VERSION;
 case FIRST_VERSION+1:return "v0.17.0";
 case FIRST_VERSION+2:return "v0.16.0";
 case FIRST_VERSION+3:return "v0.15.2";
 case HOME:return T("Accueil","Home");
 case STATS:return T("Statistiques","Statistics");
 case SETTINGS:return T("Réglages","Settings");
 case MINI:return minimal?T("Agrandir","Expand"):T("Compact","Compact");
 case COPY_IMAGE:return T("Copier l’image","Copy image");
 case DEMO:return demoStep?T("Arrêter","Stop"):T("Démo","Demo");
 case 49:return T("Exporter en PNG","Export PNG");
 case 45:return T("Actualiser","Refresh");
 case 18:return browsing?T("Retour","Back"):preferences?T("Terminé","Done"):available()&&!mode&&!hunting?T("Mise à jour","Update"):T("Réglages","Settings");
 case 19:return showClock?T("Activé","On"):T("Désactivé","Off");
 case 20:return T("Recentrer","Reset position");
 case 21:return T("Confirmer","Confirm");
 default:return "";
 }
}
static int smallHome(void);
static int wideHome(void){return compact&&!preferences&&!smallHome();}
static int left(void){return wideHome()?48:preferences||compact?28:112;}
static int smallHome(void){return minimal&&!preferences&&compact;}
static int rail(void){return smallHome()?0:176;}
static int mainSettings(void){return preferences&&!privacy&&!browsing&&!notesOpen;}
// Navigation never changes the frame. Only the explicit compact view uses a smaller one.
enum { FRAME_WIDTH=1326, FRAME_HEIGHT=706, TITLE_HEIGHT=36 };
static int windowWidth(void){return smallHome()?738:FRAME_WIDTH;}
static int designHeight(void){return smallHome()?306:FRAME_HEIGHT;}
// Shared origin for paint, native controls and pointer hit testing.
static int pageX(void){
 int width=mainSettings()||wideHome()?1150:preferences||compact?738:912;
 return rail()+(windowWidth()-rail()-width)/2;
}
static int pageY(void){
 int height=preferences?620:designHeight();
 return TITLE_HEIGHT+(designHeight()-height)/2;
}
static void place(int id,int x,int y,int width){
 H b=id?buttons[id]:box;
 if(id)SetWindowTextA(b,caption(id));
 layout(b,pageX()+x,pageY()+y,width,!id?32:wideHome()&&id!=MINI?60:40);
 InvalidateRect(b,NULL,0);
}
enum { FOOTER_START=237, FOOTER_STEP=36, THEME_STEP=31 };
static int themeTop(void){return designHeight()-THEME_COUNT*THEME_STEP-14;}
static void sidebarItem(int id,int row){
 SetWindowTextA(buttons[id],id==31?"GitHub":caption(id));
 layout(buttons[id],10,designHeight()-FOOTER_START+row*FOOTER_STEP,156,34);
}
static void controls(void){
 placed=0;
 EnableWindow(buttons[9],hist.count>1&&view!=0);
 EnableWindow(buttons[10],view>=0&&view<hist.count-1);
 int l=left();
 for(int i=1;i<=32;i++)ShowWindow(buttons[i],0);
 int width=windowWidth();
 for(int i=33;i<=34;i++)layout(buttons[i],width-44*(35-i),0,44,35);
 for(int i=35;i<=LAST_BUTTON;i++)if(buttons[i])ShowWindow(buttons[i],0);
 if(rail()){
  for(int id=HOME;id<=STATS;id++){
   SetWindowTextA(buttons[id],caption(id));
   layout(buttons[id],10,54+40*(id-HOME),156,36);
  }
 }
 if(rail()&&!themeOpen){
  sidebarItem(NOTES,0);
  sidebarItem(preferences||(!compact&&summary&&hist.count&&!joining)?SETTINGS:18,1);
  sidebarItem(30,2);
  sidebarItem(6,3);
  sidebarItem(7,4);
  SetWindowTextA(buttons[31],"GitHub");
  layout(buttons[31],10,designHeight()-47,156,36);
 }
 ShowWindow(hexBox,0);ShowWindow(box,0);ShowWindow(sourceBox,0);
 if(preferences){
  if(notesOpen){
   place(18,568,22,126);
   for(int i=0;i<4;i++)place(FIRST_VERSION+i,26,106+i*48,146);
   return;
  }
  if(browsing){
   place(18,568,22,126);place(45,408,22,142);EnableWindow(buttons[45],!loading);
   if(!loading&&saved.count){
    place(43,385,519,145);place(44,540,519,146);
    EnableWindow(buttons[43],selected+1<saved.count);EnableWindow(buttons[44],selected>0);
   }
   return;
  }
  if(privacy){
   place(32,26,22,126);place(18,568,22,126);
   layout(sourceBox,pageX()+42,pageY()+147,638,30);
   return;
  }
  if(!themeOpen&&!hunting)place(DEMO,510,22,mode?94:140);
  place(46,318,22,184);place(18,980,22,126);
  place(5,36,151,182);place(38,228,151,182);
  place(19,36,199,182);place(13,228,199,182);
  place(40,36,247,182);place(41,228,247,182);
  place(39,36,295,182);place(12,228,295,182);
  place(8,36,343,182);place(20,228,343,182);
  EnableWindow(buttons[38],autoHud);
  EnableWindow(buttons[8],!hunting&&!locked);EnableWindow(buttons[20],!locked);EnableWindow(buttons[13],!placing);
  if(mode)place(16,609,22,106);
  if(colorsOpen){
   refreshHex();layout(hexBox,pageX()+522,pageY()+422,96,24);place(47,456,486,212);place(48,680,486,240);return;
  }
   for(int i=23;i<=25;i++){
    SetWindowTextA(buttons[i],caption(i));
    layout(buttons[i],pageX()+444,pageY()+96+(i-23)*50,654,50);
   }
   place(37,452,307,175);place(35,636,307,170);place(36,815,307,148);place(42,972,307,120);
   EnableWindow(buttons[42],folder[0]!=0);
   EnableWindow(buttons[36],folder[0]!=0);
   place(26,452,451,231);place(28,691,451,203);
   EnableWindow(buttons[26],update!=CHECKING&&update!=FETCHING&&update!=INSTALLED&&update!=RESTORE_ERROR);
   if(available()&&digest[0]){
    place(29,902,451,188);
    EnableWindow(buttons[29],!mode&&!hunting&&fileState!=2);
   }
  return;
 }
 SetWindowTextA(buttons[31],caption(31));
 if(!rail())layout(buttons[31],width-192,2,94,31);
 if(!compact&&!hist.count&&!joining){
  if(mode!=2)place(32,666,246,184);
  place(17,32,356,148);
  return;
 }
 if(!compact&&summary&&hist.count&&!joining){
  place(COPY_IMAGE,442,56,155);place(49,603,56,150);place(27,758,56,114);return;
 }
 if(wideHome()){
  if(!joining)place(MINI,l+900,32,154);
  if(joining||mode==1){
   place(0,l+50,369,700);
   place(joining?15:14,l+786,355,232);
   place(joining?4:22,l+36,459,306);
   place(joining?21:4,l+712,459,306);
  }else if(!mode){
   place(2,l+36,396,480);place(3,l+538,396,480);
  }else place(4,l+712,459,306);
  if(!joining&&hist.count&&!themeOpen){
   ShowWindow(buttons[STATS],0);SetWindowTextA(buttons[17],caption(17));layout(buttons[17],10,94,156,36);
  }
  EnableWindow(buttons[2],canRead&&netok);EnableWindow(buttons[3],netok);
  return;
 }
 if(compact&&!joining)place(MINI,l+540,6,126);
 if(!rail())place(18,l+540,49,126);
 if(joining){
  place(0,l+22,147,455);place(15,l+494,143,156);
  place(4,l+16,219,192);place(21,l+224,219,426);
 }else{
  if(!mode){place(2,l+16,155,310);place(3,l+338,155,312);}
  else if(mode==1){place(0,l+22,140,455);place(14,l+494,136,156);place(22,l+16,213,196);place(4,l+454,213,196);}
  else place(4,l+454,213,196);
  if(smallHome()||hist.count||!compact){
   if(smallHome())place(17,l+224,213,218);
   else if(compact&&!themeOpen){
    ShowWindow(buttons[STATS],0);SetWindowTextA(buttons[17],caption(17));layout(buttons[17],10,94,156,36);
   }else if(!compact)place(17,573,603,105);
  }
 }
 if(!joining&&!compact&&hist.count)place(27,686,603,186);
 if(!joining&&!compact&&!summary&&hist.count>1)for(int i=9;i<=11;i++)place(i,24+(i-9)*52,603,i==11?112:43);
 EnableWindow(buttons[2],canRead&&netok);EnableWindow(buttons[3],netok);

}
static void sizeWindow(void){
 int width=windowWidth(),height=designHeight();
 int bounds[4],monitor[10]={40};
 if(GetWindowRect(win,bounds)&&GetMonitorInfoW(MonitorFromRect(bounds,2),monitor)){
  int x=bounds[0],y=bounds[1];
  int scale=preferredZoom,fitX=100*(monitor[7]-monitor[5])/width,fitY=100*(monitor[8]-monitor[6])/height;
  if(scale>fitX)scale=fitX;
  if(scale>fitY)scale=fitY;
  if(scale<55)scale=55;
  if(!resizing&&zoom==scale&&x>=monitor[5]&&y>=monitor[6]&&bounds[2]<=monitor[7]&&bounds[3]<=monitor[8]&&bounds[2]-x==px(width)&&bounds[3]-y==px(height))return;
  if(zoom!=scale){zoom=scale;refreshEditFont();}
  width=px(width);height=px(height);
  if(x+width>monitor[7])x=monitor[7]-width;
  if(y+height>monitor[8])y=monitor[8]-height;
  if(x<monitor[5])x=monitor[5];
  if(y<monitor[6])y=monitor[6];
  SetWindowPos(win,NULL,x,y,width,height,4);
 }else SetWindowPos(win,NULL,0,0,px(width),px(height),6);
}
static void panelText(H dc,int x,int y,char*s){label(dc,x,y,tiny,DIM,s);}
#include "history_panel.h"
#include "notes.h"
static void paintPreferences(H dc){
 if(notesOpen){paintNotes(dc);return;}
 if(browsing){paintArchive(dc);return;}
 if(privacy){
  label(dc,176,25,medium,WHITE,T("Confidentialité et sécurité","Privacy and security"));
  roundBox(dc,26,91,670,108,SURFACE,EDGE);
  label(dc,42,104,font,WHITE,T("Accès au jeu","Game access"));
  panelText(dc,42,125,mode==2?T("Client · Aucun fichier de jeu ouvert","Client · No game files open"):
    local?(fileState?T("EE.log · Lecture seule","EE.log · Read-only"):T("EE.log indisponible","EE.log unavailable")):T("Lecture inactive","Not reading"));
  roundBox(dc,26,209,670,160,SURFACE,SURFACE);
  label(dc,42,222,font,OK,info);
  panelText(dc,42,252,T("Solo hors ligne · Aucune donnée de chasse envoyée.","Offline solo · No hunt data sent."));
  panelText(dc,42,275,T("Hôte · Temps et résultats de 16 runs maximum. Aucun pseudo ni ligne brute.","Host · Timings and results for up to 16 runs. No names or raw log lines."));
  panelText(dc,42,298,T("Client · Code, révision, ID temporaire et ping. Accès avec le code.","Client · Code, revision, temporary ID and ping. Anyone with the code can view results."));
  panelText(dc,42,321,T("Relais HTTPS · eido-analyser.onrender.com · Adresse IP visible du serveur.","HTTPS relay · eido-analyser.onrender.com · Server sees your IP address."));
  panelText(dc,42,344,T("Aucun accès à la mémoire du jeu. Aucune automatisation.","No game memory access or gameplay automation."));
  roundBox(dc,26,379,670,174,SURFACE,EDGE);
  panelText(dc,42,391,T("Réglages dans Windows · CSV facultatifs dans le dossier choisi · Connexions en mémoire.","Local settings · Optional CSV files in the chosen folder · Connection history in memory."));
  panelText(dc,42,414,autoCheck?T("GitHub au démarrage et sur demande · Aucun journal transmis.","GitHub on startup and on request · No game logs sent."):T("GitHub sur demande uniquement · Aucun journal transmis.","GitHub only on request · No game logs sent."));
  panelText(dc,42,437,T("Installation manuelle · EXE non signé · SHA-256 vérifié avant remplacement.","Manual install · Unsigned EXE · SHA-256 checked before replacement."));
  panelText(dc,42,460,T("Outil indépendant, non approuvé par Digital Extremes. Utilisation à tes risques.","Unofficial tool. Not endorsed by Digital Extremes. Use at your own risk."));
  label(dc,42,510,mono,GOLD,"Eido Analyser  " VERSION);
  panelText(dc,42,484,T("Merci à Ban pour les tests bêta.","Thanks to Ban for beta testing."));
  label(dc,296,510,font,WHITE,T("Créé par Rainbow","Created by Rainbow"));return;
 }
 label(dc,26,22,big,WHITE,T("Réglages","Settings"));
 panelText(dc,28,61,persistError?T("Échec de sauvegarde","Save failed"):T("Préférences enregistrées localement","Preferences saved locally"));
 roundBox(dc,22,91,402,305,SURFACE,SURFACE);
 label(dc,38,106,medium,WHITE,T("Overlay en jeu","In-game overlay"));
 roundBox(dc,22,405,402,152,SURFACE,SURFACE);
 panelText(dc,38,413,placing?T("Déplace puis valide","Drag, then save"):T("Aperçu de l'overlay","Overlay preview"));
 drawOverlay(dc);
 if(demoStep&&!hunting){
  int stage=demoStep/2;
  if(stage<1)rect(dc,40,465,361,24,SURFACE);
  if(stage<7)rect(dc,225,465,176,24,SURFACE);
  if(stage<6)rect(dc,40+71*(stage>1?stage-1:0),490,362-71*(stage>1?stage-1:0),26,SURFACE);
  if(stage<6)rect(dc,40,516,362,28,SURFACE);
 }
 if(colorsOpen){paintColors(dc);return;}
 SetViewportOrgEx(dc,raster(pageX()+410),raster(pageY()),NULL);
 {
  roundBox(dc,26,91,670,160,SURFACE,SURFACE);
  roundBox(dc,26,260,670,136,SURFACE,SURFACE);
  label(dc,42,266,buttonText,WHITE,T("Sauvegarde des runs · Solo et hôte","Run backups · Solo and host"));
  panelText(dc,42,285,T("Un CSV par extraction · Timings et résultats uniquement.","One CSV per extraction · Timings and results only."));
  if(folder[0]){
   int r[]={42,350,680,369};SelectObject(dc,tiny);SetTextColor(dc,DIM);
   DrawTextW(dc,folder,-1,r,32|0x800|0x4000);
  }
  if(archiveResult)panelText(dc,42,371,archiveResult<0?T("Dossier inaccessible ou chemin trop long.","Folder unavailable or path too long."):T("Run enregistrée dans le dossier choisi.","Run saved in the selected folder."));
  else if(diagnostics){
   int x=42;
   for(int i=7;i>=0;i--){
    D e=(events>>(i*4))&15;if(!e)continue;
    label(dc,x,371,tiny,e==1?OK:GOLD,e==1?T("En ligne","Online"):e==2?T("Hors ligne","Offline"):e==3?T("Essai","Retry"):T("Arrêt","Stop"));x+=78;
   }
  }else panelText(dc,42,371,saveRuns?T("Sauvegarde locale activée.","Local backups enabled."):T("Sauvegarde locale désactivée.","Local backups disabled."));
  roundBox(dc,26,405,670,152,SURFACE,SURFACE);
  label(dc,42,417,buttonText,WHITE,T("Installée · " VERSION,"Installed · " VERSION));
  char lineText[96];
  sprintf(lineText,"GitHub   %s",update==CHECKING||update==UNAVAILABLE||update==IDLE?"--":latest);
  label(dc,350,417,buttonText,available()?GOLD:WHITE,lineText);
  char*statusText=T("Vérifie si une nouvelle version est disponible sur GitHub.","Check GitHub manually or on startup.");
  switch(update){
   case CHECKING:statusText=T("Recherche sur GitHub...","Checking GitHub...");break;
   case CURRENT:statusText=T("À jour","Up to date");break;
   case OLDER:statusText=T("Version installée plus récente.","Installed version is newer.");break;
   case NEWER:statusText=mode||hunting?T("Quitte la session après la chasse pour installer.","Finish the hunt and leave the session to update."):digest[0]?T("Après vérification, redémarrage automatique et suppression de l’ancien EXE.","After verification, the app restarts automatically and removes the old EXE."):T("Empreinte absente · Téléchargement bloqué","Missing checksum · Download blocked");break;
   case UNAVAILABLE:
    sprintf(lineText,"%s  ·  %s %u",T("Échec de la vérification","Check failed"),lastHttp?"HTTP":"WinHTTP",lastHttp?lastHttp:remoteError);
    statusText=lineText;break;
   case FETCHING:{
    D bytes=progressBytes,total=progressTotal;
    int percent=total&&bytes<=total?(int)(bytes*100/total):0;
    if(progressVerify)sprintf(lineText,"%s",T("Vérification SHA-256...","Verifying SHA-256..."));
    else if(total&&bytes<=total)sprintf(lineText,"%s   %d%%   ·   %u / %u KiB",T("Téléchargement","Downloading"),percent,(bytes+1023)/1024,(total+1023)/1024);
    else sprintf(lineText,"%s   %u KiB",T("Téléchargement","Downloading"),(bytes+1023)/1024);
    statusText=lineText;
    rect(dc,42,538,634,5,EDGE);
    if(percent)rect(dc,42,538,634*percent/100,5,OK);
    break;
   }
   case FAILED:statusText=T("Échec du téléchargement ou du SHA-256 · Installation bloquée.","Download or checksum failed · Installation blocked.");break;
   case READY:statusText=hunting||mode?T("Attends la fin de la chasse et quitte le partage pour installer.","Finish the hunt and leave the shared session to install."):T("SHA-256 vérifié · Installation en attente","SHA-256 verified · Waiting to install");break;
   case INSTALLED:statusText=restartFailed?T("Relance impossible · Vérifie le fichier installé.","Restart failed · Check the installed file."):T("Installation vérifiée · Redémarrage...","Installation verified · Restarting...");break;
   case WRITE_ERROR:statusText=T("Échec · Vérifie les droits du dossier et l'espace disponible.","Failed · Check folder permissions and available space.");break;
   case RESTORE_ERROR:statusText=T("Vérifie le dossier · Ancien EXE conservé en .bak","Check the app folder · Original saved as .bak");break;
  }
  panelText(dc,42,510,statusText);
  SetViewportOrgEx(dc,raster(pageX()),raster(pageY()),NULL);
 }
}
#include "home.h"
static void sessionPanel(H dc,int l){
 if(wideHome()){homePanel(dc);return;}
 int cycle=l+278,bar=239;
 int inset=l+16;
 H body=tiny;
 label(dc,l,16,big,WHITE,compact?T("Accueil","Home"):T("Statistiques","Statistics"));label(dc,l+16,54,font,mode&&state!=1?GOLD:DIM,info);
 D health=mode==2?(syncUI==1?0xace765:GOLD):fileState==1&&local?0xace765:fileState==2?GOLD:0x5279ff;
 roundBox(dc,l,61,9,9,health,health);
 if(mode==2&&state!=1&&!hunting){
  int dot=(int)(GetTickCount64()/300%3);
  for(int k=0;k<3;k++)roundBox(dc,l+229+k*9,61,6,6,k==dot?OK:EDGE,EDGE);
 }
 D c=phase.day?GOLD:OK;
 label(dc,cycle,20,body,c,phase.day?T("NUIT DANS","NIGHT IN"):T("JOUR DANS","DAWN IN"));
 label(dc,cycle+bar-102,17,mono,WHITE,countdown);
 int filled=(bar-6)*phase.progress/1000;
 roundBox(dc,cycle,46,bar,7,PANEL,EDGE);
 roundBox(dc,cycle,46,filled+6,7,c,c);
 // Use a shared pixel center for the badge and its mark, independent of font bearings.
 int saved=SaveDC(dc);
 if(saved){
  int cx=raster(cycle+3+filled),cy=(raster(46)+raster(53))/2;
  SetMapMode(dc,1);
  int radius=raster(11);
  roundBox(dc,cx-radius,cy-radius,2*radius+1,2*radius+1,BASE,EDGE);
  if(phase.day){
   int r=raster(3),ray=raster(7),diag=raster(5);
   roundBox(dc,cx-r,cy-r,2*r+1,2*r+1,c,c);
   for(int sign=-1;sign<=1;sign+=2){
    for(int k=ray-1;k<=ray;k++){
     rect(dc,cx+sign*k,cy,1,1,c);
     rect(dc,cx,cy+sign*k,1,1,c);
    }
    for(int k=diag-1;k<=diag;k++){
     rect(dc,cx+sign*k,cy-k,1,1,c);
     rect(dc,cx+sign*k,cy+k,1,1,c);
    }
   }
  }else{
   int r=raster(6),shift=raster(3);
   roundBox(dc,cx-r,cy-r,2*r+1,2*r+1,c,c);
   roundBox(dc,cx-r+shift,cy-r-shift,2*r+1,2*r+1,BASE,BASE);
  }
  RestoreDC(dc,saved);
 }
 char cycleLabel[80];
 sprintf(cycleLabel,"Cetus  /  %s  ·  %s",phase.day?T("Jour","Day"):T("Nuit","Night"),phase.observed?"EE.log":T("Estimation","Estimate"));
 label(dc,cycle,61,body,DIM,cycleLabel);
 roundBox(dc,l,92,666,smallHome()?170:184,SURFACE,mix(EDGE,OK,transition));
 roundBox(dc,inset,92,64+transition*6,3,OK,OK);
 if(joining||mode==1)roundBox(dc,l+12,joining?143:136,470,40,0x1d1410,copiedId==14?OK:EDGE);
 if(joining){
  label(dc,inset,107,medium,WHITE,T("Code de l'hôte","Host code"));
  label(dc,inset,189,body,badCode?GOLD:DIM,badCode?T("Code invalide. Vérifie les 32 caractères.","Invalid code. Check all 32 characters."):
    T("Colle le code, puis confirme ou appuie sur Entrée.","Paste your host's code, then confirm or press Enter."));
 }else if(mode==1){
  label(dc,inset,104,font,WHITE,T("Code de session","Session code"));
  label(dc,inset,181,body,DIM,retireUI==1?T("Révocation en cours...","Revoking previous code..."):retireUI<0?T("Ancien code hors ligne sous 13 s après le dernier envoi.","Old code expires within 13 s of last upload."):copiedId==14?T("Code copié dans le presse-papiers.","Code copied to clipboard."):state==1?T("Même code pour toute l'escouade, entre les runs aussi.","Same code for the whole squad, across runs."):T("En attente du relais...","Waiting for relay..."));
 }else{
  label(dc,inset,108,medium,WHITE,mode==2?T("Session partagée","Shared session"):retireUI==1?T("Solo · Révocation...","Solo · Revoking code..."):retireUI<0?T("Solo · Expiration sous 13 s après le dernier envoi","Solo · Expires within 13 s of last upload"):T("Solo automatique","Automatic solo"));
  if(!mode){

   if(smallHome())return;
   label(dc,inset,211,body,DIM,T("Partage des temps et résultats via le relais pendant 50 min (16 runs max.).","Creating a session shares up to 16 runs of timings and results over 50 minutes via the relay."));
   label(dc,inset,235,body,DIM,T("Accès avec le code. Aucun pseudo ni contenu brut du journal transmis.","Anyone with the code can view them. No names or raw log lines."));
  }else{
   char measurement[100];
   if(peerUI&&state==1)sprintf(measurement,T("Aller-retour vers l'hôte via le relais  ·  %d ms","Round trip to host via relay  ·  %d ms"),peerUI);
   else sprintf(measurement,"%s",T("Aller-retour vers l'hôte  ·  en attente","Host round trip  ·  awaiting sample"));
   if(!smallHome())label(dc,inset,210,font,OK,measurement);
   label(dc,inset,152,body,DIM,T("Timings de l'hôte · Reconnexion automatique","Host timings · Automatic reconnect"));
   label(dc,inset,179,body,DIM,T("Quitter la session réactive le mode solo.","Leave the session to resume automatic solo."));
  }
 }
}
#include "recap.h"
static void paintBosses(H dc,Run*r,int top){
 char s[400];
  label(dc,34,top,tiny,DIM,"EIDOLON");label(dc,178,top,tiny,GOLD,"WATER LIMB");
  for(int k=0;k<5;k++){sprintf(s,T("PARTIE %d","LIMB %d"),k+2);label(dc,271+87*k,top,tiny,DIM,s);}
  label(dc,735,top,tiny,GOLD,"CAPSHOT");
  for(int j=0;j<3;j++){
   Boss*b=r->boss+j;int y=top+23+j*75;
   rect(dc,24,y,848,68,PANEL);rect(dc,24,y,3,68,b->spawn?(b->result==2?0x5279ff:b->result?OK:GOLD):PANEL);
   silhouette(dc,44,y+32,j);label(dc,62,y+9,font,WHITE,name(j));label(dc,62,y+37,tiny,b->result==2?0x5279ff:DIM,b->spawn?(r->exit&&!b->result?T("Inachevé","Unfinished"):result(b->result)):"--");
   splitText(dc,r,j,0,178,y+8,GOLD);
   for(int k=1;k<(j?6:4);k++){int x=limb(b,k);splitText(dc,r,j,k,271+(k-1)*87,y+8,x==NONE?DIM:WHITE);}
   splitText(dc,r,j,6,735,y+8,WHITE);
   sprintf(s,"%s  %s",T("Dernière partie","Last limb time"),fmt(lastLimbTime(r,j)));label(dc,178,y+37,tiny,fastestSplit(&hist,r,j,7)?OK:DIM,s);
   if(j&&b->shrine){
    sprintf(s,"%s  %s     %s",T("Autel","Shrine"),fmt(shrineTime(r,j)),T("Éclats","Shards"));
    label(dc,386,y+37,tiny,fastestSplit(&hist,r,j,8)?OK:DIM,s);
    for(int k=0;k<4;k++)if(b->shards[k])label(dc,595+65*k,y+37,tiny,WHITE,fmt(b->shards[k]-(k?b->shards[k-1]:b->shrine)));
   }
  }
}
#include "run_list.h"
#include "export.h"
