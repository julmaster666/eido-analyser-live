static int preferences,hosting,badCode;
static H fieldBrush,sourceBox;
static char opacity[24];
static char *caption(int id){
 switch(id){
 case 1:return "Solo";
 case 2:return T("Créer un code","Create code");
 case 3:return T("Rejoindre","Join session");
 case 4:return joining||hosting?T("Annuler","Cancel"):T("Quitter","Leave session");
 case 5:return shown?T("Masquer l'overlay","Hide overlay"):T("Afficher l'overlay","Show overlay");
 case 6:return english?"English":"Français";
 case 7:return theme?T("Violet","Violet"):T("Jade","Jade");
 case 8:return site?"48.099 s":"48.109 s";
 case 9:return "<";
 case 10:return ">";
 case 11:return T("Dernier","Latest");
 case 12:sprintf(opacity,"%d %%",(alpha*100+127)/255);return opacity;
 case 13:return locked?T("Verrouillée","Locked"):T("Déplaçable","Movable");
 case 14:return copiedId==14?T("Copié !","Copied!"):T("Copier le code","Copy code");
 case 15:return T("Coller","Paste code");
 case 16:return T("Reconnecter","Reconnect");
 case 17:return compact?T("Statistiques","Statistics"):T("Réduire","Collapse");
 case 18:return preferences?T("Terminé","Done"):T("Réglages","Settings");
 case 19:return showClock?T("Activé","On"):T("Désactivé","Off");
 case 20:return T("Replacer","Reset position");
 case 21:return hosting?T("Créer la session","Start hosting"):T("Confirmer","Confirm");
 default:return "";
 }
}
static int left(void){return preferences||compact?28:112;}
static void place(int id,int x,int y,int width){
 H b=id?buttons[id]:box;
 if(id)SetWindowTextA(b,caption(id));
 SetWindowPos(b,NULL,x,y,width,id?40:32,0x54);
 InvalidateRect(b,NULL,0);
}
static void controls(void){
 int l=left();
 for(int i=1;i<=21;i++)ShowWindow(buttons[i],0);
 ShowWindow(box,0);ShowWindow(sourceBox,0);
 if(preferences){
  place(18,568,22,126);
  place(6,42,150,194);place(7,264,150,194);place(8,486,150,194);
  place(19,42,262,194);place(12,264,262,194);place(13,486,262,194);
  place(20,486,320,194);place(5,42,320,194);
  if(mode)place(16,264,320,194);
  SetWindowPos(sourceBox,NULL,42,419,638,30,0x54);
  return;
 }
 place(18,l+540,25,126);
 if(joining||hosting){
  if(joining){place(0,l+16,147,455);place(15,l+494,143,156);}
  place(4,l+16,219,192);place(21,l+224,219,426);
 }else{
  if(!mode&&!local){place(1,l+16,151,186);place(2,l+214,151,210);place(3,l+436,151,214);}
  else if(mode==1){place(0,l+16,140,455);place(14,l+494,136,156);place(4,l+454,213,196);}
  else{place(mode==2?16:2,l+16,151,310);place(4,l+338,151,312);}
  place(5,l+16,mode==1?213:211,mode==1?208:local||mode?310:634);
  if(mode||local)place(17,l+(mode==1?236:338),mode==1?213:211,mode==1?206:312);
 }
 if(!compact&&hist.count>1)for(int i=9;i<=11;i++)place(i,24+(i-9)*52,603,i==11?112:43);
 EnableWindow(buttons[1],canRead);EnableWindow(buttons[2],canRead&&netok);EnableWindow(buttons[3],netok);
 EnableWindow(buttons[9],hist.count>1&&view!=0);
 EnableWindow(buttons[10],view>=0&&view<hist.count-1);
}
static void sizeWindow(void){
 SetWindowPos(win,NULL,0,0,preferences||compact?738:912,preferences?620:compact?428:706,6);
}
static void roundBox(H dc,int x,int y,int w,int h,D fill,D edge){
 H brush=CreateSolidBrush(fill),pen=CreatePen(0,1,edge);
 H prevBrush=SelectObject(dc,brush),prevPen=SelectObject(dc,pen);
 RoundRect(dc,x,y,x+w,y+h,14,14);
 SelectObject(dc,prevBrush);SelectObject(dc,prevPen);DeleteObject(brush);DeleteObject(pen);
}
#define SURFACE (theme?0x30222b:0x261c16)
#define EDGE (theme?0x594255:0x45352b)
static void panelText(H dc,int x,int y,char*s){label(dc,x,y,tiny,DIM,s);}
static void paintPreferences(H dc){
 label(dc,28,21,big,WHITE,T("Réglages","Settings"));
 panelText(dc,29,60,T("Les changements s'appliquent immédiatement.","Changes apply immediately."));
 roundBox(dc,26,91,670,117,SURFACE,EDGE);
 panelText(dc,42,115,T("Langue","Language"));panelText(dc,264,115,T("Thème","Theme"));
 panelText(dc,486,115,T("Décalage du capshot","Capshot offset"));
 roundBox(dc,26,218,670,161,SURFACE,EDGE);
 panelText(dc,42,234,T("Compteur de Cetus","Cetus countdown"));
 panelText(dc,264,234,T("Opacité du texte","Text opacity"));
 panelText(dc,486,234,T("Position de l'overlay","Overlay position"));
 roundBox(dc,26,390,670,72,SURFACE,EDGE);
 panelText(dc,42,396,mode==2?T("Chemin local · inutilisé en mode client","Local path · unused in client mode"):
   local?(fileState?T("Fichier lu · lecture seule","Reading · read-only"):T("Fichier introuvable","Log unavailable")):
   T("Chemin du journal · lecture inactive","Log path · not reading"));
 label(dc,29,478,font,WHITE,T("Confidentialité et avertissement","Privacy & disclaimer"));
 panelText(dc,29,506,T("Seul fichier de jeu lu : EE.log. Aucun accès à la mémoire du jeu ni automatisation.","EE.log is the only game file read. No game memory access or automated gameplay."));
 panelText(dc,29,527,T("Hôte : le relais reçoit les temps et résultats, sans pseudos ni lignes du journal.","Hosting sends timings and results to a relay. No names or raw log lines are sent."));
 panelText(dc,29,548,T("Outil indépendant, non approuvé par Digital Extremes. Utilisation à tes risques.","Unofficial tool. Not endorsed by Digital Extremes. Use at your own risk."));
}
static void sessionPanel(H dc,int l){
 label(dc,l,16,big,WHITE,"Eido Analyser");label(dc,l,54,font,mode&&state!=1?GOLD:DIM,info);
 D c=phase.day?GOLD:OK;
 label(dc,l+278,20,tiny,c,phase.day?T("NUIT DANS","NIGHT IN"):T("AUBE DANS","DAWN IN"));
 label(dc,l+415,17,medium,WHITE,countdown);
 rect(dc,l+278,48,239,3,PANEL);rect(dc,l+278,48,239*phase.progress/1000,3,c);
 panelText(dc,l+278,55,phase.observed?"Cetus  /  EE.log":T("Cetus  /  Estimation","Cetus  /  Estimate"));
 roundBox(dc,l,92,666,184,SURFACE,EDGE);
 if(joining){
  label(dc,l+16,107,medium,WHITE,T("Code de l'hôte","Host code"));
  panelText(dc,l+16,189,badCode?T("Code invalide. Vérifie les 32 caractères.","Invalid code. Check all 32 characters."):
    T("Colle le code, puis confirme ou appuie sur Entrée.","Paste your host's code, then confirm or press Enter."));
 }else if(hosting){
  label(dc,l+16,109,medium,WHITE,T("Partager les temps ?","Share hunt timings?"));
  panelText(dc,l+16,150,T("Le relais reçoit les temps et résultats des 16 dernières runs maximum sur 50 minutes.","The relay receives timings and results for up to 16 runs within 50 minutes."));
  panelText(dc,l+16,177,T("Toute personne ayant le code peut les consulter. Aucun pseudo ni ligne brute.","Anyone with the code can view them. No names or raw log lines are shared."));
 }else if(mode==1){
  label(dc,l+16,104,font,WHITE,T("Code de session","Session code"));
  panelText(dc,l+16,181,state==1?T("Envoie le code aux joueurs de ton escouade.","Send the code to your squad."):T("En attente du relais...","Waiting for relay..."));
 }else{
  label(dc,l+16,108,medium,WHITE,mode==2?T("Session partagée","Shared session"):local?T("Chasse solo","Solo hunt"):T("Chasse aux Eidolons","Eidolon hunt"));
 }
 if(compact){
  label(dc,l,298,font,WHITE,T("Lecture seule   /   EE.log","Read-only   /   EE.log"));
  panelText(dc,l,325,mode==2?T("Client : aucun fichier de jeu ouvert.","Client mode opens no game files."):
   T("Seul EE.log est lu pour les temps. Aucune modification du jeu.","Only EE.log is read for timings. No game files are modified."));
  panelText(dc,l,349,T("Outil non officiel. Utilisation à tes risques.","Unofficial tool. Use at your own risk."));
 }
}
