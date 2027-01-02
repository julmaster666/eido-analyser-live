#include "cetus.h"
static void disc(H dc,int x,int y,int radius,D ink){
 H brush=CreateSolidBrush(ink),pen=CreatePen(0,1,ink);
 H oldBrush=SelectObject(dc,brush),oldPen=SelectObject(dc,pen);
 Ellipse(dc,x-radius,y-radius,x+radius,y+radius);
 SelectObject(dc,oldPen);SelectObject(dc,oldBrush);DeleteObject(pen);DeleteObject(brush);
}
static void drawCountdown(H dc,D light){
 label(dc,76,151,homeTime,WHITE,countdown);
 int progress=phase.progress*370/1000;
 roundBox(dc,78,215,380,6,PANEL,PANEL);
 roundBox(dc,78,215,progress+6,6,light,light);
 disc(dc,83+progress,218,5,light);
}
static void countdownBounds(int *area){
 area[0]=px(pageX()+70);area[1]=px(pageY()+148);
 area[2]=px(pageX()+464);area[3]=px(pageY()+228);
}
// Most ticks only update the clock. Fall back to normal painting for any
// additional damage (resize, focus change, session or theme transition).
static int paintCountdown(H target){
 int clip[4],area[4];
 if(!wideHome()||GetClipBox(target,clip)!=2)return 0;
 countdownBounds(area);
 for(int i=0;i<4;i++)if(clip[i]!=area[i])return 0;
 int width=area[2]-area[0],height=area[3]-area[1];
 H dc=CreateCompatibleDC(target),bmp=dc?CreateCompatibleBitmap(target,width*samples(),height*samples()):NULL;
 H old=bmp?SelectObject(dc,bmp):NULL;
 int ok=0;
 if(old){
  rect(dc,0,0,width*samples(),height*samples(),mix(SURFACE,OK,1));
  SetBkMode(dc,1);mapUi(dc);
  SetViewportOrgEx(dc,(px(pageX())-area[0])*samples(),(px(pageY())-area[1])*samples(),NULL);
  drawCountdown(dc,phase.day?GOLD:OK);
  SetViewportOrgEx(dc,0,0,NULL);SetMapMode(dc,1);
  ok=presentUi(target,area[0],area[1],width,height,dc);
  SelectObject(dc,old);
 }
 if(bmp)DeleteObject(bmp);
 if(dc)DeleteDC(dc);
 return ok;
}
static void cetusBanner(H dc){
 D light=phase.day?GOLD:OK,sky=mix(SURFACE,OK,1);
 roundBox(dc,48,105,1054,169,sky,sky);
 drawLandscape(dc);
 label(dc,78,126,buttonText,light,phase.day?T("CETUS   /   NUIT DANS","CETUS   /   NIGHT IN"):T("CETUS   /   JOUR DANS","CETUS   /   DAWN IN"));
 drawCountdown(dc,light);
 label(dc,78,233,tiny,WHITE,phase.observed?T("Synchronisé avec EE.log","Synced with EE.log"):T("Horaire estimé","Estimated cycle"));
}
static void homePanel(H dc){
 label(dc,48,19,homeTitle,WHITE,T("Accueil","Home"));
 D health=mode==2?(syncUI==1?OK:GOLD):fileState==1&&local?0xace765:GOLD;
 disc(dc,54,76,5,health);
 label(dc,69,65,font,DIM,info);
 cetusBanner(dc);
 roundBox(dc,48,294,1054,243,SURFACE,SURFACE);
 if(joining||mode==1){
  label(dc,84,315,medium,WHITE,joining?T("Code de l’hôte","Host code"):T("Code de session","Session code"));
  roundBox(dc,84,355,730,60,0x1d1410,copiedId==14?OK:EDGE);
  char *hint=joining?(badCode?T("Code invalide. Vérifie les 32 caractères.","Invalid code. Check all 32 characters."):T("Colle le code puis appuie sur Entrée.","Paste the code and press Enter.")):
   retireUI==1?T("Révocation en cours…","Revoking previous code…"):retireUI<0?T("Ancien code hors ligne sous 13 s après le dernier envoi.","Old code expires within 13 s of last upload."):copiedId==14?T("Code copié !","Code copied!"):state==1?T("Même code pour toute l’escouade, entre les runs aussi.","Same code for the whole squad, across runs."):T("En attente du relais…","Waiting for relay…");
  label(dc,84,425,font,joining&&badCode?GOLD:DIM,hint);
 }else if(!mode){
  label(dc,84,318,medium,WHITE,retireUI==1?T("Révocation en cours…","Revoking code…"):retireUI<0?T("Expiration du code sous 13 s","Code expires within 13 s"):T("Solo automatique","Automatic solo"));
  label(dc,84,355,homeBody,DIM,T("Joue en solo ou partage tes temps avec ton escouade.","Hunt solo or share live timings with your squad."));
  label(dc,84,475,font,DIM,T("Le code donne accès aux temps et résultats pendant 50 min (16 runs max.).","Anyone with the code can view timings and results for 50 minutes (up to 16 runs)."));
  label(dc,84,500,font,DIM,T("Aucun pseudo ni contenu brut du journal transmis.","No player names or raw log lines are shared."));
 }else{
  label(dc,84,322,medium,WHITE,T("Session partagée","Shared session"));
  label(dc,84,372,homeBody,DIM,T("Temps de l’hôte · Reconnexion automatique","Host timings · Automatic reconnect"));
  char latencyLabel[120];
  if(peerUI&&state==1)sprintf(latencyLabel,T("Aller-retour vers l’hôte via le relais  ·  %d ms","Round trip to host via relay  ·  %d ms"),peerUI);
  else sprintf(latencyLabel,"%s",T("Mesure de latence en attente","Waiting for latency measurement"));
  label(dc,84,413,homeBody,OK,latencyLabel);
  label(dc,84,475,font,DIM,T("Quitter réactive le mode solo.","Leave the session to resume solo mode."));
 }
 glyph(dc,0xe72e,61,583,OK);
 char *statusLine=mode?(syncUI==1?T("Relais synchronisé","Relay synced"):syncUI==3?T("Hôte hors ligne","Host offline"):T("Synchronisation…","Syncing…")):T("Lecture seule   /   EE.log","Read-only   /   EE.log");
 if(phase.day&&notice&&!joining)statusLine=notice==1?T("Connexion rétablie","Connection restored"):T("Connexion perdue · Nouvelle tentative…","Disconnected · Retrying…");
 label(dc,85,572,buttonText,notice==2?GOLD:WHITE,statusLine);
 label(dc,85,598,font,DIM,mode==2?T("Mode client · Aucun fichier de jeu ouvert.","Client mode opens no game files."):T("Seul EE.log est lu pour les temps. Aucune modification du jeu.","Only EE.log is read for timings. No game files are modified."));
}
