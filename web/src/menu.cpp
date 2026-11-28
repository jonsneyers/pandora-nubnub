#include "menu.h"
#include "webui.h"

// What the controls are called: the Pandora's shoulder buttons are L and R buttons on a touch
// screen and Q / E on a keyboard.
static bool touch_ui() {
#ifdef __EMSCRIPTEN__
  return web_touch_device() || webui_touch_seen();
#else
  return false;
#endif
}
static const char *lname() {
#ifdef __EMSCRIPTEN__
  return touch_ui() ? "L" : "Q";
#else
  return "L1";
#endif
}
static const char *rname() {
#ifdef __EMSCRIPTEN__
  return touch_ui() ? "R" : "E";
#else
  return "R1";
#endif
}
const SDL_Color titlec = {255,255,200};
const SDL_Color credc = {255,255,255};
const SDL_Color credc2 = {255,255,200};
//const SDL_Color credc2 = {255,200,100};
const SDL_Color sel = {255,255,50};
const SDL_Color unsel = {255,255,255};


const char lms[3][30] = {"Hold = middle", "Hold = ends", "Press = toggle"};
const char rms[3][30] = {"Hold = split", "Hold = combine", "Press = toggle"};
const char modes[4][50] = {
    "one NubNub, each nub controls one end",
    "NubNub splits, each nub controls one SubNub",
    "one NubNub, right nub controls the middle",
    "NubNub splits, the two SubNubs move together"};


#define SSELFONT (text->verybig)
#define SELFONT (text->huge)
#define UNSELFONT (text->big)
#define SELFONTSMALL (text->normal)
#define UNSELFONTSMALL (text->small)

#define MENU_ITEMS (submenu==0?5:4)

void Menu::move(int d) {
    ppos = pos;
    pos += d;
    if (pos<0) pos=MENU_ITEMS-1;
    if (pos>MENU_ITEMS-1) pos=0;
//    clip(pos,0,MENU_ITEMS-1);
    dpos = 100;
}

#define DT(t) {text->drawtext_cache(t,surf,(pos==i?(3*x+sx)/4:x),y+i*d,(pos==i?sel:unsel),(pos==i?SELFONT:UNSELFONT),A_CENTER,A_CENTER,10+i+5*(pos==i)); i++;}
#define DTS(t) {text->drawtext_cache(t,surf,(pos==i?(3*x+sx)/4:x),y+i*d,(pos==i?sel:unsel),(pos==i?SSELFONT:UNSELFONT),A_CENTER,A_CENTER,10+i+5*(pos==i)); i++;}
#define DTSK(t) {text->drawtext_cache(t,surf,(pos==i?(3*x+sx)/4:x),y+i*d-12,unsel,UNSELFONT,A_CENTER,A_CENTER,10+i+5*(pos==i)); i++;}
#define DTSL(t,p,q) {text->drawtext_cache(t,surf,(pos==i?(3*x+sx)/4:x)-200+200*p,y+i*d+18,(p==q?sel:unsel),SELFONTSMALL,A_CENTER,A_CENTER,23+3*i+p+(p==q));}
void Menu::draw() {
  clock++;
  float delta = sin(clock*0.03)*200;
  int x = 400 + delta;
  int y = 140;
  //+delta*delta*abs(delta)/200000

  int sx = 400 + sin((100-dpos)*0.2)*dpos*dpos/100;
  if (dpos>0) dpos--;
  if (submenu==0) {
    if (!playing) text->drawtext_cache("NubNub!",surf,x,50,titlec,text->title,A_CENTER,A_CENTER,16);
    int i=0;
    y=140;
    int d=74;
    int sy = y + pos*d; // + sin(dpos*(ppos-pos>0?-1:1)*0.1)*dpos/4;
    x = 400;
    roundedBoxRGBA(surf,sx-150,sy-d/2-2,sx+150,sy+d/2+2+(pos==0 && !playing?20:0),d/3,200,0,0,150);
    if (!playing) {
      char msg[100];
      snprintf(msg,100,"Play from level %i",level);
      text->drawtext_cache(msg,surf,(pos==i?(3*x+sx)/4:x),y+i*d+(pos==i?44:26),(pos==i?sel:unsel),(pos==i?SELFONTSMALL:UNSELFONTSMALL),A_CENTER,A_CENTER,20+(pos==i?1:0));
      DT("Start");
    } else {
      DT("Resume");
    }
    if (playing) {
      DT("Abort");
    } else {
      DT("Credits");
    }
    DT("Help");
    DT("Options");
    DT("Quit");
  } else if (submenu==3) {
    text->drawtext_cache("Options",surf,x,50,titlec,text->title,A_CENTER,A_CENTER,16);
    int i=0;
    y=124;
    int d=62;
    int sy = y + pos*d; // + sin(dpos*(ppos-pos>0?-1:1)*0.1)*dpos/4;
    x = 400;
    roundedBoxRGBA(surf,sx-220+100*(pos==3)-100*(pos<2),sy-d/2,sx+220-100*(pos==3)+100*(pos<2),sy+d/2,d/3,200,0,0,150);
    char msg[100];
//    snprintf(msg,100,"L1: %s",lms[lmode]);
#ifdef __EMSCRIPTEN__
    snprintf(msg,100,touch_ui() ? "L button (control points):" : "Q or left Shift (control points):");
#else
    snprintf(msg,100,"Left shoulder button (control points):");
#endif
    DTSL(lms[0],0,lmode);
    DTSL(lms[1],1,lmode);
    DTSL(lms[2],2,lmode);
    DTSK(msg);
//    snprintf(msg,100,"R1: %s",rms[rmode]);
#ifdef __EMSCRIPTEN__
    snprintf(msg,100,touch_ui() ? "R button (splitting):" : "E or right Shift (splitting):");
#else
    snprintf(msg,100,"Right shoulder button (splitting):");
#endif
    DTSL(rms[0],0,rmode);
    DTSL(rms[1],1,rmode);
    DTSL(rms[2],2,rmode);
    DTSK(msg);
    snprintf(msg,100,"Graphics: %i/10",gfxdetail);
    DTS(msg);
    DTS("Back");
    y = 364;
    x = 100;
  } else if (submenu==1) {
    text->drawtext_cache("Credits",surf,x,50,titlec,text->title,A_CENTER,A_CENTER,15);
    x = 400 - 20;// - abs(sin(clock*0.03)*30);
    text->drawtext_cache("Code / Game idea",surf,x,150,credc2,text->big,A_RIGHT,A_CENTER,17);
    text->drawtext_cache("Music",surf,x,225,credc2,text->big,A_RIGHT,A_CENTER,18);
    text->drawtext_cache("Sound fx",surf,x,300,credc2,text->big,A_RIGHT,A_CENTER,19);

    x=400 + 10;
    text->drawtext_cache("_wb_",surf,x,143,credc,text->verybig,A_LEFT,A_CENTER,27);
    text->drawtext_cache("Jester",surf,x,222,credc,text->verybig,A_LEFT,A_CENTER,28);
    text->drawtext_cache("from flashkit.com",surf,x,300,credc,text->big,A_LEFT,A_CENTER,29);

    x=400 + 10;
    text->drawtext_cache("Mark E Buckland, Burcin Gul, Kayden Riggs;",surf,x,332,credc,text->small,A_LEFT,A_CENTER,20);
    text->drawtext_cache("other authors unknown (public domain).",surf,x,348,credc,text->small,A_LEFT,A_LEFT,21);

    x=10;
    text->drawtext_cache("Game: (c) 2013 Jon Sneyers aka _wb_, GPLv3.",surf,x,410,credc,text->small,A_LEFT,A_CENTER,22);
    text->drawtext_cache("Music: (c) 1990-1993 Volker Tripp aka Jester of Sanity, CC BY-NC-SA.",surf,x,435,credc,text->small,A_LEFT,A_CENTER,23);
    text->drawtext_cache("Sounds: Freeware / Public Domain.",surf,x,460,credc,text->small,A_LEFT,A_CENTER,24);
  } else if (submenu==2) {
    char msg0[100];
    text->drawtext_cache("Help",surf,x,50,titlec,text->title,A_CENTER,A_CENTER,16);
    x=400;
#ifdef __EMSCRIPTEN__
    {
      const char *how = touch_ui() ? "Drag left and right to steer the NubNub" : "WASD and the arrow keys steer the NubNub";
      snprintf(msg0,100,"%s%s",how,playing?"":" (try it!)");
      text->drawtext_cache(msg0,surf,x,150,credc,text->big,A_CENTER,A_CENTER,17);
    }
#else
    if (playing)
      text->drawtext_cache("Use both nubs to control the NubNub",surf,x,150,credc,text->big,A_CENTER,A_CENTER,17);
    else
      text->drawtext_cache("Use both nubs to control the NubNub (try it!)",surf,x,150,credc,text->big,A_CENTER,A_CENTER,17);
#endif
    x=400;
    text->drawtext_cache("Eat the yellow stuff to grow more NubNubNodes",surf,x,350,credc,text->big,A_CENTER,A_CENTER,21);
    text->drawtext_cache("Eat the green stuff to attract yellow stuff",surf,x,390,credc,text->big,A_CENTER,A_CENTER,22);
    text->drawtext_cache("Avoid the blue and red stuff!",surf,x,430,credc,text->big,A_CENTER,A_CENTER,23);
    y = 200;
    x = 100;
  }

  if (submenu == 3 || submenu == 2) {
    char msg[100];
    if (lmode != 2 || rmode != 2) {
      snprintf(msg,100,"Default: %s",modes[(rmode==1)+2*(lmode==1)]);
    } else {
      snprintf(msg,100,"The NubNub can be split in two SubNubs");
    }
    text->drawtext_cache(msg,surf,x,y,credc2,text->normal,A_LEFT,A_CENTER,18);
    if (lmode != 2 && rmode == 2) {
        snprintf(msg,100,"or: %s",modes[1+2*(lmode==1)]);
        y += 20;
        text->drawtext_cache(msg,surf,x+50,y,credc2,text->small,A_LEFT,A_CENTER,24);
    }
    if (lmode == 2 && rmode != 2) {
        snprintf(msg,100,"or: %s",modes[(rmode==1)+2]);
        y += 20;
        text->drawtext_cache(msg,surf,x+50,y,credc2,text->small,A_LEFT,A_CENTER,24);
    }
    y += 30;
    if (lmode != 2) {
      snprintf(msg,100,"%s held: %s",lname(),modes[(rmode==1)+2*(lmode==0)]);
    } else {
      snprintf(msg,100,"%s toggles NubNub control points",lname());
    }
    text->drawtext_cache(msg,surf,x,y,credc2,text->normal,A_LEFT,A_CENTER,19);
    if (lmode != 2 && rmode == 2) {
        snprintf(msg,100,"or: %s",modes[1+2*(lmode==0)]);
        y += 20;
        text->drawtext_cache(msg,surf,x+50,y,credc2,text->small,A_LEFT,A_CENTER,20);
    }
    y += 30;
    if (rmode != 2) {
      snprintf(msg,100,"%s held: %s",rname(),modes[(rmode==0)+2*(lmode==1)]);
    } else {
      snprintf(msg,100,"%s toggles NubNub splitting",rname());
    }
    text->drawtext_cache(msg,surf,x,y,credc2,text->normal,A_LEFT,A_CENTER,21);
    if (rmode != 2 &&lmode == 2) {
        snprintf(msg,100,"or: %s",modes[(rmode==0)+2]);
        y += 20;
        text->drawtext_cache(msg,surf,x+50,y,credc2,text->small,A_LEFT,A_CENTER,20);
    }
    y += 30;
    if (lmode != 2 && rmode != 2) {
      snprintf(msg,100,"%s+%s: %s",lname(),rname(),modes[(rmode==0)+2*(lmode==0)]);
      text->drawtext_cache(msg,surf,x,y,credc2,text->normal,A_LEFT,A_CENTER,20);
    }
  }

}