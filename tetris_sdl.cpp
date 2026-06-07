// =============================================================================
// tetris_sdl.cpp  –  Tetris  |  Linux + Windows  |  SDL2 + SDL2_mixer + SDL2_ttf
// Licenca: MIT  |  github.com/SEU_USUARIO/tetris
//
// Linux:   make
// Windows: build_windows_sdl.bat  (requer SDL2 dev libs para MinGW)
// =============================================================================
#ifdef _WIN32
#  define SDL_MAIN_HANDLED
#  include <windows.h>
#endif
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_ttf.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <algorithm>
using std::min; using std::max;

// ============================================================
//  Layout
// ============================================================
static const int BOARD_W=10, BOARD_H=20, CELL=28;
static const int BOARD_X=10, BOARD_Y=10;
static const int INFO_X = BOARD_X + BOARD_W*CELL + 18;  // 308
static const int INFO_W = 158;
static const int WIN_W  = INFO_X + INFO_W + 16;          // 482
static const int WIN_H  = BOARD_Y + BOARD_H*CELL + 30;   // 600
static const int ANIM_TOTAL=8, ANIM_MS=50;

// ============================================================
//  Tipo de cor simples (independente de plataforma)
// ============================================================
struct Col { Uint8 r,g,b;
    Col():r(0),g(0),b(0){}
    Col(Uint8 r,Uint8 g,Uint8 b):r(r),g(g),b(b){}
};
static SDL_Color SC(Col c,Uint8 a=255){return {c.r,c.g,c.b,a};}
static Col Lighter(Col c,int d){
    return Col((Uint8)min(255,c.r+d),(Uint8)min(255,c.g+d),(Uint8)min(255,c.b+d));
}
static Col Darker(Col c,int d){
    return Col((Uint8)max(0,c.r-d),(Uint8)max(0,c.g-d),(Uint8)max(0,c.b-d));
}

// ============================================================
//  Paletas (Classico / Terra / Neon / Gelo)
// ============================================================
struct Palette {
    const char* name;
    Col accent, bg, emptyCell, gridLine, flash;
    Col pieces[7]; // I O T S Z J L
};
static const int PAL_COUNT=4;
static const Palette PALS[PAL_COUNT]={
    {"Classico",
     Col(220,220,220),Col(22,22,28),Col(16,16,20),Col(34,34,44),Col(255,255,200),
     {Col(0,210,210),Col(210,210,0),Col(170,0,210),Col(0,180,0),Col(210,30,30),Col(30,60,210),Col(210,130,0)}},
    {"Terra",
     Col(215,165,45),Col(18,11,7),Col(13,8,4),Col(38,24,14),Col(255,215,140),
     {Col(185,90,28),Col(215,165,45),Col(118,48,14),Col(160,115,48),Col(88,38,10),Col(200,112,32),Col(138,82,28)}},
    {"Neon",
     Col(0,240,200),Col(7,7,16),Col(4,4,11),Col(20,20,42),Col(255,255,255),
     {Col(0,240,228),Col(238,228,0),Col(218,0,255),Col(0,255,78),Col(255,18,98),Col(0,118,255),Col(255,108,0)}},
    {"Gelo",
     Col(160,222,252),Col(9,13,24),Col(6,10,19),Col(20,30,50),Col(200,242,255),
     {Col(0,198,220),Col(188,228,255),Col(58,128,212),Col(0,162,200),Col(108,182,228),Col(18,78,180),Col(142,212,240)}},
};
static Col PieceCol(int idx,int pal){
    if(idx<=0)return PALS[pal].emptyCell;
    return PALS[pal].pieces[idx-1];
}

// ============================================================
//  Dificuldades
// ============================================================
struct Diff {
    const char *name,*desc;
    int   startLevel;
    float speedMul;
    int   scoreBonus;
    Col   color,textColor;
};
static const int DIFF_COUNT=5;
static const Diff DIFFS[DIFF_COUNT]={
    {"FICA FRIO",   "Muito facil",             1,2.80f,  0,Col(80,200,230), Col(20,20,20)},
    {"AQUECIMENTO", "Esquentando os motores",  1,1.70f, 10,Col(220,210,60), Col(20,20,20)},
    {"TOSTANDO",    "O jogo real comeca aqui", 1,1.00f, 25,Col(220,110,30), Col(240,240,240)},
    {"FRITANDO",    "Desafiador",              4,0.52f, 60,Col(210,45,20),  Col(240,240,240)},
    {"TETRIS!",     "Boa sorte",               8,0.16f,150,Col(140,0,0),    Col(255,200,200)},
};

// ============================================================
//  Formas (7 pecas x 4 rotacoes x 4x4)
// ============================================================
static const int SHP[7][4][4][4]={
    {{{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},{{0,0,1,0},{0,0,1,0},{0,0,1,0},{0,0,1,0}},
     {{0,0,0,0},{0,0,0,0},{1,1,1,1},{0,0,0,0}},{{0,1,0,0},{0,1,0,0},{0,1,0,0},{0,1,0,0}}},
    {{{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},{{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
     {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},{{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}}},
    {{{0,1,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},{{0,1,0,0},{0,1,1,0},{0,1,0,0},{0,0,0,0}},
     {{0,0,0,0},{1,1,1,0},{0,1,0,0},{0,0,0,0}},{{0,1,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}}},
    {{{0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},{{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,0,0}},
     {{0,0,0,0},{0,1,1,0},{1,1,0,0},{0,0,0,0}},{{1,0,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}}},
    {{{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},{{0,0,1,0},{0,1,1,0},{0,1,0,0},{0,0,0,0}},
     {{0,0,0,0},{1,1,0,0},{0,1,1,0},{0,0,0,0}},{{0,1,0,0},{1,1,0,0},{1,0,0,0},{0,0,0,0}}},
    {{{1,0,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},{{0,1,1,0},{0,1,0,0},{0,1,0,0},{0,0,0,0}},
     {{0,0,0,0},{1,1,1,0},{0,0,1,0},{0,0,0,0}},{{0,1,0,0},{0,1,0,0},{1,1,0,0},{0,0,0,0}}},
    {{{0,0,1,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},{{0,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,0,0}},
     {{0,0,0,0},{1,1,1,0},{1,0,0,0},{0,0,0,0}},{{1,1,0,0},{0,1,0,0},{0,1,0,0},{0,0,0,0}}},
};

// ============================================================
//  Estado do jogo
// ============================================================
enum GameState{GS_MENU,GS_PLAY,GS_OVER};
static bool g_paused=false;

struct Game{
    GameState state;
    int  board[BOARD_H][BOARD_W];
    int  piece,rot,px,py,next;
    int  score,level,lines;
    int  hi[DIFF_COUNT];
    int  diff,palette;
    bool rotCCW,showGrid,soundOn;
    bool animActive;
    int  animRows[4],animCount,animFrame;
    int  pendingPts,pendingLines;
} G;

// Rects dos botoes (deteccao de clique)
static SDL_Rect g_btnRot={},g_btnGrid={},g_btnPal={},g_btnSound={};
static SDL_Rect g_menuDiff[DIFF_COUNT]={},g_menuPal[PAL_COUNT]={};

// ============================================================
//  Globais SDL
// ============================================================
static SDL_Window*   g_win =nullptr;
static SDL_Renderer* g_ren =nullptr;
static Mix_Chunk*    g_sndBloco=nullptr;
static Mix_Chunk*    g_sndLinha=nullptr;

// Fontes: tamanhos 11 13 15 18 24 38
static TTF_Font* g_fonts[6]={};
static const int FSIZES[6]={11,13,15,18,24,38};
enum FI{FI_11=0,FI_13,FI_15,FI_18,FI_24,FI_38};

static Uint32 g_lastFall=0,g_lastAnim=0;
static char   g_dataDir[512]="./";

// ============================================================
//  Pontuacao persistente
// ============================================================
static void ScorePath(char* out,int sz){
#ifdef _WIN32
    snprintf(out,sz,"%stetris_scores.txt",g_dataDir);
#else
    const char* home=getenv("HOME");
    if(home) snprintf(out,sz,"%s/.tetris_scores.txt",home);
    else     snprintf(out,sz,"./tetris_scores.txt");
#endif
}
static void SaveScores(){
    char p[512]; ScorePath(p,sizeof(p));
    FILE* f=fopen(p,"w"); if(!f)return;
    for(int i=0;i<DIFF_COUNT;i++) fprintf(f,"%d\n",G.hi[i]);
    fclose(f);
}
static void LoadScores(){
    char p[512]; ScorePath(p,sizeof(p));
    FILE* f=fopen(p,"r"); if(!f)return;
    for(int i=0;i<DIFF_COUNT;i++) fscanf(f,"%d",&G.hi[i]);
    fclose(f);
}

// ============================================================
//  Logica do jogo
// ============================================================
static int FallMs(){
    static const int T[]={800,720,630,550,470,380,300,220,130,100,80};
    int i=G.level-1; if(i<0)i=0; if(i>10)i=10;
    return max(30,(int)(T[i]*DIFFS[G.diff].speedMul));
}
static void SpawnPiece(){G.piece=G.next;G.next=rand()%7;G.rot=0;G.px=3;G.py=0;}
static bool Collide(int p,int r,int x,int y){
    for(int row=0;row<4;row++)for(int col=0;col<4;col++)
        if(SHP[p][r][row][col]){
            int nx=x+col,ny=y+row;
            if(nx<0||nx>=BOARD_W||ny>=BOARD_H)return true;
            if(ny>=0&&G.board[ny][nx])return true;
        }
    return false;
}
static void PlaySfx(Mix_Chunk* c){if(G.soundOn&&c)Mix_PlayChannel(-1,c,0);}

static void FinishClear(){
    for(int i=G.animCount-1;i>=0;i--){
        int r=G.animRows[i];
        for(int rr=r;rr>0;rr--)memcpy(G.board[rr],G.board[rr-1],BOARD_W*sizeof(int));
        memset(G.board[0],0,BOARD_W*sizeof(int));
    }
    G.lines+=G.pendingLines;
    G.score+=G.pendingPts*(100+DIFFS[G.diff].scoreBonus)/100;
    G.level=DIFFS[G.diff].startLevel+G.lines/10;
    if(G.score>G.hi[G.diff]){G.hi[G.diff]=G.score;SaveScores();}
    G.animActive=false;G.animCount=0;G.pendingPts=G.pendingLines=0;
    SpawnPiece();
    if(Collide(G.piece,G.rot,G.px,G.py))G.state=GS_OVER;
    else g_lastFall=SDL_GetTicks();
}
static void Lock(){
    for(int r=0;r<4;r++)for(int c=0;c<4;c++)
        if(SHP[G.piece][G.rot][r][c]){int nx=G.px+c,ny=G.py+r;if(ny>=0)G.board[ny][nx]=G.piece+1;}
    static const int PTS[]={0,100,300,500,800};
    G.animCount=0;
    for(int r=BOARD_H-1;r>=0;r--){
        bool full=true;
        for(int c=0;c<BOARD_W;c++)if(!G.board[r][c]){full=false;break;}
        if(full&&G.animCount<4)G.animRows[G.animCount++]=r;
    }
    if(G.animCount>0){
        G.pendingLines=G.animCount;G.pendingPts=PTS[G.animCount]*G.level;
        G.animActive=true;G.animFrame=0;
        PlaySfx(g_sndLinha);
        g_lastAnim=SDL_GetTicks();
    } else {
        PlaySfx(g_sndBloco);
        SpawnPiece();
        if(Collide(G.piece,G.rot,G.px,G.py))G.state=GS_OVER;
        else g_lastFall=SDL_GetTicks();
    }
}
static void StartGame(int diff){
    int hi[DIFF_COUNT];memcpy(hi,G.hi,sizeof(hi));
    bool rccw=G.rotCCW,sg=G.showGrid,snd=G.soundOn;int pal=G.palette;
    memset(&G,0,sizeof(G));
    memcpy(G.hi,hi,sizeof(hi));
    G.rotCCW=rccw;G.showGrid=sg;G.soundOn=snd;G.palette=pal;
    G.diff=diff;G.state=GS_PLAY;G.level=DIFFS[diff].startLevel;
    G.next=rand()%7;SpawnPiece();g_paused=false;
    g_lastFall=SDL_GetTicks();
}

// ============================================================
//  Primitivos de render
// ============================================================
static void SetC(Col c,Uint8 a=255){SDL_SetRenderDrawColor(g_ren,c.r,c.g,c.b,a);}
static void FillR(int x,int y,int w,int h){SDL_Rect r={x,y,w,h};SDL_RenderFillRect(g_ren,&r);}
static void LineR(int x1,int y1,int x2,int y2){SDL_RenderDrawLine(g_ren,x1,y1,x2,y2);}
static void OutR(int x,int y,int w,int h){SDL_Rect r={x,y,w,h};SDL_RenderDrawRect(g_ren,&r);}

static void DrawCell(int col,int row,Col c,int ox,int oy){
    int x=ox+col*CELL,y=oy+row*CELL;
    SetC(c);FillR(x,y,CELL-1,CELL-1);
    SetC(Lighter(c,90));LineR(x,y,x+CELL-2,y);LineR(x,y,x,y+CELL-2);
    SetC(Darker(c,70));LineR(x+CELL-1,y,x+CELL-1,y+CELL-1);LineR(x,y+CELL-1,x+CELL-1,y+CELL-1);
}

// Renderiza texto via SDL_ttf (cria textura por chamada – simples e correto para 60fps)
static void TOut(FI fi,const char* txt,int x,int y,Col c,bool bold=false,Uint8 a=255){
    TTF_Font* f=g_fonts[fi];if(!f||!txt||!txt[0])return;
    TTF_SetFontStyle(f,bold?TTF_STYLE_BOLD:TTF_STYLE_NORMAL);
    SDL_Surface* s=TTF_RenderUTF8_Blended(f,txt,SC(c,a));if(!s)return;
    SDL_Texture* t=SDL_CreateTextureFromSurface(g_ren,s);SDL_FreeSurface(s);if(!t)return;
    int w,h;SDL_QueryTexture(t,nullptr,nullptr,&w,&h);
    SDL_Rect dst={x,y,w,h};SDL_RenderCopy(g_ren,t,nullptr,&dst);
    SDL_DestroyTexture(t);
}

static SDL_Rect DrawHudBtn(int x,int y,int w,int h,const char* top,const char* val,Col valC){
    Col bg={35,40,55};
    SetC(bg);FillR(x,y,w,h);
    SetC(Lighter(bg,65));LineR(x,y+h-1,x,y);LineR(x,y,x+w-1,y);
    SetC(Darker(bg,15));LineR(x+w-1,y,x+w-1,y+h-1);LineR(x,y+h-1,x+w-1,y+h-1);
    TOut(FI_11,top,x+6,y+4,Col{160,160,175});
    TOut(FI_15,val,x+6,y+19,valC,true);
    return {x,y,w,h};
}

static void DrawColorStrip(int x,int y,const Col* cols,int n,int sw,int sh){
    for(int i=0;i<n;i++){
        SetC(cols[i]);FillR(x+i*sw,y,sw-1,sh);
        SetC(Lighter(cols[i],55));LineR(x+i*sw,y+sh-1,x+i*sw,y);LineR(x+i*sw,y,x+i*sw+sw-2,y);
    }
}

// ============================================================
//  Tela de menu
// ============================================================
static void RenderMenu(){
    SetC(Col{12,12,18});SDL_RenderClear(g_ren);

    TOut(FI_38,"TETRIS",BOARD_X,22,Col{255,255,255},true);
    TOut(FI_15,"Dificuldade:",BOARD_X,72,Col{130,130,150});

    int bw=278,bh=54,bx=BOARD_X,by=90;
    for(int i=0;i<DIFF_COUNT;i++){
        const Diff& d=DIFFS[i];
        SetC(Lighter(d.color,28));FillR(bx,by,bw,bh/2);
        SetC(d.color);FillR(bx,by+bh/2,bw,bh/2);
        SetC(Lighter(d.color,65));OutR(bx,by,bw,bh);

        char num[3];snprintf(num,3,"%d",i+1);
        TOut(FI_24,num,bx+10,by+15,d.textColor,true);
        TOut(FI_18,d.name,bx+40,by+7,d.textColor,true);
        TOut(FI_13,d.desc,bx+40,by+30,Darker(d.textColor,20));
        if(d.startLevel>1){char s[22];snprintf(s,22,"Nivel ini: %d",d.startLevel);TOut(FI_11,s,bx+bw-102,by+7,d.textColor);}
        if(d.scoreBonus>0){char s[18];snprintf(s,18,"+%d%% pts",d.scoreBonus);TOut(FI_11,s,bx+bw-72,by+30,d.textColor,true);}
        g_menuDiff[i]={bx,by,bw,bh};
        by+=bh+7;
    }
    TOut(FI_13,"Clique ou tecle  1 - 5",bx,by+8,Col{70,70,90});

    // coluna direita: paletas + recordes
    int rx=INFO_X,rw=INFO_W,ry=22;
    TOut(FI_13,"Paleta de Cores:",rx,ry,Col{130,130,150});ry+=20;
    for(int i=0;i<PAL_COUNT;i++){
        const Palette& p=PALS[i];bool sel=(i==G.palette);
        SetC(sel?Col{45,50,68}:Col{28,28,38});FillR(rx,ry,rw-2,46);
        SetC(sel?p.accent:Col{55,55,70});OutR(rx,ry,rw-2,46);
        if(sel){SetC(p.accent);FillR(rx+2,ry+2,4,42);}
        TOut(FI_15,p.name,rx+10,ry+5,sel?p.accent:Col{160,160,180},sel);
        DrawColorStrip(rx+10,ry+28,p.pieces,7,19,13);
        g_menuPal[i]={rx,ry,rw-2,46};ry+=52;
    }
    ry+=8;
    TOut(FI_13,"Recordes:",rx,ry,Col{130,130,150});ry+=16;
    for(int i=0;i<DIFF_COUNT;i++){
        TOut(FI_11,DIFFS[i].name,rx,ry,DIFFS[i].color,true);ry+=13;
        char hb[20];snprintf(hb,20,"%d",G.hi[i]);
        TOut(FI_13,hb,rx,ry,Col{255,228,68},true);ry+=18;
    }
}

// ============================================================
//  Tela de jogo
// ============================================================
static void RenderGame(){
    const Palette& pal=PALS[G.palette];
    const Col dcol=DIFFS[G.diff].color;
    SetC(pal.bg);SDL_RenderClear(g_ren);

    // borda tabuleiro
    SetC(dcol);OutR(BOARD_X-2,BOARD_Y-2,BOARD_W*CELL+4,BOARD_H*CELL+4);

    bool flashOn=G.animActive&&(G.animFrame%2==0);
    bool isAnim[BOARD_H]={};
    if(G.animActive)for(int i=0;i<G.animCount;i++)isAnim[G.animRows[i]]=true;

    for(int r=0;r<BOARD_H;r++)for(int c=0;c<BOARD_W;c++){
        int v=G.board[r][c];
        int x=BOARD_X+c*CELL,y=BOARD_Y+r*CELL;
        if(isAnim[r]){
            DrawCell(c,r,flashOn?pal.flash:Darker(dcol,80),BOARD_X,BOARD_Y);
        } else if(v){
            DrawCell(c,r,PieceCol(v,G.palette),BOARD_X,BOARD_Y);
        } else {
            SetC(pal.emptyCell);FillR(x,y,CELL-1,CELL-1);
            if(G.showGrid){SetC(pal.gridLine);LineR(x+CELL-1,y,x+CELL-1,y+CELL-1);LineR(x,y+CELL-1,x+CELL-1,y+CELL-1);}
        }
    }

    if(G.state==GS_PLAY&&!G.animActive){
        Col pc=PieceCol(G.piece+1,G.palette);
        for(int r=0;r<4;r++)for(int c=0;c<4;c++)
            if(SHP[G.piece][G.rot][r][c]&&G.py+r>=0)
                DrawCell(G.px+c,G.py+r,pc,BOARD_X,BOARD_Y);
    }

    // HUD
    int ty=BOARD_Y,ix=INFO_X;
    SetC(Darker(dcol,80));FillR(ix,ty,INFO_W-4,22);
    TOut(FI_13,DIFFS[G.diff].name,ix+5,ty+3,dcol,true);ty+=26;

    auto InfoRow=[&](const char* lbl,int val){
        TOut(FI_13,lbl,ix,ty,Col{155,155,168});ty+=16;
        char buf[24];snprintf(buf,24,"%d",val);
        TOut(FI_18,buf,ix,ty,Col{255,228,68},true);ty+=24;
    };
    InfoRow("Score",  G.score);
    InfoRow("Level",  G.level);
    InfoRow("Lines",  G.lines);
    InfoRow("Recorde",G.hi[G.diff]);
    ty+=6;

    TOut(FI_13,"Next",ix,ty,Col{155,155,168});ty+=18;
    for(int r=0;r<4;r++)for(int c=0;c<4;c++)
        if(SHP[G.next][0][r][c])DrawCell(c,r,PieceCol(G.next+1,G.palette),ix,ty);
    ty+=4*CELL+12;

    const char* rotV=G.rotCCW?"Anti-hor. <":"Horario  >";
    g_btnRot =DrawHudBtn(ix,ty,INFO_W-4,38,"Rotacao  [click]",rotV,Col{120,180,255});ty+=44;
    const char* grdV=G.showGrid?"Grade: ON":"Grade: OFF";
    g_btnGrid=DrawHudBtn(ix,ty,INFO_W-4,38,"Fundo  [click]",grdV,G.showGrid?Col{100,220,100}:Col{120,120,140});ty+=44;

    // botao paleta com faixa de cores
    {
        Col bg={35,40,55};SetC(bg);FillR(ix,ty,INFO_W-4,50);
        SetC(Lighter(bg,65));LineR(ix,ty+49,ix,ty);LineR(ix,ty,ix+INFO_W-5,ty);
        SetC(Darker(bg,15));LineR(ix+INFO_W-5,ty,ix+INFO_W-5,ty+49);LineR(ix,ty+49,ix+INFO_W-5,ty+49);
        TOut(FI_11,"Paleta  [click]",ix+6,ty+4,Col{160,160,175});
        TOut(FI_15,pal.name,ix+6,ty+18,pal.accent,true);
        DrawColorStrip(ix+6,ty+35,pal.pieces,7,18,11);
        g_btnPal={ix,ty,INFO_W-4,50};ty+=56;
    }

    const char* sndV=G.soundOn?"Som: ON":"Som: OFF";
    g_btnSound=DrawHudBtn(ix,ty,INFO_W-4,38,"Audio  [click]",sndV,G.soundOn?Col{100,220,180}:Col{120,80,80});ty+=44;

    ty+=2;
    const char* hints[]={"Setas: mover","Cima/Z: girar","Espaco: drop","P: pausa  R: menu"};
    for(int i=0;i<4;i++){TOut(FI_11,hints[i],ix,ty,Col{60,60,76});ty+=14;}

    // game over
    if(G.state==GS_OVER){
        int my=BOARD_Y+BOARD_H*CELL/2;
        SetC(Col{0,0,0},225);FillR(BOARD_X,my-52,BOARD_W*CELL,122);
        SetC(dcol);FillR(BOARD_X,my-54,BOARD_W*CELL,4);
        TOut(FI_24,"GAME OVER",BOARD_X+28,my-40,Col{255,55,55},true);
        char sc[40];snprintf(sc,40,"Pontuacao: %d",G.score);
        TOut(FI_18,sc,BOARD_X+20,my+2,Col{255,228,68},true);
        if(G.score>=G.hi[G.diff])TOut(FI_15,"Novo Recorde!",BOARD_X+25,my+26,Col{100,255,100},true);
        TOut(FI_13,"R: reiniciar   Esc: menu",BOARD_X+8,my+46,Col{180,180,180});
    }
    if(g_paused&&G.state==GS_PLAY){
        int my=BOARD_Y+BOARD_H*CELL/2;
        SetC(Col{0,0,0},220);FillR(BOARD_X+28,my-30,BOARD_W*CELL-56,60);
        TOut(FI_24,"PAUSADO",BOARD_X+46,my-14,Col{255,220,0},true);
    }
}

// ============================================================
//  Input
// ============================================================
static bool InR(SDL_Rect r,int x,int y){return x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h;}
static void HandleClick(int x,int y){
    if(G.state==GS_MENU){
        for(int i=0;i<DIFF_COUNT;i++)if(InR(g_menuDiff[i],x,y)){StartGame(i);return;}
        for(int i=0;i<PAL_COUNT;i++) if(InR(g_menuPal[i], x,y)){G.palette=i;return;}
    } else {
        if(InR(g_btnRot,  x,y)){G.rotCCW=!G.rotCCW;return;}
        if(InR(g_btnGrid, x,y)){G.showGrid=!G.showGrid;return;}
        if(InR(g_btnPal,  x,y)){G.palette=(G.palette+1)%PAL_COUNT;return;}
        if(InR(g_btnSound,x,y)){G.soundOn=!G.soundOn;return;}
    }
}
static void HandleKey(SDL_Keycode k){
    if(G.state==GS_MENU){
        if(k>=SDLK_1&&k<=SDLK_5){StartGame((int)(k-SDLK_1));return;}
        if(k==SDLK_p){G.palette=(G.palette+1)%PAL_COUNT;return;}
        return;
    }
    if(k==SDLK_ESCAPE){G.state=GS_MENU;g_paused=false;return;}
    if(k==SDLK_r){StartGame(G.diff);return;}
    if(k==SDLK_p&&G.state==GS_PLAY){
        g_paused=!g_paused;if(!g_paused)g_lastFall=SDL_GetTicks();return;
    }
    if(G.state!=GS_PLAY||g_paused||G.animActive)return;
    switch(k){
    case SDLK_LEFT:  if(!Collide(G.piece,G.rot,G.px-1,G.py))G.px--;break;
    case SDLK_RIGHT: if(!Collide(G.piece,G.rot,G.px+1,G.py))G.px++;break;
    case SDLK_DOWN:
        if(!Collide(G.piece,G.rot,G.px,G.py+1))G.py++;
        else Lock();
        g_lastFall=SDL_GetTicks();break;
    case SDLK_UP:{int nr=G.rotCCW?(G.rot+3)%4:(G.rot+1)%4;if(!Collide(G.piece,nr,G.px,G.py))G.rot=nr;break;}
    case SDLK_z:  {int nr=G.rotCCW?(G.rot+1)%4:(G.rot+3)%4;if(!Collide(G.piece,nr,G.px,G.py))G.rot=nr;break;}
    case SDLK_SPACE:
        while(!Collide(G.piece,G.rot,G.px,G.py+1))G.py++;
        Lock();break;
    }
}

// ============================================================
//  Carregamento de fonte (com fallbacks por distro)
// ============================================================
static TTF_Font* OpenFont(int size){
    static const char* paths[]={
#ifdef _WIN32
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\tahoma.ttf",
        "C:\\Windows\\Fonts\\arial.ttf",
#else
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/noto/NotoSans-Regular.ttf",
#endif
        nullptr
    };
    for(int i=0;paths[i];i++){TTF_Font* f=TTF_OpenFont(paths[i],size);if(f)return f;}
    SDL_Log("Aviso: fonte nao encontrada (tamanho %d)",size);
    return nullptr;
}

// ============================================================
//  main
// ============================================================
int main(int argc,char* argv[]){
    srand((unsigned)time(nullptr));

    // diretorio do executavel (para assets e scores)
#ifdef _WIN32
    {char buf[512]={};GetModuleFileNameA(nullptr,buf,sizeof(buf));
     char* sl=strrchr(buf,'\\');if(sl)*(sl+1)='\0';strncpy(g_dataDir,buf,sizeof(g_dataDir)-1);}
#else
    if(argc>0){strncpy(g_dataDir,argv[0],sizeof(g_dataDir)-1);
               char* sl=strrchr(g_dataDir,'/');if(sl)*(sl+1)='\0';else strcpy(g_dataDir,"./");}
#endif
    (void)argc;

    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)<0){SDL_Log("SDL_Init: %s",SDL_GetError());return 1;}
    if(TTF_Init()<0){SDL_Log("TTF_Init: %s",TTF_GetError());return 1;}
    if(Mix_OpenAudio(44100,MIX_DEFAULT_FORMAT,2,2048)<0)
        SDL_Log("Mix_OpenAudio: %s (continuando sem audio)",Mix_GetError());

    g_win=SDL_CreateWindow("Tetris",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                           WIN_W,WIN_H,SDL_WINDOW_SHOWN);
    if(!g_win){SDL_Log("Window: %s",SDL_GetError());return 1;}
    g_ren=SDL_CreateRenderer(g_win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!g_ren){SDL_Log("Renderer: %s",SDL_GetError());return 1;}
    SDL_SetRenderDrawBlendMode(g_ren,SDL_BLENDMODE_BLEND);

    for(int i=0;i<6;i++) g_fonts[i]=OpenFont(FSIZES[i]);

    {char p[512];
     snprintf(p,sizeof(p),"%sbloco_cai.wav",g_dataDir); g_sndBloco=Mix_LoadWAV(p);
     snprintf(p,sizeof(p),"%smata_linha.wav",g_dataDir); g_sndLinha=Mix_LoadWAV(p);}

    memset(&G,0,sizeof(G));
    G.state=GS_MENU;G.showGrid=true;G.soundOn=true;G.palette=0;
    LoadScores();

    bool running=true;SDL_Event e;
    while(running){
        Uint32 now=SDL_GetTicks();
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT)running=false;
            if(e.type==SDL_KEYDOWN)HandleKey(e.key.keysym.sym);
            if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT)
                HandleClick(e.button.x,e.button.y);
        }
        if(G.state==GS_PLAY&&!g_paused&&!G.animActive)
            if(now-g_lastFall>=(Uint32)FallMs()){
                if(!Collide(G.piece,G.rot,G.px,G.py+1))G.py++;else Lock();
                g_lastFall=now;
            }
        if(G.animActive&&now-g_lastAnim>=(Uint32)ANIM_MS){
            G.animFrame++;if(G.animFrame>=ANIM_TOTAL)FinishClear();
            g_lastAnim=now;
        }
        SDL_RenderClear(g_ren);
        if(G.state==GS_MENU)RenderMenu();else RenderGame();
        SDL_RenderPresent(g_ren);
        SDL_Delay(8);
    }

    for(int i=0;i<6;i++)if(g_fonts[i])TTF_CloseFont(g_fonts[i]);
    if(g_sndBloco)Mix_FreeChunk(g_sndBloco);
    if(g_sndLinha)Mix_FreeChunk(g_sndLinha);
    Mix_CloseAudio();TTF_Quit();
    SDL_DestroyRenderer(g_ren);SDL_DestroyWindow(g_win);SDL_Quit();
    return 0;
}
