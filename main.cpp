
// if(event.key.keysym.mod&KMOD_ALT)

#include <SDL/SDL.h>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <cmath>
#include <cstring>
using std::fstream;

#define smalltilew 8
#define tilew (smalltilew*2)
#define roomw 16
#define roomh 15
#define smallroomw (roomw*2)
#define smallroomh (roomh*2)

#define scroll 8

#define textlen 16

#define scw (roomw*tilew)
#define sch (roomh*tilew)
Uint32 scflags=SDL_HWSURFACE|SDL_DOUBLEBUF;

int control=false;
int pagedown=false;
int pageup=false;

SDL_Surface *screen=NULL;
SDL_Event event;
int action=3;

#define maxomapw 64
#define maxomaph 64

int fontsize=0;
char **spr_font_file=NULL;
#define font0w 16
#define font0h 16
#define font1w 80
#define font1h 16
#define font2w 16
#define font2h 16
SDL_Surface **spr_font=NULL;

fstream errout;

typedef struct t_tile t_tile;
struct t_tile{
    int fx[4];
    int fy[4];
    int solid[4];
    int material[4];
    int iceheat[4];
};

typedef struct t_tileset t_tileset;
struct t_tileset{
    int id;
    int r;
    int g;
    int b;
    SDL_Surface *pic;
    char name[textlen+1];
    int tiles;
    t_tile *tile;
    int links;
    t_tileset *prev;
    t_tileset *next;
};

typedef struct t_room t_room;
struct t_room{
    int id;
    t_tileset *tileset;
    char name[textlen+1];
    int map[roomh][roomw];
    int undermap[roomh][roomw];
    int links;
    int uscroll;
    int dscroll;
    int lscroll;
    int rscroll;
    t_room *prev;
    t_room *next;
};

typedef struct t_omap t_omap;
struct t_omap{
    char name[textlen+1];
    int w;
    int h;
    t_room *room[maxomaph][maxomapw];
};

double tgx=0;
double tgy=0;
int omapx=1;
int omapy=1;
int roomx=0;
int roomy=0;
int roomx1=0;
int roomy1=0;
int roomx2=0;
int roomy2=0;
int overhead=true;
int overhead2=true;
int tilesettext=true;
int picktile=false;
int curtile=0;
int curquad=0;
t_omap *omap=NULL;
int tilesetid=0;
t_tileset *tileset=NULL;
int roomid=0;
t_room *room=NULL;

void putpixel(int x,int y,Uint32 c){
    if(x<0||x>screen->w-1||y<0||y>screen->h-1)return;
    int bpp=screen->format->BytesPerPixel;
    Uint8 *p=(Uint8 *)screen->pixels+y*screen->pitch+x*bpp;
    switch(bpp){
        case 1:
            *p=c;
            break;
        case 2:
            *(Uint16 *)p=c;
            break;
        case 3:
            if(SDL_BYTEORDER==SDL_BIG_ENDIAN){
                p[0]=(c>>16)&0xff;
                p[1]=(c>>8)&0xff;
                p[2]=c&0xff;
            }else{
                p[0]=c&0xff;
                p[1]=(c>>8)&0xff;
                p[2]=(c>>16)&0xff;
            }
            break;
        case 4:
            *(Uint32 *)p=c;
            break;
    }
}

void roompreview(t_room *room,int border,int x,int y,int showtype){
    int i;
    int j;
    int k;
    int c;
    if(SDL_MUSTLOCK(screen)){
        if(SDL_LockSurface(screen)<0){
            errout<<"Error locking screen: "<<SDL_GetError();
            return;
        }
    }
    if(border){
        for(j=0;j<roomw;j++){
            c=SDL_MapRGB(screen->format,255/3,255/3,255/3);
            putpixel(x+j*2,y-1,c);
            putpixel(x+j*2+1,y+smallroomh,c);
            c=SDL_MapRGB(screen->format,255/2,255/2,255/2);
            putpixel(x+j*2+1,y-1,c);
            putpixel(x+j*2,y+smallroomh,c);
        }
        for(i=0;i<roomh;i++){
            if(border){
                c=SDL_MapRGB(screen->format,255/3,255/3,255/3);
                putpixel(x-1,y+i*2,c);
                putpixel(x+smallroomw,y+i*2+1,c);
                c=SDL_MapRGB(screen->format,255/2,255/2,255/2);
                putpixel(x-1,y+i*2+1,c);
                putpixel(x+smallroomw,y+i*2,c);
            }
        }
    }
    if(room!=NULL&&room->tileset!=NULL){
        for(i=0;i<roomh;i++){
            if(y+i*2>=0&&y+i*2<screen->h){
                for(j=0;j<roomw;j++){
                    if(x+j*2>0&&x+j*2<screen->w){
                        if(room->tileset->tiles>room->map[i][j]){
                            for(k=0;k<4;k++){
                                if(showtype){
                                    switch(room->tileset->tile[room->undermap[i][j]].material[k]){
                                        case 0:
                                            if(room->tileset->tile[room->undermap[i][j]].solid[k])c=SDL_MapRGB(screen->format,255/3,255/3,255/3);
                                            else c=SDL_MapRGB(screen->format,0,0,0);
                                            break;
                                        case 1:
                                            if(room->tileset->tile[room->undermap[i][j]].solid[k])c=SDL_MapRGB(screen->format,0,0,255);
                                            else c=SDL_MapRGB(screen->format,0,0,255/2);
                                            break;
                                        case 2:
                                            if(room->tileset->tile[room->undermap[i][j]].solid[k])c=SDL_MapRGB(screen->format,255,0,0);
                                            else c=SDL_MapRGB(screen->format,255/2,0,0);
                                            break;
                                        case 3:
                                            if(room->tileset->tile[room->undermap[i][j]].solid[k])c=SDL_MapRGB(screen->format,0,255,0);
                                            else c=SDL_MapRGB(screen->format,0,255/2,0);
                                            break;
                                        default:
                                            break;
                                    }
                                }else{
                                    switch(room->tileset->tile[room->map[i][j]].material[k]){
                                        case 0:
                                            switch(room->tileset->tile[room->undermap[i][j]].material[k]){
                                                case 0:
                                                    if(room->tileset->tile[room->undermap[i][j]].solid[k])c=SDL_MapRGB(screen->format,255/3,255/3,255/3);
                                                    else c=SDL_MapRGB(screen->format,0,0,0);
                                                    break;
                                                case 1:
                                                    if(room->tileset->tile[room->undermap[i][j]].solid[k])c=SDL_MapRGB(screen->format,0,0,255);
                                                    else c=SDL_MapRGB(screen->format,0,0,255/2);
                                                    break;
                                                case 2:
                                                    if(room->tileset->tile[room->undermap[i][j]].solid[k])c=SDL_MapRGB(screen->format,255,0,0);
                                                    else c=SDL_MapRGB(screen->format,255/2,0,0);
                                                    break;
                                                case 3:
                                                    if(room->tileset->tile[room->undermap[i][j]].solid[k])c=SDL_MapRGB(screen->format,0,255,0);
                                                    else c=SDL_MapRGB(screen->format,0,255/2,0);
                                                    break;
                                            }
                                            break;
                                        case 1:
                                            if(room->tileset->tile[room->map[i][j]].solid[k])c=SDL_MapRGB(screen->format,0,0,255);
                                            else c=SDL_MapRGB(screen->format,0,0,255/2);
                                            break;
                                        case 2:
                                            if(room->tileset->tile[room->map[i][j]].solid[k])c=SDL_MapRGB(screen->format,255,0,0);
                                            else c=SDL_MapRGB(screen->format,255/2,0,0);
                                            break;
                                        case 3:
                                            if(room->tileset->tile[room->map[i][j]].solid[k])c=SDL_MapRGB(screen->format,0,255,0);
                                            else c=SDL_MapRGB(screen->format,0,255/2,0);
                                            break;
                                        default:
                                            c=0;
                                            break;
                                    }
                                }
                                putpixel(x+j*2+k%2,y+i*2+k/2,c);
                            }
                        }
                    }
                }
            }
        }
    }else{
        c=SDL_MapRGB(screen->format,0,0,0);
        for(i=0;i<roomh;i++){
            if(y+i*2>=0&&y+i*2<screen->h){
                for(j=0;j<roomw;j++){
                    if(x+j*2>=0&&x+j*2<screen->w){
                        for(k=0;k<4;k++){
                            putpixel(x+j*2+k%2,y+i*2+k/2,c);
                        }
                    }
                }
            }
        }
    }
    if(SDL_MUSTLOCK(screen)){
        SDL_UnlockSurface(screen);
    }
}

void omappreview(int border,int x,int y,int camx,int camy){
    int i;
    int j;
    int c;
    if(SDL_MUSTLOCK(screen)){
        if(SDL_LockSurface(screen)<0){
            errout<<"Error locking screen: "<<SDL_GetError();
            return;
        }
    }
    if(border){
        for(j=0;j<omap->w;j++){
            c=SDL_MapRGB(screen->format,255/3,255/3,255/3);
            putpixel(x+j*2,y-1,c);
            putpixel(x+j*2+1,y+omap->h*2,c);
            c=SDL_MapRGB(screen->format,255/2,255/2,255/2);
            putpixel(x+j*2+1,y-1,c);
            putpixel(x+j*2,y+omap->h*2,c);
        }
        for(i=0;i<omap->h;i++){
            if(border){
                c=SDL_MapRGB(screen->format,255/3,255/3,255/3);
                putpixel(x-1,y+i*2,c);
                putpixel(x+omap->w*2,y+i*2+1,c);
                c=SDL_MapRGB(screen->format,255/2,255/2,255/2);
                putpixel(x-1,y+i*2+1,c);
                putpixel(x+omap->w*2,y+i*2,c);
            }
        }
    }
    for(i=0;i<omap->h;i++){
        for(j=0;j<omap->w;j++){
            if(omap->room[i][j]==NULL){
                if(!(j>=camx&&j<camx+8&&i>=camy&&i<camy+8))c=SDL_MapRGB(screen->format,50,50,50);
                else c=SDL_MapRGB(screen->format,0,0,0);
            }else{
                t_tileset *tempset=omap->room[i][j]->tileset;
                c=SDL_MapRGB(screen->format,tempset->r,tempset->g,tempset->b);
            }
            putpixel(x+j*2,y+i*2,c);
            putpixel(x+j*2,y+i*2+1,c);
            putpixel(x+j*2+1,y+i*2+1,c);
            putpixel(x+j*2+1,y+i*2,c);
        }
    }
    if(SDL_MUSTLOCK(screen)){
        SDL_UnlockSurface(screen);
    }
}

void displaymsg(char *msg,int x,int y,int divide){
    SDL_Rect blitrect;
    SDL_Rect destrect;
    int i;
    int j=0;
    blitrect.w=font2w;
    blitrect.h=font2h;
    for(i=0;msg[i]!='\0';i++){
        if(msg[i]>='A'&&msg[i]<='Z'){
            blitrect.x=font2w*(msg[i]-'A'+1);
            blitrect.y=0;
        }else if(msg[i]>='a'&&msg[i]<='z'){
            blitrect.x=font2w*(msg[i]-'a'+1);
            blitrect.y=font2h;
        }else if(msg[i]>='0'&&msg[i]<='9'){
            blitrect.x=font2w*(msg[i]-'0');
            blitrect.y=font2h*2;
        }else if(msg[i]==':'){
            blitrect.x=font2w*10;
            blitrect.y=font2h*2;
        }else if(msg[i]=='!'){
            blitrect.x=font2w*12;
            blitrect.y=font2h*2;
        }else if(msg[i]=='?'){
            blitrect.x=font2w*18;
            blitrect.y=font2h*2;
        }else if(msg[i]=='\n'){
            y+=font2h;
            j=0;
            continue;
        }else{
            blitrect.x=0;
            blitrect.y=0;
        }
        destrect.x=x+font2w/divide*j;
        destrect.y=y;
        SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);
        j++;
    }
}

int pausemsg(char *msg,int x,int y){
    int quit=0;
    SDL_FillRect(screen,NULL,SDL_MapRGB(screen->format,255/3,255/3,255/3));
    displaymsg(msg,x,y,2);
    SDL_Flip(screen);
    while(quit==0){
        while(SDL_PollEvent(&event)){
            switch(event.type){
                case SDL_QUIT:
                    quit=1;
                    break;
                case SDL_KEYDOWN:
                    switch(event.key.keysym.sym){
                        case SDLK_ESCAPE:
                            quit=1;
                            break;
                        case SDLK_RETURN:
                            return quit;
                        default:
                            break;
                    }
                    break;
                default:
                    break;
            }
        }
    }
    return quit;
}

int entercolour(char *msg,int &r,int &g,int &b){
    SDL_Rect blitrect;
    SDL_Rect destrect;
    int i=0;
    int tick=SDL_GetTicks();
    int dotick;
    int kleft=false;
    int kright=false;
    int tr=r;
    int tg=g;
    int tb=b;
    int quit=0;
    while(quit==0){
        while(SDL_PollEvent(&event)){
            switch(event.type){
                case SDL_QUIT:
                    quit=1;
                    break;
                case SDL_KEYUP:
                    switch(event.key.keysym.sym){
                        case SDLK_LEFT:
                            kleft=false;
                            break;
                        case SDLK_RIGHT:
                            kright=false;
                            break;
                        default:
                            break;
                    }
                    break;
                case SDL_KEYDOWN:
                    switch(event.key.keysym.sym){
                        case SDLK_ESCAPE:
                            return quit;
                        case SDLK_RETURN:
                            r=tr;
                            g=tg;
                            b=tb;
                            return quit;
                        case SDLK_UP:
                            if(i>0)i--;
                            break;
                        case SDLK_DOWN:
                            if(i<2)i++;
                            break;
                        case SDLK_LEFT:
                            kleft=true;
                            break;
                        case SDLK_RIGHT:
                            kright=true;
                            break;
                        default:
                            break;
                    }
                    break;
                default:
                    break;
            }
        }
        if(dotick||SDL_GetTicks()-tick>10){
            dotick=false;
            tick=SDL_GetTicks();
            if(kleft){
                switch(i){
                    case 0:
                        if(tr>0)tr--;
                        break;
                    case 1:
                        if(tg>0)tg--;
                        break;
                    case 2:
                        if(tb>0)tb--;
                        break;
                    default:
                        break;
                }
            }
            if(kright){
                switch(i){
                    case 0:
                        if(tr<255)tr++;
                        break;
                    case 1:
                        if(tg<255)tg++;
                        break;
                    case 2:
                        if(tb<255)tb++;
                        break;
                    default:
                        break;
                }
            }
        }
        displaymsg(msg,0,font2h,2);
        displaymsg("Red",scw/4,sch/2-font2h,2);
        displaymsg("Green",scw/4,sch/2,2);
        displaymsg("Blue",scw/4,sch/2+font2h,2);

        blitrect.w=font2w;
        blitrect.h=font2h;
        blitrect.x=font2w*19;
        blitrect.y=font2h*2;
        destrect.x=scw/4-font2w;
        destrect.y=sch/2+(i-1)*font2h;
        SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);

        SDL_Flip(screen);
        SDL_FillRect(screen,NULL,SDL_MapRGB(screen->format,tr,tg,tb));
    }
    return quit;
}

int entertext(char *msg,char text[textlen+1]){
    SDL_Rect blitrect;
    SDL_Rect destrect;
    char tempc[textlen+1];
    strcpy(tempc,text);
    int i;
    for(i=0;text[i]!='\0';i++);
    if(i>textlen-1)i--;
    int j;
    int quit=0;
    while(quit==0){
        while(SDL_PollEvent(&event)){
            switch(event.type){
                case SDL_QUIT:
                    quit=1;
                    break;
                case SDL_KEYDOWN:
                    switch(event.key.keysym.sym){
                        case SDLK_ESCAPE:
                            strcpy(text,tempc);
                            return quit;
                        case SDLK_RETURN:
                            for(j=i;j<textlen;j++)text[j]='\0';
                            return quit;
                        case SDLK_DELETE:
                            for(j=0;j<textlen;j++)text[j]='\0';
                            i=0;
                            break;
                        case SDLK_BACKSPACE:
                            text[i]=' ';
                            if(i>0)text[--i]=' ';
                            break;
                        case SDLK_LEFT:
                            if(i>0)i--;
                            break;
                        case SDLK_RIGHT:
                            if(text[i]!='\0')i++;
                            break;
                        case SDLK_SPACE:
                            text[i++]='_';
                            break;
                        default:
                            if(event.key.keysym.sym>=SDLK_a&&event.key.keysym.sym<=SDLK_z){
                                text[i++]='A'+event.key.keysym.sym-SDLK_a;
                            }else if(event.key.keysym.sym>=SDLK_0&&event.key.keysym.sym<=SDLK_9){
                                text[i++]='0'+event.key.keysym.sym-SDLK_0;
                            }
                            break;
                    }
                    break;
                default:
                    break;
            }
        }
        if(i>textlen-1)return quit;
        displaymsg(msg,0,sch/2-font2h,2);
        displaymsg(text,0,sch/2,1);

        blitrect.w=font2w;
        blitrect.h=font2h;
        blitrect.x=11*font2w;
        blitrect.y=2*font2w;
        destrect.x=i*font2w;
        destrect.y=sch/2;
        SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);

        SDL_Flip(screen);
        SDL_FillRect(screen,NULL,SDL_MapRGB(screen->format,255/3,255/3,255/3));
    }
    return quit;
}

int picktileimage(int precise){
    SDL_Rect blitrect;
    SDL_Rect destrect;
    int tick=SDL_GetTicks();
    int dotick;
    int moveby;
    if(precise)moveby=1;
    else moveby=2;
    int kup=false;
    int kdown=false;
    int kleft=false;
    int kright=false;
    int quit=0;
    while(quit==0){
        while(SDL_PollEvent(&event)){
            switch(event.type){
                case SDL_QUIT:
                    quit=1;
                    break;
                case SDL_KEYUP:
                    switch(event.key.keysym.sym){
                        case SDLK_LCTRL:
                        case SDLK_RCTRL:
                            control=false;
                            moveby=2;
                            break;
                        case SDLK_UP:
                            kup=false;
                            break;
                        case SDLK_DOWN:
                            kdown=false;
                            break;
                        case SDLK_LEFT:
                            kleft=false;
                            break;
                        case SDLK_RIGHT:
                            kright=false;
                            break;
                        default:
                            break;
                    }
                    break;
                case SDL_KEYDOWN:
                    switch(event.key.keysym.sym){
                        case SDLK_ESCAPE:
                            quit=1;
                            break;
                        case SDLK_LCTRL:
                        case SDLK_RCTRL:
                            control=true;
                            moveby=1;
                            break;
                        case SDLK_RETURN:
                            action=0;
                            return quit;
                        case SDLK_UP:
                            dotick=true;
                            kup=true;
                            break;
                        case SDLK_DOWN:
                            dotick=true;
                            kdown=true;
                            break;
                        case SDLK_LEFT:
                            dotick=true;
                            kleft=true;
                            break;
                        case SDLK_RIGHT:
                            dotick=true;
                            kright=true;
                            break;
                        default:
                            break;
                    }
                    break;
                default:
                    break;
            }
        }
        if(dotick||SDL_GetTicks()-tick>200){
            dotick=true;
            tick=SDL_GetTicks();
        }
        if(kup&&dotick){
            if(precise){
                if(tileset->tile[curtile].fy[curquad]-moveby>=0)tileset->tile[curtile].fy[curquad]-=moveby;
            }else{
                if(tileset->tile[curtile].fy[0]-moveby>=0)tileset->tile[curtile].fy[0]-=moveby;
            }
        }
        if(kdown&&dotick){
            if(precise){
                if(tileset->tile[curtile].fy[curquad]+moveby<=tileset->pic->h/smalltilew-1)tileset->tile[curtile].fy[curquad]+=moveby;
            }else{
                if(tileset->tile[curtile].fy[0]+moveby<=tileset->pic->h/smalltilew-1)tileset->tile[curtile].fy[0]+=moveby;
            }
        }
        if(kleft&&dotick){
            if(precise){
                if(tileset->tile[curtile].fx[curquad]-moveby>=0)tileset->tile[curtile].fx[curquad]-=moveby;
            }else{
                if(tileset->tile[curtile].fx[0]-moveby>=0)tileset->tile[curtile].fx[0]-=moveby;
            }
        }
        if(kright&&dotick){
            if(precise){
                if(tileset->tile[curtile].fx[curquad]+moveby<=tileset->pic->w/smalltilew-1)tileset->tile[curtile].fx[curquad]+=moveby;
            }else{
                if(tileset->tile[curtile].fx[0]+moveby<=tileset->pic->w/smalltilew-1)tileset->tile[curtile].fx[0]+=moveby;
            }
        }
        dotick=false;
        if(!precise){
            tileset->tile[curtile].fy[1]=tileset->tile[curtile].fy[0];
            tileset->tile[curtile].fy[2]=tileset->tile[curtile].fy[0]+1;
            tileset->tile[curtile].fy[3]=tileset->tile[curtile].fy[0]+1;
            tileset->tile[curtile].fx[1]=tileset->tile[curtile].fx[0]+1;
            tileset->tile[curtile].fx[2]=tileset->tile[curtile].fx[0];
            tileset->tile[curtile].fx[3]=tileset->tile[curtile].fx[0]+1;
        }
        blitrect.w=tileset->pic->w;
        blitrect.h=tileset->pic->h;
        blitrect.x=0;
        blitrect.y=0;
        if(precise){
            destrect.x=-tileset->tile[curtile].fx[curquad]*smalltilew;
            destrect.y=-tileset->tile[curtile].fy[curquad]*smalltilew;
        }else{
            destrect.x=-tileset->tile[curtile].fx[0]*smalltilew;
            destrect.y=-tileset->tile[curtile].fy[0]*smalltilew;
        }
        SDL_BlitSurface(tileset->pic,&blitrect,screen,&destrect);
        blitrect.w=font2w;
        blitrect.h=font2h;
        if(precise){
            blitrect.x=13*font2w;
            blitrect.y=2*font2w;
        }else{
            blitrect.x=11*font2w;
            blitrect.y=2*font2w;
        }
        destrect.x=0;
        destrect.y=0;
        SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);
        SDL_Flip(screen);
        SDL_FillRect(screen,NULL,SDL_MapRGB(screen->format,255/3,255/3,255/3));
    }
    return quit;
}

void addroom(){
    int quit=0;
    int i;
    int j;
    t_room *temproom=NULL;
    if(room==NULL){
        room=new t_room;
        room->links=0;
        room->id=roomid++;
        room->tileset=NULL;
        room->uscroll=room->dscroll=room->lscroll=room->rscroll=0;
        for(i=0;i<textlen+1;i++)room->name[i]='\0';
        for(i=0;i<roomh;i++){
            for(j=0;j<roomw;j++){
                room->map[i][j]=0;
                room->undermap[i][j]=0;
            }
        }
        room->next=NULL;
        room->prev=NULL;
    }else{
        temproom=room;
        room=new t_room;
        room->links=0;
        room->id=roomid++;
        room->tileset=NULL;
        room->uscroll=room->dscroll=room->lscroll=room->rscroll=0;
        for(i=0;i<textlen+1;i++)room->name[i]='\0';
        for(i=0;i<roomh;i++){
            for(j=0;j<roomw;j++){
                room->map[i][j]=0;
                room->undermap[i][j]=0;
            }
        }
        if((room->next=temproom->next)!=NULL)room->next->prev=room;
        temproom->next=room;
        room->prev=temproom;
    }
}

void addtileset(){
    int quit=0;
    int i;
    t_tileset *tempset=NULL;
    if(tileset==NULL){
        tileset=new t_tileset;
        tileset->links=0;
        tileset->id=tilesetid++;
        tileset->r=tileset->g=tileset->b=0;
        tileset->pic=NULL;
        for(i=0;i<textlen+1;i++)tileset->name[i]='\0';
        tileset->tiles=0;
        tileset->tile=NULL;
        tileset->next=NULL;
        tileset->prev=NULL;
    }else{
        tempset=tileset;
        tileset=new t_tileset;
        tileset->links=0;
        tileset->id=tilesetid++;
        tileset->r=tileset->g=tileset->b=0;
        tileset->pic=NULL;
        for(i=0;i<textlen+1;i++)tileset->name[i]='\0';
        tileset->tiles=0;
        tileset->tile=NULL;
        if((tileset->next=tempset->next)!=NULL)tileset->next->prev=tileset;
        tempset->next=tileset;
        tileset->prev=tempset;
    }
}

int loadtileset(char *name){
    fstream file;
    t_tile *temptile=NULL;
    int i;
    int j;
    int quit=0;
    char filename[textlen*2+15+1];
    if(tileset==NULL)addtileset();
    if(name!=NULL)for(i=0;i<textlen;i++)tileset->name[i]=name[i];

    strcat(strcat(strcpy(filename,"./DATA/TILE/"),tileset->name),".BMP");
    if((tileset->pic=SDL_LoadBMP(filename))==NULL)quit=pausemsg("  !ERROR\nin loadtileset:\nBitmap not found\nwith that name",scw/4,sch/2-font2h*2);

    strcat(strcat(strcpy(filename,"./DATA/TILE/"),tileset->name),".TXT");
    file.open(filename,fstream::in);
    if(!file.is_open()||file.fail()){
        quit=pausemsg("  !ERROR\nin loadtileset:\nCould not\nopen file",scw/4,sch/2-font2h*2);
    }else{
        file>>tileset->r>>tileset->g>>tileset->b;
        file>>tileset->tiles;
        temptile=tileset->tile;
        tileset->tile=new t_tile[tileset->tiles];
        for(i=0;i<tileset->tiles;i++){
            for(j=0;j<4;j++){
                file>>tileset->tile[i].solid[j];
                file>>tileset->tile[i].material[j];
                file>>tileset->tile[i].iceheat[j];
                file>>tileset->tile[i].fx[j];
                file>>tileset->tile[i].fy[j];
            }
        }
        if(file.fail())quit=pausemsg("  !ERROR\nin loadtileset:\nLoad error",scw/4,sch/2-font2h*2);
    }
    file.close();
    file.clear();
    delete temptile;
    if(curtile>tileset->tiles-1)curtile=tileset->tiles-1;
    return quit;
}

int loadroom(char tilesetname[textlen+1]){
    fstream file;
    int i;
    int j;
    int quit=0;
    char filename[textlen*2+15+1];
    if(room==NULL)addroom();
    strcat(strcat(strcat(strcat(strcpy(filename,"./DATA/ROOM/"),tilesetname),"/"),room->name),".TXT");
    file.open(filename,fstream::in);
    if(!file.is_open()||file.fail()){
        quit=pausemsg("  !ERROR\nin loadroom:\nCould not\nopen file",scw/4,sch/2-font2h*2);
    }else{
        file>>room->uscroll;
        file>>room->dscroll;
        file>>room->lscroll;
        file>>room->rscroll;
        for(i=0;i<roomh;i++){
            for(j=0;j<roomw;j++){
                file>>room->map[i][j];
                file>>room->undermap[i][j];
            }
        }
        if(file.fail())quit=pausemsg("  !ERROR\nin loadroom:\nLoad error",scw/4,sch/2-font2h*2);
        else{
            t_tileset *tempset=tileset;
            if(tempset!=NULL){
                while(tempset->prev!=NULL)tempset=tempset->prev;
                while(tempset!=NULL){
                    if(strcmp(tempset->name,tilesetname)==0)break;
                    tempset=tempset->next;
                }
            }
            if(room->tileset!=NULL)room->tileset->links--;
            if(tempset==NULL){
                addtileset();
                quit=loadtileset(tilesetname);
                room->tileset=tileset;
            }else{
                room->tileset=tempset;
            }
            room->tileset->links++;
        }
    }
    file.close();
    file.clear();
    return quit;
}

void setomaproom(){
    if(room!=NULL){
        t_room *tgroom=omap->room[omapy][omapx];
        t_room *temproom=room;
        while(room->prev!=NULL)room=room->prev;
        while(room!=NULL){
            if(room==tgroom)break;
            room=room->next;
        }
        if(room==NULL)room=temproom;
    }
}

int loadomap(){
    fstream file;
    int i;
    int j;
    int k;
    int quit=0;
    t_room *temproom;
    char filename[textlen*2+15+1];
    char tilesetname[textlen+1];
    char roomname[textlen+1];
    strcat(strcat(strcpy(filename,"./DATA/MAP/"),omap->name),".TXT");
    file.open(filename,fstream::in);
    if(!file.is_open()||file.fail()){
        quit=pausemsg("  !ERROR\nin loadomap:\nCould not\nopen file",scw/4,sch/2-font2h*2);
    }else{
        file>>omap->w;
        file>>omap->h;
        for(i=0;i<omap->h;i++){
            for(j=0;j<omap->w;j++){
                if(omap->room[i][j]!=NULL)omap->room[i][j]->links--;
                file>>tilesetname;
                file>>roomname;
                if(strcmp(tilesetname,"X")==0&&strcmp(roomname,"X")==0)omap->room[i][j]=NULL;
                else{
                    temproom=room;
                    if(temproom!=NULL){
                        while(temproom->prev!=NULL)temproom=temproom->prev;
                        while(temproom!=NULL){
                            if(temproom->tileset!=NULL&&strcmp(temproom->tileset->name,tilesetname)==0&&strcmp(temproom->name,roomname)==0)break;
                            temproom=temproom->next;
                        }
                    }
                    if(temproom==NULL){
                        addroom();
                        for(k=0;k<textlen;k++)room->name[k]=roomname[k];
                        quit=loadroom(tilesetname);
                        omap->room[i][j]=room;
                    }else{
                        omap->room[i][j]=temproom;
                    }
                    omap->room[i][j]->links++;
                }
            }
        }
        if(file.fail())quit=pausemsg("  !ERROR\nin loadomap:\nLoad error",scw/4,sch/2-font2h*2);
    }
    file.close();
    file.clear();
    return quit;
}

int tilesetedit(){
    SDL_Rect blitrect;
    SDL_Rect destrect;
    fstream file;
    char filename[textlen*2+15+1];
    int i;
    int j;
    t_tileset *tempset=NULL;
    t_tile *temptile=NULL;
    pageup=pagedown=control=false;
    int quit=0;
    while(quit==0){
        while(SDL_PollEvent(&event)){
            switch(event.type){
                case SDL_QUIT:
                    quit=1;
                    break;
                case SDL_MOUSEBUTTONDOWN:
                    if(tileset!=NULL){
                        i=event.button.y/tilew*roomw+event.button.x/tilew;
                        if(i<tileset->tiles)curtile=i;
                        action=2;
                        return quit;
                    }
                    break;
                case SDL_KEYUP:
                    switch(event.key.keysym.sym){
                        case SDLK_LCTRL:
                        case SDLK_RCTRL:
                            control=false;
                            break;
                        case SDLK_PAGEDOWN:
                            if(pagedown&&!picktile){
                                if(curtile>0)curtile--;
                            }
                            pagedown=false;
                            break;
                        case SDLK_PAGEUP:
                            if(pageup&&!picktile){
                                if(curtile<tileset->tiles-1)curtile++;
                            }
                            pageup=false;
                            break;
                        default:
                            break;
                    }
                    break;
                case SDL_KEYDOWN:
                    switch(event.key.keysym.sym){
                        case SDLK_ESCAPE:
                            quit=1;
                            break;
                        case SDLK_LCTRL:
                        case SDLK_RCTRL:
                            control=true;
                            break;
                        case SDLK_s:
                            if(tileset!=NULL){
                                strcat(strcat(strcpy(filename,"./DATA/TILE/"),tileset->name),".TXT");
                                file.open(filename,fstream::out);
                                if(!file.is_open()||file.fail()){
                                    quit=pausemsg("  !ERROR\nin tilesetedit:\nCould not\nopen file",scw/4,sch/2-font2h*2);
                                }else{
                                    file<<tileset->r<<' ';
                                    file<<tileset->g<<' ';
                                    file<<tileset->b<<'\n';
                                    file<<tileset->tiles<<'\n';
                                    for(i=0;i<tileset->tiles;i++){
                                        for(j=0;j<4;j++){
                                            file<<tileset->tile[i].solid[j]<<' ';
                                            file<<tileset->tile[i].material[j]<<' ';
                                            file<<tileset->tile[i].iceheat[j]<<' ';
                                            file<<tileset->tile[i].fx[j]<<' ';
                                            file<<tileset->tile[i].fy[j]<<'\n';
                                        }
                                    }
                                    if(file.fail())quit=pausemsg("  !ERROR\nin tilesetedit:\nWrite error",scw/4,sch/2-font2h*2);
                                    else quit=pausemsg("Save successful",scw/4,sch/2-font2h);
                                }
                                file.close();
                                file.clear();
                            }
                            break;
                        case SDLK_l:
                            quit=loadtileset(NULL);
                            break;
                        case SDLK_RETURN:
                            if(room!=NULL&&tileset!=NULL){
                                if(room->tileset!=NULL)room->tileset->links--;
                                room->tileset=tileset;
                                room->tileset->links++;
                            }
                            action=2;
                            return quit;
                            break;
                        case SDLK_BACKSPACE:
                            tilesettext=!tilesettext;
                            break;
                        case SDLK_TAB:
                            if(tileset!=NULL&&tileset->tiles>0&&tileset->pic!=NULL){
                                action=1;
                                return quit;
                            }
                            break;
                        case SDLK_F2:
                            action=2;
                            return quit;
                            break;
                        case SDLK_F3:
                            action=3;
                            return quit;
                            break;
                        case SDLK_SPACE:
                            if(tileset!=NULL&&tileset->tiles>0){
                                if(control)tileset->tile[curtile].solid[curquad]=!tileset->tile[curtile].solid[curquad];
                                else{
                                    tileset->tile[curtile].solid[0]=!tileset->tile[curtile].solid[0];
                                    tileset->tile[curtile].solid[1]=tileset->tile[curtile].solid[0];
                                    tileset->tile[curtile].solid[2]=tileset->tile[curtile].solid[0];
                                    tileset->tile[curtile].solid[3]=tileset->tile[curtile].solid[0];
                                }
                            }
                            break;
                        case SDLK_0:
                        case SDLK_1:
                        case SDLK_2:
                        case SDLK_3:
                            if(tileset!=NULL&&tileset->tiles>0){
                                if(control)tileset->tile[curtile].material[curquad]=event.key.keysym.sym-SDLK_0;
                                else for(i=0;i<4;i++)tileset->tile[curtile].material[i]=event.key.keysym.sym-SDLK_0;
                            }
                            break;
                        case SDLK_w:
                            if(tileset!=NULL&&tileset->tiles>0){
                                if(control){
                                    if(++tileset->tile[curtile].iceheat[curquad]>2)tileset->tile[curtile].iceheat[curquad]=0;
                                }else{
                                    if(++tileset->tile[curtile].iceheat[0]>2)tileset->tile[curtile].iceheat[0]=0;
                                    for(i=1;i<4;i++)tileset->tile[curtile].iceheat[i]=tileset->tile[curtile].iceheat[0];
                                }
                            }
                            break;
                        case SDLK_UP:
                            if(picktile&&!control){
                                curtile-=roomw;
                            }else if(pageup||pagedown){
                                picktile=true;
                            }else if(control){
                                if(curquad==2)curquad=0;
                                else if(curquad==3)curquad=1;
                            }
                            break;
                        case SDLK_DOWN:
                            if(picktile&&!control){
                                curtile+=roomw;
                            }else if(pageup||pagedown){
                                picktile=true;
                            }else if(control){
                                if(curquad==0)curquad=2;
                                else if(curquad==1)curquad=3;
                            }
                            break;
                        case SDLK_LEFT:
                            if(picktile&&!control){
                                curtile--;
                            }else if(pageup||pagedown){
                                picktile=true;
                            }else if(control){
                                if(curquad==1)curquad=0;
                                else if(curquad==3)curquad=2;
                            }
                            break;
                        case SDLK_RIGHT:
                            if(picktile&&!control){
                                curtile++;
                            }else if(pageup||pagedown){
                                picktile=true;
                            }else if(control){
                                if(curquad==0)curquad=1;
                                else if(curquad==2)curquad=3;
                            }
                            break;
                        case SDLK_c:
                            quit=entercolour("Tileset Colour:",tileset->r,tileset->g,tileset->b);
                            break;
                        case SDLK_BACKQUOTE:
                            if(tileset!=NULL){
                                if(tileset->links>0){
                                    quit=pausemsg("  !ERROR:\nThis tileset is\nbeing used",scw/4,sch/2-font2h*2);
                                }else{
                                    quit=entertext("Tileset Name:",tileset->name);
                                    strcat(strcat(strcpy(filename,"./DATA/TILE/"),tileset->name),".BMP");
                                    if((tileset->pic=SDL_LoadBMP(filename))==NULL)quit=pausemsg("  !ERROR:\nBitmap not found\nwith that name",scw/4,sch/2-font2h*2);
                                }
                            }
                            break;
                        case SDLK_PAGEDOWN:
                            if(event.key.keysym.mod&KMOD_SHIFT){
                                if(tileset!=NULL&&tileset->prev!=NULL){
                                    tileset=tileset->prev;
                                    curtile=0;
                                }
                            }else if(tileset!=NULL&&!picktile){
                                pagedown=true;
                            }else if(picktile&&!pageup)picktile=false;
                            break;
                        case SDLK_PAGEUP:
                            if(event.key.keysym.mod&KMOD_SHIFT){
                                if(tileset!=NULL&&tileset->next!=NULL){
                                    tileset=tileset->next;
                                    curtile=0;
                                }
                            }else if(tileset!=NULL&&!picktile){
                                pageup=true;
                            }else if(picktile&&!pagedown)picktile=false;
                            break;
                        case SDLK_HOME:
                            if(event.key.keysym.mod&KMOD_SHIFT){
                                addtileset();
                            }else if(tileset!=NULL){
                                temptile=tileset->tile;
                                tileset->tile=new t_tile[++tileset->tiles];
                                for(i=0;i<tileset->tiles-1;i++){
                                    tileset->tile[i]=temptile[i];
                                }
                                for(i=0;i<4;i++){
                                    tileset->tile[tileset->tiles-1].fx[i]=i%2;
                                    tileset->tile[tileset->tiles-1].fy[i]=i/2;
                                    tileset->tile[tileset->tiles-1].solid[i]=0;
                                    tileset->tile[tileset->tiles-1].material[i]=0;
                                    tileset->tile[tileset->tiles-1].iceheat[i]=0;
                                }
                                delete temptile;
                                curtile=tileset->tiles-1;
                            }
                            break;
                        case SDLK_END:
                            if(event.key.keysym.mod&KMOD_SHIFT){
                                if(tileset!=NULL){
                                    if(tileset->links>0){
                                        quit=pausemsg("  !ERROR:\nThis tileset is\nbeing used",scw/4,sch/2-font2h*2);
                                    }else{
                                        tempset=tileset;
                                        if(tileset->next==NULL){
                                            if((tileset=tileset->prev)!=NULL)tileset->next=NULL;
                                        }else{
                                            tileset=tileset->next;
                                            tileset->prev=tempset->prev;
                                            if(tileset->prev!=NULL)tileset->prev->next=tileset;
                                        }
                                        delete tempset->pic;
                                        delete tempset;
                                    }
                                }
                            }else if(tileset!=NULL&&tileset->tiles>0){
                                temptile=tileset->tile;
                                if(--tileset->tiles==0)tileset->tile=NULL;
                                else{
                                    tileset->tile=new t_tile[tileset->tiles];
                                    for(i=0;i<tileset->tiles;i++){
                                        tileset->tile[i]=temptile[i];
                                    }
                                    if(curtile>tileset->tiles-1)curtile=tileset->tiles-1;
                                }
                                delete temptile;
                            }
                            break;
                        default:
                            break;
                    }
                    break;
                default:
                    break;
            }
        }
        if(tileset==NULL){
            // "tileset:"
            blitrect.w=font1w;
            blitrect.h=font1h;
            blitrect.x=0;
            blitrect.y=0;
            destrect.x=0;
            destrect.y=0;
            SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
            // "none"
            blitrect.y=font1h*5;
            destrect.x=font1w;
            SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
        }else{
            if(picktile&&tileset->pic!=NULL){
                if(curtile<0)curtile=0;
                else if(curtile>tileset->tiles-1)curtile=tileset->tiles-1;
                // pick a tile:
                blitrect.w=smalltilew;
                blitrect.h=smalltilew;
                for(i=0;i<tileset->tiles;i++){
                    for(j=0;j<4;j++){
                        blitrect.x=tileset->tile[i].fx[j]*smalltilew;
                        blitrect.y=tileset->tile[i].fy[j]*smalltilew;
                        destrect.x=i%roomw*tilew+(j%2)*smalltilew;
                        destrect.y=i/roomw*tilew+(j/2)*smalltilew;
                        SDL_BlitSurface(tileset->pic,&blitrect,screen,&destrect);
                    }
                }
                blitrect.w=font2w;
                blitrect.h=font2h;
                blitrect.x=font2w*11;
                blitrect.y=font2h*2;
                destrect.x=curtile%roomw*tilew;
                destrect.y=curtile/roomw*tilew;
                SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);
            }
            if(tilesettext||!(picktile&&tileset->pic!=NULL)){
                // "tileset:"
                // "tiles:"
                // "tile:"
                blitrect.w=font1w;
                blitrect.h=font1h*3;
                blitrect.x=0;
                blitrect.y=0;
                destrect.x=0;
                destrect.y=0;
                SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                // tileset name
                displaymsg(tileset->name,font1w,0,2);
                // tiles
                blitrect.w=font0w;
                blitrect.h=font0h;
                blitrect.x=tileset->tiles/10*font0w;
                destrect.x=font1w;
                destrect.y=font1h;
                SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);
                blitrect.x=tileset->tiles%10*font0w;
                destrect.x=font1w+font0w;
                SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);
                if(tileset->tiles==0){
                    // "none"
                    blitrect.w=font1w;
                    blitrect.h=font1h;
                    blitrect.x=0;
                    blitrect.y=font1h*5;
                    destrect.x=font1w;
                    destrect.y=font1h*2;
                    SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                }else{
                    // "solid:"
                    blitrect.w=font1w;
                    blitrect.h=font1h;
                    blitrect.x=0;
                    blitrect.y=font1h*3;
                    destrect.x=0;
                    destrect.y=font1h*3;
                    SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                    // "material:"
                    blitrect.y=font1h*4;
                    destrect.y=font1h*6;
                    SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                    // "ice/heat:"
                    blitrect.y=font1h*12;
                    destrect.y=font1h*9;
                    SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                    // "looks like:"
                    blitrect.y=font1h*6;
                    destrect.y=font1h*12;
                    SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                    // curtile
                    blitrect.w=font0w;
                    blitrect.h=font0h;
                    blitrect.x=curtile/10*font0w;
                    blitrect.y=0;
                    destrect.x=font1w;
                    destrect.y=font1h*2;
                    SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);
                    blitrect.x=curtile%10*font0w;
                    destrect.x=font1w+font0w;
                    SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);

                    for(i=0;i<4;i++){
                        destrect.x=font1w+(i%2+1)*font0w;

                        // solid
                        blitrect.x=tileset->tile[curtile].solid[i]*font0w;
                        destrect.y=font1h*3+i/2*font0h;
                        SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);
                        if(control&&i==curquad)blitrect.x=12*font0w;
                        else blitrect.x=(10+i%2)*font0w;
                        SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);

                        // material
                        blitrect.x=tileset->tile[curtile].material[i]*font0w;
                        destrect.y=font1h*6+i/2*font0h;
                        SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);
                        if(control&&i==curquad)blitrect.x=12*font0w;
                        else blitrect.x=(10+i%2)*font0w;
                        SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);

                        // ice/heat
                        blitrect.x=tileset->tile[curtile].iceheat[i]*font0w;
                        destrect.y=font1h*9+i/2*font0h;
                        SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);
                        if(control&&i==curquad)blitrect.x=12*font0w;
                        else blitrect.x=(10+i%2)*font0w;
                        SDL_BlitSurface(spr_font[0],&blitrect,screen,&destrect);
                    }

                    // looks like...
                    if(tileset->pic==NULL){
                        // "no image"
                        blitrect.w=font1w;
                        blitrect.h=font1h;
                        blitrect.x=0;
                        blitrect.y=font1h*7;
                        destrect.x=font1w;
                        destrect.y=font1h*12;
                        SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                    }else{
                        // tile preview
                        for(i=0;i<4;i++){
                            blitrect.w=smalltilew;
                            blitrect.h=smalltilew;

                            if(control){
                                // four pieces:
                                blitrect.x=tileset->tile[curtile].fx[i]*smalltilew;
                                blitrect.y=tileset->tile[curtile].fy[i]*smalltilew;
                                destrect.x=font1w+tilew+i%2*(smalltilew+2);
                                destrect.y=font1h*12+i/2*(smalltilew+2)-1;
                                SDL_BlitSurface(tileset->pic,&blitrect,screen,&destrect);
                                if(i==curquad){
                                    blitrect.w=font2w;
                                    blitrect.h=font2h;
                                    destrect.x--;
                                    destrect.y--;
                                    blitrect.x=font2w*13;
                                    blitrect.y=font2h*2;
                                    SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);
                                }
                            }else{
                                // one piece:
                                blitrect.x=tileset->tile[curtile].fx[i]*smalltilew;
                                blitrect.y=tileset->tile[curtile].fy[i]*smalltilew;
                                destrect.x=font1w+tilew+i%2*smalltilew;
                                destrect.y=font1h*12+i/2*smalltilew;
                                SDL_BlitSurface(tileset->pic,&blitrect,screen,&destrect);
                            }
                        }
                    }
                }
            }
        }
        SDL_Flip(screen);
        SDL_FillRect(screen,NULL,SDL_MapRGB(screen->format,255/3,255/3,255/3));
    }
    return quit;
}

int omapedit(){
    SDL_Rect blitrect;
    SDL_Rect destrect;
    int i;
    int j;
    int ping=255;
    int x=tgx;
    int y=tgy;
    int tick=SDL_GetTicks();
    int dotick;
    int kup=false;
    int kdown=false;
    int kleft=false;
    int kright=false;
    int kw=false;
    fstream file;
    char filename[textlen*2+15+1];
    t_room *temproom=NULL;
    int quit=0;
    while(quit==0){
        while(SDL_PollEvent(&event)){
            switch(event.type){
                case SDL_QUIT:
                    quit=1;
                    break;
                case SDL_KEYUP:
                    switch(event.key.keysym.sym){
                        case SDLK_UP:
                            kup=false;
                            break;
                        case SDLK_DOWN:
                            kdown=false;
                            break;
                        case SDLK_LEFT:
                            kleft=false;
                            break;
                        case SDLK_RIGHT:
                            kright=false;
                            break;
                        case SDLK_w:
                            kw=false;
                            break;
                        default:
                            break;
                    }
                    break;
                case SDL_KEYDOWN:
                    switch(event.key.keysym.sym){
                        case SDLK_ESCAPE:
                            quit=1;
                            break;
                        case SDLK_F2:
                            action=2;
                            return quit;
                            break;
                        case SDLK_F1:
                            action=0;
                            return quit;
                            break;
                        case SDLK_w:
                            kw=true;
                            break;
                        case SDLK_s:
                            strcat(strcat(strcpy(filename,"./DATA/MAP/"),omap->name),".TXT");
                            file.open(filename,fstream::out);
                            if(!file.is_open()||file.fail()){
                                quit=pausemsg("  !ERROR\nin omapedit:\nCould not\nopen file",scw/4,sch/2-font2h*2);
                            }else{
                                file<<omap->w<<' ';
                                file<<omap->h<<'\n';
                                for(i=0;i<omap->h;i++){
                                    for(j=0;j<omap->w;j++){
                                        if(omap->room[i][j]==NULL){
                                            file<<"X ";
                                            file<<"X\n";
                                        }else{
                                            file<<omap->room[i][j]->tileset->name<<' ';
                                            file<<omap->room[i][j]->name<<'\n';
                                        }
                                    }
                                }
                                if(file.fail())quit=pausemsg("  !ERROR\nin omapedit:\nWrite error",scw/4,sch/2-font2h*2);
                                else quit=pausemsg("Save successful",scw/4,sch/2-font2h);
                            }
                            file.close();
                            file.clear();
                            break;
                        case SDLK_l:
                            quit=loadomap();
                            break;
                        case SDLK_UP:
                            if(event.key.keysym.mod&KMOD_CTRL){
                                if(event.key.keysym.mod&KMOD_SHIFT){
                                    if(omap->h>3)omap->h--;
                                    if(omapy>omap->h-2)omapy=omap->h-2;
                                }else{
                                    for(j=1;j<omap->w-1;j++){
                                        for(i=0;i<omap->h-2;i++){
                                            omap->room[i][j]=omap->room[i+1][j];
                                        }
                                        omap->room[omap->h-2][j]=omap->room[0][j];
                                        omap->room[0][j]=NULL;
                                    }
                                }
                            }else if(event.key.keysym.mod&KMOD_SHIFT){
                                if(omapy>1)omapy--;
                            }else kup=true;
                            break;
                        case SDLK_DOWN:
                            if(event.key.keysym.mod&KMOD_CTRL){
                                if(event.key.keysym.mod&KMOD_SHIFT){
                                    if(omap->h<maxomaph)omap->h++;
                                }else{
                                    for(j=1;j<omap->w-1;j++){
                                        for(i=omap->h-1;i>1;i--){
                                            omap->room[i][j]=omap->room[i-1][j];
                                        }
                                        omap->room[1][j]=omap->room[omap->h-1][j];
                                        omap->room[omap->h-1][j]=NULL;
                                    }
                                }
                            }else if(event.key.keysym.mod&KMOD_SHIFT){
                                if(omapy<omap->h-2)omapy++;
                            }else kdown=true;
                            break;
                        case SDLK_LEFT:
                            if(event.key.keysym.mod&KMOD_CTRL){
                                if(event.key.keysym.mod&KMOD_SHIFT){
                                    if(omap->w>3)omap->w--;
                                    if(omapx>omap->w-2)omapx=omap->w-2;
                                }else{
                                    for(i=1;i<omap->h-1;i++){
                                        for(j=0;j<omap->w-2;j++){
                                            omap->room[i][j]=omap->room[i][j+1];
                                        }
                                        omap->room[i][omap->w-2]=omap->room[i][0];
                                        omap->room[i][0]=NULL;
                                    }
                                }
                            }else if(event.key.keysym.mod&KMOD_SHIFT){
                                if(omapx>1)omapx--;
                            }else kleft=true;
                            break;
                        case SDLK_RIGHT:
                            if(event.key.keysym.mod&KMOD_CTRL){
                                if(event.key.keysym.mod&KMOD_SHIFT){
                                    if(omap->w<maxomapw)omap->w++;
                                }else{
                                    for(i=1;i<omap->h-1;i++){
                                        for(j=omap->w-1;j>1;j--){
                                            omap->room[i][j]=omap->room[i][j-1];
                                        }
                                        omap->room[i][1]=omap->room[i][omap->w-1];
                                        omap->room[i][omap->w-1]=NULL;
                                    }
                                }
                            }else if(event.key.keysym.mod&KMOD_SHIFT){
                                if(omapx<omap->w-2)omapx++;
                            }else kright=true;
                            break;
                        case SDLK_BACKSPACE:
                            overhead2=!overhead2;
                            break;
                        case SDLK_RETURN:
                        case SDLK_SPACE:
                            if(omap->room[omapy][omapx]!=NULL)omap->room[omapy][omapx]->links--;
                            omap->room[omapy][omapx]=room;
                            omap->room[omapy][omapx]->links++;
                            break;
                        case SDLK_DELETE:
                            if(omap->room[omapy][omapx]!=NULL)omap->room[omapy][omapx]->links--;
                            omap->room[omapy][omapx]=NULL;
                            break;
                        case SDLK_TAB:
                            setomaproom();
                            action=2;
                            return quit;
                            break;
                        case SDLK_BACKQUOTE:
                            quit=entertext("Map Name:",omap->name);
                            break;
                        default:
                            break;
                    }
                    break;
                default:
                    break;
            }
        }
        if(dotick||SDL_GetTicks()-tick>20){
            dotick=false;
            tick=SDL_GetTicks();
            if(kup)tgy-=scroll;
            if(kdown)tgy+=scroll;
            if(kleft)tgx-=scroll;
            if(kright)tgx+=scroll;
            x+=(tgx-x)*.2;
            y+=(tgy-y)*.2;
            ping-=10;
            if(ping>255)ping=100;
            if(ping<100)ping=255;
        }
        for(i=0;i<omap->h;i++){
            for(j=0;j<omap->w;j++){
                roompreview(omap->room[i][j],false,-x+j*smallroomw,-y+i*smallroomh,kw);
            }
        }
        roompreview(omap->room[omapy][omapx],true,-x+omapx*smallroomw,-y+omapy*smallroomh,kw);
        if(overhead2){
            // "map:"
            blitrect.w=font1w;
            blitrect.h=font1h;
            blitrect.x=0;
            blitrect.y=font1h*10;
            destrect.x=0;
            destrect.y=0;
            SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
            displaymsg(omap->name,font1w,0,2);
            // "looks like:"
            blitrect.y=font1h*6;
            destrect.y=font1h*2;
            SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
            omappreview(true,font1w,font1h*1.5,x/smallroomw,y/smallroomh);
            putpixel(font1w+omapx*2,font1h*1.5+omapy*2,SDL_MapRGB(screen->format,ping,ping,ping));
        }
        SDL_Flip(screen);
        SDL_FillRect(screen,NULL,SDL_MapRGB(screen->format,255/3,255/3,255/3));
    }
    return quit;
}

int roomedit(){
    SDL_Rect blitrect;
    SDL_Rect destrect;
    int i;
    int j;
    int k;
    fstream file;
    char filename[textlen*2+15+1];
    t_room *temproom=NULL;
    int mx=0;
    int my=0;
    int mdown=false;
    int kup=false;
    int kdown=false;
    int kleft=false;
    int kright=false;
    int kw=false;
    int quit=0;
    while(quit==0){
        while(SDL_PollEvent(&event)){
            switch(event.type){
                case SDL_QUIT:
                    quit=1;
                    break;
                case SDL_MOUSEBUTTONDOWN:
                    if(event.button.button==1){
                        mdown=true;
                        roomx=roomx1=roomx2=event.button.x/tilew;
                        roomy=roomy1=roomy2=event.button.y/tilew;
                    }else if(event.button.button==3){
                        if(!mdown){
                            roomx=roomx1=roomx2=event.button.x/tilew;
                            roomy=roomy1=roomy2=event.button.y/tilew;
                        }
                        if(room!=NULL){
                            for(i=roomy;i<=roomy2;i++){
                                for(j=roomx;j<=roomx2;j++){
                                    if(kw)room->undermap[i][j]=curtile;
                                    else room->map[i][j]=curtile;
                                }
                            }
                        }
                    }
                    break;
                case SDL_MOUSEBUTTONUP:
                    mdown=false;
                    break;
                case SDL_MOUSEMOTION:
                    mx=event.motion.x;
                    my=event.motion.y;
                    if(mdown){
                        if(mx/tilew<roomx1){
                            roomx=mx/tilew;
                            roomx2=roomx1;
                        }else{
                            roomx=roomx1;
                            roomx2=mx/tilew;
                        }
                        if(my/tilew<roomy1){
                            roomy=my/tilew;
                            roomy2=roomy1;
                        }else{
                            roomy=roomy1;
                            roomy2=my/tilew;
                        }
                    }
                    break;
                case SDL_KEYUP:
                    switch(event.key.keysym.sym){
                        case SDLK_w:
                            kw=false;
                            break;
                        default:
                            break;
                    }
                    break;
                case SDL_KEYDOWN:
                    switch(event.key.keysym.sym){
                        case SDLK_ESCAPE:
                            quit=1;
                            break;
                        case SDLK_F1:
                            action=0;
                            return quit;
                            break;
                        case SDLK_F3:
                            action=3;
                            return quit;
                            break;
                        case SDLK_w:
                            kw=true;
                            break;
                        case SDLK_RETURN:
                            action=3;
                            return quit;
                        case SDLK_SPACE:
                            if(room!=NULL){
                                for(i=roomy;i<=roomy2;i++){
                                    for(j=roomx;j<=roomx2;j++){
                                        if(kw)room->undermap[i][j]=curtile;
                                        else room->map[i][j]=curtile;
                                    }
                                }
                            }
                            break;
                        case SDLK_DELETE:
                            if(room!=NULL){
                                for(i=roomy;i<=roomy2;i++){
                                    for(j=roomx;j<=roomx2;j++){
                                        if(kw)room->undermap[i][j]=0;
                                        else room->map[i][j]=0;
                                    }
                                }
                            }
                            break;
                        case SDLK_LSHIFT:
                        case SDLK_RSHIFT:
                            if(room!=NULL){
                                curtile=room->map[roomy1][roomx1];
                            }
                            break;
                        case SDLK_UP:
                            if(event.key.keysym.mod&KMOD_CTRL){
                                room->uscroll=!room->uscroll;
                            }else if(event.key.keysym.mod&KMOD_SHIFT){
                                if(omapy>1&&omap->room[omapy-1][omapx]!=NULL)omapy--;
                                setomaproom();
                            }else{
                                if(roomy>0)roomy--;
                                roomy1=roomy2=roomy;
                            }
                            break;
                        case SDLK_DOWN:
                            if(event.key.keysym.mod&KMOD_CTRL){
                                room->dscroll=!room->dscroll;
                            }else if(event.key.keysym.mod&KMOD_SHIFT){
                                if(omapy<omap->h-2&&omap->room[omapy+1][omapx]!=NULL)omapy++;
                                setomaproom();
                            }else{
                                if(roomy<roomw-1)roomy++;
                                roomy1=roomy2=roomy;
                            }
                            break;
                        case SDLK_LEFT:
                            if(event.key.keysym.mod&KMOD_CTRL){
                                room->lscroll=!room->lscroll;
                            }else if(event.key.keysym.mod&KMOD_SHIFT){
                                if(omapx>1&&omap->room[omapy][omapx-1]!=NULL)omapx--;
                                setomaproom();
                            }else{
                                if(roomx>0)roomx--;
                                roomx1=roomx2=roomx;
                            }
                            break;
                        case SDLK_RIGHT:
                            if(event.key.keysym.mod&KMOD_CTRL){
                                room->rscroll=!room->rscroll;
                            }else if(event.key.keysym.mod&KMOD_SHIFT){
                                if(omapx<omap->w-2&&omap->room[omapy][omapx+1]!=NULL)omapx++;
                                setomaproom();
                            }else{
                                if(roomx<roomw-1)roomx++;
                                roomx1=roomx2=roomx;
                            }
                            break;
                        case SDLK_TAB:
                            action=0;
                            return quit;
                            break;
                        case SDLK_BACKSPACE:
                            overhead=!overhead;
                            break;
                        case SDLK_BACKQUOTE:
                            if(room!=NULL){
                                if(room->links>0){
                                    quit=pausemsg("  !ERROR:\nThis room is\nbeing used",scw/4,sch/2-font2h*2);
                                }else{
                                    quit=entertext("Room Name:",room->name);
                                }
                            }
                            break;
                        case SDLK_s:
                            if(room!=NULL&&room->tileset!=NULL){
                                strcat(strcat(strcat(strcat(strcpy(filename,"./DATA/ROOM/"),room->tileset->name),"/"),room->name),".TXT");
                                file.open(filename,fstream::out);
                                if(!file.is_open()||file.fail()){
                                    quit=pausemsg("  !ERROR\nin roomedit:\nCould not\nopen file",scw/4,sch/2-font2h*2);
                                }else{
                                    file<<room->uscroll<<' ';
                                    file<<room->dscroll<<' ';
                                    file<<room->lscroll<<' ';
                                    file<<room->rscroll<<'\n';
                                    for(i=0;i<roomh;i++){
                                        for(j=0;j<roomw;j++){
                                            file<<room->map[i][j]<<' ';
                                            file<<room->undermap[i][j]<<'\n';
                                        }
                                    }
                                    if(file.fail())quit=pausemsg("  !ERROR\nin roomedit:\nWrite error",scw/4,sch/2-font2h*2);
                                    else quit=pausemsg("Save successful",scw/4,sch/2-font2h);
                                }
                                file.close();
                                file.clear();
                            }
                            break;
                        case SDLK_l:
                            if(room->tileset==NULL)quit=pausemsg("  !ERROR:\nMust specify a\ntileset",scw/4,sch/2-font2h);
                            else quit=loadroom(room->tileset->name);
                            break;
                        case SDLK_PAGEDOWN:
                            if(room!=NULL&&room->prev!=NULL){
                                room=room->prev;
                            }
                            break;
                        case SDLK_PAGEUP:
                            if(room!=NULL&&room->next!=NULL){
                                room=room->next;
                            }
                            break;
                        case SDLK_HOME:
                            addroom();
                            break;
                        case SDLK_END:
                            if(room!=NULL){
                                if(room->links>0){
                                    quit=pausemsg("  !ERROR:\nThis room is\nbeing used",scw/4,sch/2-font2h*2);
                                }else{
                                    if(room->tileset!=NULL)room->tileset->links--;
                                    temproom=room;
                                    if(room->next==NULL){
                                        if((room=room->prev)!=NULL)room->next=NULL;
                                    }else{
                                        room=room->next;
                                        room->prev=temproom->prev;
                                        if(room->prev!=NULL)room->prev->next=room;
                                    }
                                    delete temproom;
                                }
                            }
                            break;
                        default:
                            break;
                    }
                    break;
                default:
                    break;
            }
        }
        if(room!=NULL){
            if(room->tileset!=NULL&&room->tileset->pic!=NULL){
                blitrect.w=smalltilew;
                blitrect.h=smalltilew;
                for(i=0;i<roomh;i++){
                    for(j=0;j<roomw;j++){
                        if(room->tileset->tiles>room->map[i][j]){
                            if(kw){
                                for(k=0;k<4;k++){
                                    blitrect.x=room->tileset->tile[room->undermap[i][j]].fx[k]*smalltilew;
                                    blitrect.y=room->tileset->tile[room->undermap[i][j]].fy[k]*smalltilew;
                                    destrect.x=j*tilew+k%2*smalltilew;
                                    destrect.y=i*tilew+k/2*smalltilew;
                                    SDL_BlitSurface(room->tileset->pic,&blitrect,screen,&destrect);
                                }
                            }else{
                                for(k=0;k<4;k++){
                                    if(room->tileset->tile[room->map[i][j]].material[k]==0){
                                        blitrect.x=room->tileset->tile[room->undermap[i][j]].fx[k]*smalltilew;
                                        blitrect.y=room->tileset->tile[room->undermap[i][j]].fy[k]*smalltilew;
                                    }else{
                                        blitrect.x=room->tileset->tile[room->map[i][j]].fx[k]*smalltilew;
                                        blitrect.y=room->tileset->tile[room->map[i][j]].fy[k]*smalltilew;
                                    }
                                    destrect.x=j*tilew+k%2*smalltilew;
                                    destrect.y=i*tilew+k/2*smalltilew;
                                    SDL_BlitSurface(room->tileset->pic,&blitrect,screen,&destrect);
                                }
                            }
                        }
                    }
                }
            }
            blitrect.w=font2w;
            blitrect.h=font2h;
            blitrect.y=2*font2h;
            for(i=roomx;i<=roomx2;i++){
                blitrect.x=15*font2w;
                destrect.x=i*tilew;
                destrect.y=roomy*tilew;
                SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);
                blitrect.x=17*font2w;
                destrect.x=i*tilew;
                destrect.y=roomy2*tilew;
                SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);
            }
            for(i=roomy;i<=roomy2;i++){
                blitrect.x=14*font2w;
                destrect.x=roomx*tilew;
                destrect.y=i*tilew;
                SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);
                blitrect.x=16*font2w;
                destrect.x=roomx2*tilew;
                destrect.y=i*tilew;
                SDL_BlitSurface(spr_font[2],&blitrect,screen,&destrect);
            }
            if(overhead){
                // "room:"
                // "uses room->tileset:"
                blitrect.w=font1w;
                blitrect.h=font1h*2;
                blitrect.x=0;
                blitrect.y=font1h*8;
                destrect.x=0;
                destrect.y=0;
                SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                // room name
                displaymsg(room->name,font1w,0,2);
                // room->tileset name
                if(room->tileset!=NULL)displaymsg(room->tileset->name,font1w,font1h,2);
                else{
                    // "none"
                    blitrect.w=font1w;
                    blitrect.h=font1h;
                    blitrect.x=0;
                    blitrect.y=font1h*5;
                    destrect.x=font1w;
                    destrect.y=font1h;
                    SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                }
                // "looks like:"
                blitrect.w=font1w;
                blitrect.h=font1h;
                blitrect.x=0;
                blitrect.y=font1h*6;
                destrect.x=0;
                destrect.y=font1h*3;
                SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                if(room->tileset!=NULL){
                    roompreview(room,true,font1w+tilew,font1h*2.5,kw);
                }else{
                    // "no image"
                    blitrect.w=font1w;
                    blitrect.h=font1h;
                    blitrect.x=0;
                    blitrect.y=font1h*7;
                    destrect.x=font1w;
                    destrect.y=font1h*3;
                    SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                }
                // "scrolls:"
                blitrect.w=font1w;
                blitrect.h=font1h;
                blitrect.x=0;
                blitrect.y=font1h*11;
                destrect.x=0;
                destrect.y=font1h*5;
                SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
                if(room->uscroll)displaymsg("U",font1w,font1h*5,1);
                if(room->dscroll)displaymsg("D",font1w+font2w,font1h*5,1);
                if(room->lscroll)displaymsg("L",font1w+font2w*2,font1h*5,1);
                if(room->rscroll)displaymsg("R",font1w+font2w*3,font1h*5,1);
            }
        }else{
            // "room:"
            blitrect.w=font1w;
            blitrect.h=font1h;
            blitrect.x=0;
            blitrect.y=font1h*8;
            destrect.x=0;
            destrect.y=0;
            SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
            // "none"
            blitrect.w=font1w;
            blitrect.h=font1h;
            blitrect.x=0;
            blitrect.y=font1h*5;
            destrect.x=font1w;
            destrect.y=0;
            SDL_BlitSurface(spr_font[1],&blitrect,screen,&destrect);
        }
        SDL_Flip(screen);
        SDL_FillRect(screen,NULL,SDL_MapRGB(screen->format,255/3,255/3,255/3));
    }
    return quit;
}

int main(int argc,char *argv[]){
    fstream file;
    char filename[textlen*2+15+1];
    int quit=0;
    SDL_Rect blitrect;
    int i;
    int j;

    errout.open("./ERROUT.TXT",fstream::out);

    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_JOYSTICK)<0){
        errout<<"Error on SDL_Init: "<<SDL_GetError();
        goto errquit;
    }

    if((screen=SDL_SetVideoMode(scw,sch,32,scflags))==NULL){
        errout<<"Error on SDL_SetVideoMode: "<<SDL_GetError();
        goto errquit;
    }
    blitrect.x=0;
    blitrect.y=0;
    blitrect.w=scw;
    blitrect.h=sch;
    SDL_SetClipRect(screen,&blitrect);

    SDL_FillRect(screen,NULL,SDL_MapRGB(screen->format,255/3,255/3,255/3));

    file.open("./DATA/FONT/DATA.TXT",fstream::in);
    if(!file.is_open()||file.fail()){
        quit=pausemsg("  !ERROR\nin main:\nCould not open\n font data",scw/4,sch/2-font2h*2);
    }else{
        file>>fontsize;
        spr_font_file=new char*[fontsize];
        spr_font=new SDL_Surface*[fontsize];
        for(i=0;i<fontsize;i++){
            spr_font_file[i]=new char[textlen*2+15+1];
            file>>spr_font_file[i];
            strcat(strcat(strcpy(filename,"./DATA/FONT/"),spr_font_file[i]),".BMP");
            if((spr_font[i]=SDL_LoadBMP(filename))==NULL){
                errout<<"Error loading font \""<<spr_font_file[i]<<"\": "<<SDL_GetError();
                goto errquit;
            }
            SDL_SetColorKey(spr_font[i],SDL_SRCCOLORKEY|SDL_RLEACCEL,SDL_MapRGB(screen->format,0,64,64));
        }
    }
    file.close();
    file.clear();

    omap=new t_omap;
    for(i=0;i<textlen+1;i++)omap->name[i]='\0';
    strcpy(omap->name,"METROID");
    omap->w=3;
    omap->h=3;
    for(i=0;i<maxomaph;i++){
        for(j=0;j<maxomapw;j++){
            omap->room[i][j]=NULL;
        }
    }

    while(quit==0){
        switch(action){
            case 0:
                quit=tilesetedit();
                break;
            case 1:
                quit=picktileimage(control);
                break;
            case 2:
                quit=roomedit();
                break;
            case 3:
                quit=omapedit();
                break;
            default:
                break;
        }
        if(quit)quit=!pausemsg("!Do u rly want\nto quit???\nEnter means yes",scw/4,sch/2-font2h*2);
    }

    {
        t_tileset *tempset;
        while(tileset->prev!=NULL)tileset=tileset->prev;
        while(tileset!=NULL){
            tempset=tileset;
            tileset=tileset->next;
            delete tempset->pic;
            delete tempset;
        }
        t_room *temproom;
        while(room->prev!=NULL)room=room->prev;
        while(room!=NULL){
            temproom=room;
            room=room->next;
            delete temproom;
        }
    }

errquit:
    errout.flush();
    errout.close();
    return 0;
}
