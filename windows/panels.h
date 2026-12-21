static int privacy;
static int preferences,badCode;
static H fieldBrush,sourceBox;
static char opacity[24];
static char *caption(int id){
 switch(id){
 case 2:return T("Créer une session","Create session");
 case 3:return T("Rejoindre","Join session");
 case 4:return joining?T("Annuler","Cancel"):T("Quitter","Leave session");
 case 5:return autoHud?T("Affichage auto · Oui","Auto overlay · On"):T("Affichage auto · Non","Auto overlay · Off");
 case 6:return english?"English":"Français";
 case 7:return theme==1?T("Aurore","Aurora"):theme==2?T("Crépuscule","Dusk"):theme==3?"Orokin":theme==4?T("Ambre","Amber"):"Cetus";
 case 22:return "Options";
 case 30:return T("Confidentialité et sécurité","Privacy && Security");
 case 31:return T("Code source GitHub","GitHub source");
 case 32:return T("Général","General");
 case 33:return T("Réduire","Minimize");
 case 34:return T("Fermer","Close");
 case 23:return autoNight?T("Activé","On"):T("Désactivé","Off");
 case 24:return toTray?T("Activé","On"):T("Désactivé","Off");
 case 25:return diagnostics?T("Activé","On"):T("Désactivé","Off");
 case 28:return autoCheck?T("Au démarrage · Oui","On startup · On"):T("Au démarrage · Non","On startup · Off");
 case 29:return update==INSTALLED?T("Relancer","Restart"):update==READY||update==WRITE_ERROR?T("Installer","Install"):T("Télécharger","Download");
 case 26:if(update==CHECKING)return T("Recherche...","Checking...");if(update==CURRENT)return T("À jour","Up to date");return T("Vérifier les mises à jour","Check for updates");
 case 27:return summary?T("Voir les runs","Show runs"):T("Bilan de nuit","Night summary");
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
 case 12:sprintf(opacity,"%d %%",(alpha*100+127)/255);return opacity;
 case 13:return locked?T("Verrouillée","Locked"):T("Libre","Movable");
 case 14:return copiedId==14?T("Copié !","Copied!"):T("Copier le code","Copy code");
 case 15:return T("Coller","Paste code");
 case 16:return T("Reconnecter","Reconnect");
 case 17:return compact?T("Statistiques","Statistics"):T("Réduire","Collapse");
 case 18:return preferences?T("Terminé","Done"):available()&&!mode&&!hunting?T("Mise à jour","Update"):T("Réglages","Settings");
 case 19:return showClock?T("Activé","On"):T("Désactivé","Off");
 case 20:return T("Réinitialiser la position","Reset position");
 case 21:return T("Confirmer","Confirm");
 default:return "";
 }
}
static int left(void){return preferences||compact?28:112;}
static void place(int id,int x,int y,int width){
 H b=id?buttons[id]:box;
 if(id)SetWindowTextA(b,caption(id));
 SetWindowPos(b,NULL,x,y+36,width,id?40:32,0x54);
 InvalidateRect(b,NULL,0);
}
static void controls(void){
 int l=left();
 for(int i=1;i<=32;i++)ShowWindow(buttons[i],0);
 int width=preferences||compact?738:912;
 for(int i=33;i<=34;i++)SetWindowPos(buttons[i],NULL,width-44*(35-i),0,44,35,0x54);
 for(int i=35;i<=41;i++)ShowWindow(buttons[i],0);
 ShowWindow(box,0);ShowWindow(sourceBox,0);
 if(preferences){
  place(32,26,22,115);place(22,149,22,116);place(30,273,22,249);place(18,568,22,126);
  if(privacy){
   SetWindowPos(sourceBox,NULL,42,183,638,30,0x54);
   place(31,477,501,204);return;
  }
  if(advanced){
   place(23,42,150,194);place(24,264,150,194);place(25,486,150,194);
   place(37,42,270,194);place(35,264,270,194);place(36,486,270,194);
   EnableWindow(buttons[36],folder[0]!=0);
   place(26,42,451,231);place(28,281,451,203);
   EnableWindow(buttons[26],update!=CHECKING&&update!=FETCHING&&update!=INSTALLED&&update!=RESTORE_ERROR);
   if(available()&&digest[0]){
    place(29,492,451,188);
    EnableWindow(buttons[29],(update!=READY&&update!=WRITE_ERROR&&update!=INSTALLED)||(!mode&&!hunting));
   }
   return;
  }
  place(6,42,150,194);place(7,264,150,194);place(8,486,150,194);
  place(40,34,486,134);place(41,542,486,144);
  place(39,264,394,194);place(38,486,394,194);EnableWindow(buttons[38],autoHud);
  place(19,42,262,194);place(12,264,262,194);place(13,486,262,194);
  EnableWindow(buttons[8],!hunting&&!locked);EnableWindow(buttons[20],!locked);EnableWindow(buttons[13],!placing);
  place(20,486,320,194);place(5,42,320,194);
  if(mode)place(16,264,320,194);

  return;
 }
 place(18,l+540,25,126);
 if(joining){
  place(0,l+16,147,455);place(15,l+494,143,156);
  place(4,l+16,219,192);place(21,l+224,219,426);
 }else{
  if(!mode){place(2,l+16,155,310);place(3,l+338,155,312);}
  else if(mode==1){place(0,l+16,140,455);place(14,l+494,136,156);place(4,l+454,213,196);}
  else place(4,l+454,213,196);
  if(hist.count||!compact)place(17,compact?l+465:573,compact?296:603,compact?201:105);
 }
 if(!joining&&!compact&&hist.count)place(27,686,603,186);
 if(!joining&&!compact&&!summary&&hist.count>1)for(int i=9;i<=11;i++)place(i,24+(i-9)*52,603,i==11?112:43);
 EnableWindow(buttons[2],canRead&&netok);EnableWindow(buttons[3],netok);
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

static void panelText(H dc,int x,int y,char*s){label(dc,x,y,tiny,DIM,s);}
static void paintPreferences(H dc){
 if(privacy){
  roundBox(dc,26,91,670,108,SURFACE,EDGE);
  label(dc,42,104,font,WHITE,T("Accès au jeu","Game access"));
  panelText(dc,42,125,mode==2?T("Client · Aucun fichier de jeu ouvert","Client · No game files open"):
    local?(fileState?T("EE.log · Lecture seule","EE.log · Read-only"):T("EE.log indisponible","EE.log unavailable")):T("Lecture inactive","Not reading"));
  roundBox(dc,26,209,670,160,SURFACE,EDGE);
  label(dc,42,222,font,OK,info);
  panelText(dc,42,252,T("Solo hors ligne · Aucune donnée de chasse envoyée.","Offline solo · No hunt data sent."));
  panelText(dc,42,275,T("Hôte · Temps et résultats de 16 runs maximum. Aucun pseudo ni ligne brute.","Host · Timings and results for up to 16 runs. No names or raw log lines."));
  panelText(dc,42,298,T("Client · Code, révision et identifiant temporaire. Accès avec le code.","Client · Code, revision and temporary ID. Anyone with the code can view results."));
  panelText(dc,42,321,T("Relais HTTPS · eido-analyser.onrender.com · Adresse IP visible du serveur.","HTTPS relay · eido-analyser.onrender.com · Server sees your IP address."));
  panelText(dc,42,344,T("Aucun accès à la mémoire du jeu. Aucune automatisation.","No game memory access or gameplay automation."));
  roundBox(dc,26,379,670,174,SURFACE,EDGE);
  panelText(dc,42,391,T("Réglages dans Windows · CSV facultatifs dans le dossier choisi · Connexions en mémoire.","Local settings · Optional CSV files in the chosen folder · Connection history in memory."));
  panelText(dc,42,414,autoCheck?T("GitHub au démarrage et sur demande · Aucun journal transmis.","GitHub on startup and on request · No game logs sent."):T("GitHub sur demande uniquement · Aucun journal transmis.","GitHub only on request · No game logs sent."));
  panelText(dc,42,437,T("Installation manuelle · EXE non signé · SHA-256 vérifié avant remplacement.","Manual install · Unsigned EXE · SHA-256 checked before replacement."));
  panelText(dc,42,460,T("Outil indépendant, non approuvé par Digital Extremes. Utilisation à tes risques.","Unofficial tool. Not endorsed by Digital Extremes. Use at your own risk."));
  label(dc,42,510,mono,GOLD,"Eido Analyser  " VERSION);return;
 }
 panelText(dc,29,66,persistError?T("Échec de sauvegarde","Save failed"):T("Préférences enregistrées localement","Preferences saved locally"));
 if(advanced){
  roundBox(dc,26,91,670,117,SURFACE,EDGE);
  panelText(dc,42,115,T("Afficher le bilan en fin de nuit","End-of-night summary"));
  panelText(dc,264,115,T("Réduire en zone de notification","Minimize to tray"));
  panelText(dc,486,115,T("Historique de connexion","Connection history"));
  roundBox(dc,26,218,670,166,SURFACE,EDGE);
  label(dc,42,225,font,WHITE,T("Sauvegarde des runs · Solo et hôte","Run backups · Solo and host"));
  panelText(dc,42,246,T("Un CSV par extraction · Timings et résultats uniquement.","One CSV per extraction · Timings and results only."));
  if(folder[0]){
   int r[]={42,317,680,341};SelectObject(dc,tiny);SetTextColor(dc,DIM);
   DrawTextW(dc,folder,-1,r,32|0x800|0x4000);
  }
  if(archiveResult)panelText(dc,42,350,archiveResult<0?T("Dossier inaccessible ou chemin trop long.","Folder unavailable or path too long."):T("Run enregistrée dans le dossier choisi.","Run saved in the selected folder."));
  else if(diagnostics){
   int x=42;
   for(int i=7;i>=0;i--){
    D e=(events>>(i*4))&15;if(!e)continue;
    label(dc,x,349,tiny,e==1?OK:GOLD,e==1?T("En ligne","Online"):e==2?T("Hors ligne","Offline"):e==3?T("Essai","Retry"):T("Arrêt","Stop"));x+=78;
   }
  }else panelText(dc,42,349,T("Historique de connexion temporaire, effacé à la fermeture.","Connection history is cleared on exit."));
  roundBox(dc,26,397,670,160,SURFACE,EDGE);
  label(dc,42,414,font,WHITE,T("Installée · " VERSION,"Installed · " VERSION));
  char lineText[96];
  sprintf(lineText,"GitHub   %s",update==CHECKING||update==UNAVAILABLE||update==IDLE?"--":latest);
  label(dc,350,414,font,available()?GOLD:WHITE,lineText);
  char*statusText=T("Vérifie si une nouvelle version est disponible sur GitHub.","Check GitHub manually or on startup.");
  switch(update){
   case CHECKING:statusText=T("Recherche sur GitHub...","Checking GitHub...");break;
   case CURRENT:statusText=T("À jour","Up to date");break;
   case OLDER:statusText=T("Version installée plus récente.","Installed version is newer.");break;
   case NEWER:statusText=digest[0]?T("Nouvelle version disponible","New version available"):T("Empreinte absente · Téléchargement bloqué","Missing checksum · Download blocked");break;
   case UNAVAILABLE:
    sprintf(lineText,"%s  ·  %s %u",T("Échec de la vérification","Check failed"),lastHttp?"HTTP":"WinHTTP",lastHttp?lastHttp:remoteError);
    statusText=lineText;break;
   case FETCHING:statusText=T("Téléchargement et vérification SHA-256...","Downloading and verifying SHA-256...");break;
   case FAILED:statusText=T("Échec du téléchargement ou du SHA-256 · Installation bloquée.","Download or checksum failed · Installation blocked.");break;
   case READY:statusText=hunting||mode?T("Attends la fin de la chasse et quitte le partage pour installer.","Finish the hunt and leave the shared session to install."):T("SHA-256 vérifié · Installer remplace l'EXE et conserve une sauvegarde.","SHA-256 verified · Install replaces the EXE and keeps a backup.");break;
   case INSTALLED:statusText=restartFailed?T("Relance impossible · Vérifie le fichier installé.","Restart failed · Check the installed file."):T("Installation vérifiée · Relance pour utiliser la nouvelle version.","Install verified · Restart to use the new version.");break;
   case WRITE_ERROR:statusText=T("Échec · Vérifie les droits du dossier et l'espace disponible.","Failed · Check folder permissions and available space.");break;
   case RESTORE_ERROR:statusText=T("Vérifie le dossier · Ancien EXE conservé en .bak","Check the app folder · Original saved as .bak");break;
  }
  panelText(dc,42,510,statusText);
  return;
 }
 roundBox(dc,26,91,670,117,SURFACE,EDGE);
 panelText(dc,42,115,T("Langue","Language"));panelText(dc,264,115,T("Thème","Theme"));
 panelText(dc,486,115,T("Placement hors jeu","Desktop placement"));
 roundBox(dc,26,218,670,161,SURFACE,EDGE);
 panelText(dc,42,234,T("Afficher le temps avant le jour","Overlay dawn timer"));
 panelText(dc,264,234,T("Opacité du texte","Text opacity"));
 panelText(dc,486,234,T("Verrouillage de la position","Overlay position"));
 roundBox(dc,26,390,670,170,SURFACE,EDGE);
 panelText(dc,42,403,placing?T("Déplace puis valide","Drag, then save"):T("Aperçu en jeu","Overlay preview"));
 drawOverlay(dc);
}
static void sessionPanel(H dc,int l){
 label(dc,l,16,big,WHITE,"Eido Analyser");label(dc,l,54,font,mode&&state!=1?GOLD:DIM,info);
 D c=phase.day?GOLD:OK;
 label(dc,l+278,20,tiny,c,phase.day?T("NUIT DANS","NIGHT IN"):T("JOUR DANS","DAWN IN"));
 label(dc,l+415,17,mono,WHITE,countdown);
 int frame=(int)((GetTickCount64()/1000)%10);
 crescent(dc,l+259,29,c,phase.day?18:4+(frame<5?frame:9-frame));
 rect(dc,l+278,48,239,3,PANEL);rect(dc,l+278,48,239*phase.progress/1000,3,c);
 panelText(dc,l+278,55,phase.observed?"Cetus  /  EE.log":T("Cetus  /  Estimation","Cetus  /  Estimate"));
 roundBox(dc,l,92,666,184,SURFACE,EDGE);
 if(joining){
  label(dc,l+16,107,medium,WHITE,T("Code de l'hôte","Host code"));
  panelText(dc,l+16,189,badCode?T("Code invalide. Vérifie les 32 caractères.","Invalid code. Check all 32 characters."):
    T("Colle le code, puis confirme ou appuie sur Entrée.","Paste your host's code, then confirm or press Enter."));
 }else if(mode==1){
  label(dc,l+16,104,font,WHITE,T("Code de session","Session code"));
  panelText(dc,l+16,181,state==1?T("Même code pour toute l'escouade, entre les runs aussi.","Same code for the whole squad, across runs."):T("En attente du relais...","Waiting for relay..."));
 }else{
  label(dc,l+16,108,medium,WHITE,mode==2?T("Session partagée","Shared session"):T("Solo automatique","Automatic solo"));
  if(!mode){
   panelText(dc,l+16,211,T("Créer une session partage les temps et résultats sur 50 min (16 runs max.) via le relais.","Creating a session shares up to 16 runs of timings and results over 50 minutes via the relay."));
   panelText(dc,l+16,235,T("Toute personne avec le code peut les voir. Aucun pseudo ni ligne du journal.","Anyone with the code can view them. No names or raw log lines."));
  }else{
   panelText(dc,l+16,152,T("Timings de l'hôte · Reconnexion automatique","Host timings · Automatic reconnect"));
   panelText(dc,l+16,179,T("Quitter la session réactive le mode solo.","Leave the session to resume automatic solo."));
  }
 }
 if(phase.day&&notice&&compact&&!joining){
  label(dc,l,298,font,notice==1?OK:GOLD,notice==1?T("Connexion rétablie","Connection restored"):T("Connexion perdue · Nouvelle tentative...","Disconnected · Retrying..."));
 }else if(compact){
  label(dc,l,298,font,WHITE,mode==2?T("Client   /   Relais","Client   /   Relay"):T("Lecture seule   /   EE.log","Read-only   /   EE.log"));
  panelText(dc,l,325,mode==2?T("Client : aucun fichier de jeu ouvert.","Client mode opens no game files."):
   T("Seul EE.log est lu pour les temps. Aucune modification du jeu.","Only EE.log is read for timings. No game files are modified."));

 }
}
static void paintSummary(H dc){
 Summary s=summarize(&hist);
 char lineText[100];
 roundBox(dc,24,286,848,306,SURFACE,EDGE);
 label(dc,48,302,big,WHITE,T("Bilan de nuit","Night summary"));
 sprintf(lineText,"%d trio%s  ·  %d Tera",s.full,s.full==1?"":"s",s.teras);
 label(dc,578,310,medium,OK,lineText);
 for(int j=0;j<3;j++){
  int x=48+274*j;
  panelText(dc,x,361,name(j));
  sprintf(lineText,"%d   %s",s.caps[j],s.caps[j]==1?"capture":"captures");
  label(dc,x,384,medium,WHITE,lineText);
 }
 rect(dc,48,430,796,1,EDGE);
 int only=s.teras&&!s.full;
 panelText(dc,48,451,only?T("Meilleure capture Tera","Best Tera capture"):T("Meilleur trio","Best tricap"));
 panelText(dc,322,451,only?T("Moyenne Tera","Tera average"):T("Moyenne des trios","Tricap average"));
 panelText(dc,596,451,T("Runs incomplètes","Incomplete runs"));
 label(dc,48,475,big,GOLD,fmt(only?s.teraBest:s.best));label(dc,322,475,big,WHITE,fmt(only?s.teraAverage:s.average));
 sprintf(lineText,"%d",s.attempts-s.full-s.teras);label(dc,596,475,big,WHITE,lineText);
 if(s.teras&&s.full){
  sprintf(lineText,T("Tera seuls · Meilleur %s · Moyenne %s","Tera only · Best %s · Average %s"),fmt(s.teraBest),fmt(s.teraAverage));
  panelText(dc,48,543,lineText);
 }else panelText(dc,48,543,only?T("Tera seul · Du début de la run à la capture.","Tera only · Run start to capture."):T("Temps des triples captures uniquement.","Times include triple captures only."));
}
