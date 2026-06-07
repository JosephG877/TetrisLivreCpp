// tetris.cpp - Tetris para Windows 10 | Win32 API + GDI
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <algorithm>
using std::min;
using std::max;

// ============================================================
//  Layout
// ============================================================
static const int BOARD_W = 10;
static const int BOARD_H = 20;
static const int CELL    = 28;
static const int BOARD_X = 10;
static const int BOARD_Y = 10;
static const int INFO_X  = BOARD_X + BOARD_W * CELL + 18;  // 308
static const int INFO_W  = 158;
static const int WIN_CW  = INFO_X + INFO_W + 16;            // 482
static const int WIN_CH  = BOARD_Y + BOARD_H * CELL + 30;   // 600

static const UINT TID_FALL = 1;
static const UINT TID_ANIM = 2;

// ============================================================
//  Som
// ============================================================
static char g_exeDir[MAX_PATH] = {};

static void PlayWav(const char* filename) {
    char path[MAX_PATH];
    wsprintfA(path, "%s%s", g_exeDir, filename);
    PlaySoundA(path, NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}

// ============================================================
//  Paletas de cores
// ============================================================
struct Palette {
    const char* name;
    const char* label;      // nome curto p/ botao HUD
    COLORREF    accent;     // cor do nome no menu
    COLORREF    bg;         // fundo geral da janela
    COLORREF    emptyCell;  // celula vazia
    COLORREF    gridLine;   // linha de grade
    COLORREF    flash;      // flash de limpeza de linha
    COLORREF    pieces[7];  // I O T S Z J L
};

static const int PAL_COUNT = 4;
static const Palette PALS[PAL_COUNT] = {
    {   // 0 ── Classico
        "Classico", "Classico",
        RGB(220,220,220),
        RGB(22, 22, 28), RGB(16,16,20), RGB(34,34,44), RGB(255,255,200),
        { RGB(0,210,210), RGB(210,210,0), RGB(170,0,210),
          RGB(0,180,0),   RGB(210,30,30), RGB(30,60,210), RGB(210,130,0) }
    },
    {   // 1 ── Terra  (ambarinos e marrons)
        "Terra", "Terra",
        RGB(215,165,45),
        RGB(18,11,7),  RGB(13,8,4),   RGB(38,24,14),  RGB(255,215,140),
        { RGB(185,90,28),  RGB(215,165,45), RGB(118,48,14),
          RGB(160,115,48), RGB(88,38,10),   RGB(200,112,32), RGB(138,82,28) }
    },
    {   // 2 ── Neon  (eletrico sobre fundo muito escuro)
        "Neon", "Neon",
        RGB(0,240,200),
        RGB(7, 7, 16),  RGB(4,4,11),   RGB(20,20,42),  RGB(255,255,255),
        { RGB(0,240,228),  RGB(238,228,0),  RGB(218,0,255),
          RGB(0,255,78),   RGB(255,18,98),  RGB(0,118,255),  RGB(255,108,0) }
    },
    {   // 3 ── Gelo  (frios, azuis-glaciais)
        "Gelo", "Gelo",
        RGB(160,222,252),
        RGB(9, 13, 24), RGB(6,10,19),  RGB(20,30,50),  RGB(200,242,255),
        { RGB(0,198,220),  RGB(188,228,255), RGB(58,128,212),
          RGB(0,162,200),  RGB(108,182,228), RGB(18,78,180),  RGB(142,212,240) }
    },
};

// acesso rapido: PieceColor(0)=vazio, PieceColor(1-7)=pecas
static COLORREF PCol(int idx, int pal) {
    if (idx <= 0) return PALS[pal].emptyCell;
    return PALS[pal].pieces[idx - 1];
}

// ============================================================
//  Dificuldades
// ============================================================
struct Diff {
    const char* name;
    const char* desc;
    int   startLevel;
    float speedMul;
    int   scoreBonus;
    COLORREF color, textColor;
};
static const int DIFF_COUNT = 5;
static const Diff DIFFS[DIFF_COUNT] = {
    {"FICA FRIO",    "Muito facil",                    1, 2.80f,   0, RGB(80 ,200,230), RGB(20,20,20)  },
    {"AQUECIMENTO",  "Esquentando os motores",         1, 1.70f,  10, RGB(220,210, 60), RGB(20,20,20)  },
    {"TOSTANDO",     "O jogo real comeca aqui",        1, 1.00f,  25, RGB(220,110, 30), RGB(240,240,240)},
    {"FRITANDO",     "Desafiador",                     4, 0.52f,  60, RGB(210, 45, 20), RGB(240,240,240)},
    {"TETRIS!",      "Boa sorte",                      8, 0.16f, 150, RGB(140,  0,  0), RGB(255,200,200)},
};

// ============================================================
//  Formas (7 x 4 rotacoes x 4x4)
// ============================================================
static const int SHP[7][4][4][4] = {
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
//  Animacao
// ============================================================
static const int ANIM_TOTAL = 8;
static const int ANIM_MS    = 50;

// ============================================================
//  Estado global
// ============================================================
enum GameState { GS_MENU, GS_PLAY, GS_OVER };
static bool g_paused = false;

struct Game {
    GameState state;
    int  board[BOARD_H][BOARD_W];
    int  piece, rot, px, py, next;
    int  score, level, lines;
    int  hi[DIFF_COUNT];
    int  diff;
    int  palette;   // 0-3
    bool rotCCW;
    bool showGrid;
    bool soundOn;   // tocar sons
    // animacao
    bool animActive;
    int  animRows[4], animCount, animFrame;
    int  pendingPts, pendingLines;
} G;

// RECTs clicasteis
static RECT g_btnRot   = {};
static RECT g_btnGrid  = {};
static RECT g_btnPal   = {};
static RECT g_btnSound = {};
static RECT g_menuDiff[DIFF_COUNT] = {};
static RECT g_menuPal [PAL_COUNT]  = {};

// ============================================================
//  Pontuacao persistente
// ============================================================
static void SaveScores() {
    char path[MAX_PATH];
    wsprintfA(path, "%stetris_scores.txt", g_exeDir);
    FILE* f = fopen(path, "w"); if (!f) return;
    for (int i = 0; i < DIFF_COUNT; i++) fprintf(f, "%d\n", G.hi[i]);
    fclose(f);
}
static void LoadScores() {
    char path[MAX_PATH];
    wsprintfA(path, "%stetris_scores.txt", g_exeDir);
    FILE* f = fopen(path, "r"); if (!f) return;
    for (int i = 0; i < DIFF_COUNT; i++) fscanf(f, "%d", &G.hi[i]);
    fclose(f);
}

// ============================================================
//  Logica
// ============================================================
static int FallMs() {
    static const int T[] = {800,720,630,550,470,380,300,220,130,100,80};
    int i = G.level - 1;
    if (i < 0) i = 0; if (i > 10) i = 10;
    return max(30, (int)(T[i] * DIFFS[G.diff].speedMul));
}
static void SpawnPiece() {
    G.piece=G.next; G.next=rand()%7; G.rot=0; G.px=3; G.py=0;
}
static void StartGame(HWND hwnd, int diff) {
    int  hi[DIFF_COUNT]; memcpy(hi,G.hi,sizeof(hi));
    bool rccw=G.rotCCW; bool sg=G.showGrid; int pal=G.palette; bool snd=G.soundOn;
    memset(&G,0,sizeof(G));
    memcpy(G.hi,hi,sizeof(hi));
    G.rotCCW=rccw; G.showGrid=sg; G.palette=pal; G.soundOn=snd;
    G.diff=diff; G.state=GS_PLAY;
    G.level=DIFFS[diff].startLevel;
    G.next=rand()%7; SpawnPiece();
    KillTimer(hwnd,TID_FALL);
    SetTimer(hwnd,TID_FALL,FallMs(),NULL);
}
static bool Collide(int p,int r,int x,int y) {
    for (int row=0;row<4;row++) for (int col=0;col<4;col++)
        if (SHP[p][r][row][col]) {
            int nx=x+col,ny=y+row;
            if (nx<0||nx>=BOARD_W||ny>=BOARD_H) return true;
            if (ny>=0&&G.board[ny][nx])          return true;
        }
    return false;
}
static void FinishClear(HWND hwnd) {
    for (int i=G.animCount-1;i>=0;i--) {
        int r=G.animRows[i];
        for (int rr=r;rr>0;rr--) memcpy(G.board[rr],G.board[rr-1],BOARD_W*sizeof(int));
        memset(G.board[0],0,BOARD_W*sizeof(int));
    }
    G.lines+=G.pendingLines;
    G.score+=G.pendingPts*(100+DIFFS[G.diff].scoreBonus)/100;
    G.level=DIFFS[G.diff].startLevel+G.lines/10;
    if (G.score>G.hi[G.diff]) { G.hi[G.diff]=G.score; SaveScores(); }
    G.animActive=false; G.animCount=0; G.pendingPts=0; G.pendingLines=0;
    SpawnPiece();
    if (Collide(G.piece,G.rot,G.px,G.py)) G.state=GS_OVER;
    else { KillTimer(hwnd,TID_FALL); SetTimer(hwnd,TID_FALL,FallMs(),NULL); }
}
static void Lock(HWND hwnd) {
    for (int r=0;r<4;r++) for (int c=0;c<4;c++)
        if (SHP[G.piece][G.rot][r][c]) {
            int nx=G.px+c,ny=G.py+r;
            if (ny>=0) G.board[ny][nx]=G.piece+1;
        }
    static const int PTS[]={0,100,300,500,800};
    G.animCount=0;
    for (int r=BOARD_H-1;r>=0;r--) {
        bool full=true;
        for (int c=0;c<BOARD_W;c++) if (!G.board[r][c]){full=false;break;}
        if (full&&G.animCount<4) G.animRows[G.animCount++]=r;
    }
    if (G.animCount>0) {
        G.pendingLines=G.animCount; G.pendingPts=PTS[G.animCount]*G.level;
        G.animActive=true; G.animFrame=0;
        if (G.soundOn) PlayWav("mata_linha.wav");
        KillTimer(hwnd,TID_FALL); SetTimer(hwnd,TID_ANIM,ANIM_MS,NULL);
    } else {
        if (G.soundOn) PlayWav("bloco_cai.wav");
        SpawnPiece();
        if (Collide(G.piece,G.rot,G.px,G.py)) G.state=GS_OVER;
    }
}

// ============================================================
//  Primitivos de desenho
// ============================================================
static void DrawCell(HDC dc,int col,int row,COLORREF c,int ox,int oy) {
    int x=ox+col*CELL,y=oy+row*CELL;
    RECT rc={x,y,x+CELL-1,y+CELL-1};
    HBRUSH br=CreateSolidBrush(c); FillRect(dc,&rc,br); DeleteObject(br);
    int rv=GetRValue(c),gv=GetGValue(c),bv=GetBValue(c);
    HPEN lp=CreatePen(PS_SOLID,1,RGB(min(255,rv+90),min(255,gv+90),min(255,bv+90)));
    HPEN dp=CreatePen(PS_SOLID,1,RGB(max(0,rv-70), max(0,gv-70), max(0,bv-70)));
    HPEN op=(HPEN)SelectObject(dc,lp);
    MoveToEx(dc,x,y+CELL-2,NULL); LineTo(dc,x,y); LineTo(dc,x+CELL-2,y);
    SelectObject(dc,dp);
    MoveToEx(dc,x+CELL-1,y,NULL); LineTo(dc,x+CELL-1,y+CELL-1); LineTo(dc,x,y+CELL-1);
    SelectObject(dc,op); DeleteObject(lp); DeleteObject(dp);
}

static void TOut(HDC dc,int x,int y,const char* s,COLORREF c,int sz,bool bold=false) {
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,c);
    HFONT f=CreateFontA(sz,0,0,0,bold?FW_BOLD:FW_NORMAL,0,0,0,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,"Segoe UI");
    HFONT of=(HFONT)SelectObject(dc,f);
    TextOutA(dc,x,y,s,(int)strlen(s));
    SelectObject(dc,of); DeleteObject(f);
}

// Botao HUD (pequeno, 2 linhas de texto)
static RECT DrawHudBtn(HDC dc,int x,int y,int w,int h,
                       const char* topLabel,const char* val,COLORREF valC) {
    RECT rc={x,y,x+w,y+h};
    HBRUSH fb=CreateSolidBrush(RGB(35,40,55)); FillRect(dc,&rc,fb); DeleteObject(fb);
    int rv=35,gv=40,bv=55;
    HPEN lp=CreatePen(PS_SOLID,1,RGB(rv+65,gv+65,bv+75));
    HPEN dp=CreatePen(PS_SOLID,1,RGB(rv-15,gv-15,bv-15));
    HPEN op=(HPEN)SelectObject(dc,lp);
    MoveToEx(dc,x,y+h-1,NULL);LineTo(dc,x,y);LineTo(dc,x+w-1,y);
    SelectObject(dc,dp); LineTo(dc,x+w-1,y+h-1);LineTo(dc,x,y+h-1);
    SelectObject(dc,op); DeleteObject(lp); DeleteObject(dp);
    TOut(dc,x+6,y+4,topLabel,RGB(160,160,175),11,false);
    TOut(dc,x+6,y+19,val,valC,14,true);
    return rc;
}

// Faixa de 7 mini-quadrados de cores (preview de paleta)
static void DrawColorStrip(HDC dc,int x,int y,const COLORREF* cols,int n,int sw,int sh) {
    for (int i=0;i<n;i++){
        RECT r={x+i*sw,y,x+(i+1)*sw-1,y+sh};
        HBRUSH b=CreateSolidBrush(cols[i]); FillRect(dc,&r,b); DeleteObject(b);
        // mini-bevel
        int rv=GetRValue(cols[i]),gv=GetGValue(cols[i]),bv=GetBValue(cols[i]);
        HPEN lpen=CreatePen(PS_SOLID,1,RGB(min(255,rv+60),min(255,gv+60),min(255,bv+60)));
        HPEN op=(HPEN)SelectObject(dc,lpen);
        MoveToEx(dc,r.left,r.bottom-1,NULL);LineTo(dc,r.left,r.top);LineTo(dc,r.right,r.top);
        DeleteObject(SelectObject(dc,CreatePen(PS_SOLID,1,RGB(max(0,rv-50),max(0,gv-50),max(0,bv-50)))));
        LineTo(dc,r.right,r.bottom-1);LineTo(dc,r.left,r.bottom-1);
        SelectObject(dc,op);
    }
}

// ============================================================
//  MENU
// ============================================================
static void RenderMenu(HDC dc,HWND hwnd) {
    RECT cr; GetClientRect(hwnd,&cr);
    HBRUSH bgb=CreateSolidBrush(RGB(12,12,18)); FillRect(dc,&cr,bgb); DeleteObject(bgb);

    // ---- coluna esquerda: dificuldades ----
    // botoes cabem na largura do tabuleiro: x=10, w=280
    int bw=278, bh=54, bx=BOARD_X, by=90;

    // titulo sobre coluna esquerda
    TOut(dc,bx,22,"TETRIS",RGB(255,255,255),42,true);
    TOut(dc,bx,70,"Dificuldade:",RGB(130,130,150),13,false);

    for (int i=0;i<DIFF_COUNT;i++) {
        const Diff& d=DIFFS[i];
        int rv=GetRValue(d.color),gv=GetGValue(d.color),bv2=GetBValue(d.color);

        // gradiente simulado
        RECT tr={bx,by,bx+bw,by+bh/2}, br2={bx,by+bh/2,bx+bw,by+bh};
        HBRUSH tb=CreateSolidBrush(RGB(min(255,rv+28),min(255,gv+28),min(255,bv2+28)));
        HBRUSH bb=CreateSolidBrush(d.color);
        FillRect(dc,&tr,tb); FillRect(dc,&br2,bb); DeleteObject(tb); DeleteObject(bb);
        RECT brc={bx,by,bx+bw,by+bh};
        HBRUSH brb=CreateSolidBrush(RGB(min(255,rv+65),min(255,gv+65),min(255,bv2+65)));
        FrameRect(dc,&brc,brb); DeleteObject(brb);

        char num[3]; wsprintfA(num,"%d",i+1);
        TOut(dc,bx+10,by+15,num,d.textColor,22,true);
        TOut(dc,bx+40,by+7, d.name,d.textColor,17,true);
        TOut(dc,bx+40,by+30,d.desc,RGB(
            min(255,GetRValue(d.textColor)-20),
            min(255,GetGValue(d.textColor)-20),
            min(255,GetBValue(d.textColor)-20)),11,false);
        if (d.startLevel>1) {
            char lvl[22]; wsprintfA(lvl,"Nivel ini: %d",d.startLevel);
            TOut(dc,bx+bw-102,by+7,lvl,d.textColor,10,false);
        }
        if (d.scoreBonus>0) {
            char bon[18]; wsprintfA(bon,"+%d%% pts",d.scoreBonus);
            TOut(dc,bx+bw-72,by+30,bon,d.textColor,10,true);
        }
        g_menuDiff[i]={bx,by,bx+bw,by+bh};
        by+=bh+7;
    }
    TOut(dc,bx,by+8,"Clique ou tecle  1 - 5",RGB(70,70,90),12,false);

    // ---- coluna direita: paleta + recordes ----
    int rx=INFO_X, rw=INFO_W, ry=22;

    TOut(dc,rx,ry,"Paleta de Cores:",RGB(130,130,150),13,false); ry+=20;

    for (int i=0;i<PAL_COUNT;i++) {
        const Palette& p=PALS[i];
        bool sel=(i==G.palette);

        // fundo do botao
        COLORREF btnbg = sel ? RGB(45,50,68) : RGB(28,28,38);
        RECT prc={rx,ry,rx+rw-2,ry+46};
        HBRUSH pb=CreateSolidBrush(btnbg); FillRect(dc,&prc,pb); DeleteObject(pb);

        // borda: mais brilhante se selecionado
        COLORREF brdC = sel ? p.accent : RGB(55,55,70);
        HBRUSH brdb=CreateSolidBrush(brdC); FrameRect(dc,&prc,brdb); DeleteObject(brdb);

        // marcador de selecionado
        if (sel) {
            RECT dot={rx+2,ry+2,rx+6,ry+44};
            HBRUSH db=CreateSolidBrush(p.accent); FillRect(dc,&dot,db); DeleteObject(db);
        }

        // nome da paleta
        TOut(dc,rx+10,ry+5,p.name,sel?p.accent:RGB(160,160,180),14,sel);

        // faixa de cores (7 mini-quadrados)
        DrawColorStrip(dc,rx+10,ry+26,p.pieces,7,19,14);

        g_menuPal[i]={rx,ry,rx+rw-2,ry+46};
        ry+=52;
    }

    // recordes
    ry+=8;
    TOut(dc,rx,ry,"Recordes:",RGB(130,130,150),12,false); ry+=16;
    for (int i=0;i<DIFF_COUNT;i++) {
        TOut(dc,rx,ry,DIFFS[i].name,DIFFS[i].color,10,true); ry+=13;
        char hbuf[20]; wsprintfA(hbuf,"%d",G.hi[i]);
        TOut(dc,rx,ry,hbuf,RGB(255,228,68),13,true); ry+=18;
    }
}

// ============================================================
//  JOGO
// ============================================================
static void RenderGame(HDC dc,HWND hwnd) {
    const Palette& pal=PALS[G.palette];
    RECT cr; GetClientRect(hwnd,&cr);
    HBRUSH bgb=CreateSolidBrush(pal.bg); FillRect(dc,&cr,bgb); DeleteObject(bgb);

    COLORREF dcol=DIFFS[G.diff].color;
    RECT br2={BOARD_X-2,BOARD_Y-2,BOARD_X+BOARD_W*CELL+2,BOARD_Y+BOARD_H*CELL+2};
    HBRUSH bbrush=CreateSolidBrush(dcol); FrameRect(dc,&br2,bbrush); DeleteObject(bbrush);

    bool flashOn=G.animActive&&(G.animFrame%2==0);
    bool isAnim[BOARD_H]={};
    if (G.animActive) for (int i=0;i<G.animCount;i++) isAnim[G.animRows[i]]=true;

    for (int r=0;r<BOARD_H;r++) {
        for (int c=0;c<BOARD_W;c++) {
            int v=G.board[r][c];
            if (isAnim[r]) {
                COLORREF fc=flashOn ? pal.flash : RGB(
                    max(0,GetRValue(dcol)-80),
                    max(0,GetGValue(dcol)-80),
                    max(0,GetBValue(dcol)-80));
                DrawCell(dc,c,r,fc,BOARD_X,BOARD_Y);
            } else if (v) {
                DrawCell(dc,c,r,PCol(v,G.palette),BOARD_X,BOARD_Y);
            } else {
                RECT cell={BOARD_X+c*CELL,BOARD_Y+r*CELL,
                           BOARD_X+(c+1)*CELL,BOARD_Y+(r+1)*CELL};
                HBRUSH eb=CreateSolidBrush(pal.emptyCell);
                FillRect(dc,&cell,eb); DeleteObject(eb);
                if (G.showGrid) {
                    HPEN gp=CreatePen(PS_SOLID,1,pal.gridLine);
                    HPEN op=(HPEN)SelectObject(dc,gp);
                    MoveToEx(dc,cell.right-1,cell.top,NULL);
                    LineTo(dc,cell.right-1,cell.bottom-1);
                    LineTo(dc,cell.left,cell.bottom-1);
                    SelectObject(dc,op); DeleteObject(gp);
                }
            }
        }
    }

    if (G.state==GS_PLAY&&!G.animActive) {
        COLORREF pc=PCol(G.piece+1,G.palette);
        for (int r=0;r<4;r++) for (int c=0;c<4;c++)
            if (SHP[G.piece][G.rot][r][c]) {
                int ny=G.py+r;
                if (ny>=0) DrawCell(dc,G.px+c,ny,pc,BOARD_X,BOARD_Y);
            }
    }

    // ---- HUD lateral ----
    int ty=BOARD_Y, ix=INFO_X;

    // badge dificuldade
    {
        RECT dr={ix,ty,ix+INFO_W-4,ty+22};
        HBRUSH db=CreateSolidBrush(RGB(max(0,GetRValue(dcol)-80),
            max(0,GetGValue(dcol)-80),max(0,GetBValue(dcol)-80)));
        FillRect(dc,&dr,db); DeleteObject(db);
        TOut(dc,ix+5,ty+3,DIFFS[G.diff].name,dcol,13,true);
        ty+=26;
    }

    auto InfoRow=[&](const char* lbl,int val){
        TOut(dc,ix,ty,lbl,RGB(155,155,168),13,false); ty+=16;
        char buf[24]; wsprintfA(buf,"%d",val);
        TOut(dc,ix,ty,buf,RGB(255,228,68),17,true); ty+=24;
    };
    InfoRow("Score",   G.score);
    InfoRow("Level",   G.level);
    InfoRow("Lines",   G.lines);
    InfoRow("Recorde", G.hi[G.diff]);
    ty+=6;

    // proxima peca
    TOut(dc,ix,ty,"Next",RGB(155,155,168),13,false); ty+=18;
    for (int r=0;r<4;r++) for (int c=0;c<4;c++)
        if (SHP[G.next][0][r][c])
            DrawCell(dc,c,r,PCol(G.next+1,G.palette),ix,ty);
    ty+=4*CELL+12;

    // botoes HUD
    const char* rotVal=G.rotCCW?"Anti-hor. \xab":"Horario  \xbb";
    g_btnRot=DrawHudBtn(dc,ix,ty,INFO_W-4,38,"Rotacao  [click]",rotVal,RGB(120,180,255));
    ty+=44;

    const char* gridVal=G.showGrid?"Grade: ON":"Grade: OFF";
    g_btnGrid=DrawHudBtn(dc,ix,ty,INFO_W-4,38,"Fundo  [click]",gridVal,
        G.showGrid?RGB(100,220,100):RGB(120,120,140));
    ty+=44;

    // botao paleta: mostra nome + faixa de mini-cores
    {
        RECT prc={ix,ty,ix+INFO_W-4,ty+48};
        HBRUSH pb=CreateSolidBrush(RGB(35,40,55)); FillRect(dc,&prc,pb); DeleteObject(pb);
        HPEN lpen=CreatePen(PS_SOLID,1,RGB(100,105,125));
        HPEN dp2 =CreatePen(PS_SOLID,1,RGB(20,22,30));
        HPEN op=(HPEN)SelectObject(dc,lpen);
        MoveToEx(dc,ix,ty+47,NULL);LineTo(dc,ix,ty);LineTo(dc,ix+INFO_W-5,ty);
        SelectObject(dc,dp2); LineTo(dc,ix+INFO_W-5,ty+47);LineTo(dc,ix,ty+47);
        SelectObject(dc,op); DeleteObject(lpen); DeleteObject(dp2);

        TOut(dc,ix+6,ty+4,"Paleta  [click]",RGB(160,160,175),11,false);
        TOut(dc,ix+6,ty+18,pal.name,pal.accent,14,true);
        DrawColorStrip(dc,ix+6,ty+33,pal.pieces,7,18,11);
        g_btnPal=prc;
        ty+=54;
    }

    // botao som
    {
        const char* sndVal = G.soundOn ? "Som: ON  \x0e" : "Som: OFF  \x0f";
        COLORREF sndC = G.soundOn ? RGB(100,220,180) : RGB(120,80,80);
        g_btnSound = DrawHudBtn(dc,ix,ty,INFO_W-4,38,"Audio  [click]",sndVal,sndC);
        ty+=44;
    }

    // dicas de teclado
    ty+=2;
    const char* hints[]={"Setas: mover","Cima/Z: girar","Espaco: drop","P: pausa   R: menu"};
    for (int i=0;i<4;i++){ TOut(dc,ix,ty,hints[i],RGB(60,60,76),11,false); ty+=14; }

    // ---- GAME OVER ----
    if (G.state==GS_OVER) {
        int my=BOARD_Y+BOARD_H*CELL/2;
        RECT ov={BOARD_X,my-52,BOARD_X+BOARD_W*CELL,my+65};
        HBRUSH ob=CreateSolidBrush(RGB(0,0,0)); FillRect(dc,&ov,ob); DeleteObject(ob);
        RECT dl={BOARD_X,my-54,BOARD_X+BOARD_W*CELL,my-50};
        HBRUSH dlb=CreateSolidBrush(dcol); FillRect(dc,&dl,dlb); DeleteObject(dlb);
        TOut(dc,BOARD_X+28,my-40,"GAME OVER",RGB(255,55,55),24,true);
        char sc[40]; wsprintfA(sc,"Pontuacao: %d",G.score);
        TOut(dc,BOARD_X+20,my+2,sc,RGB(255,228,68),15,true);
        if (G.score>=G.hi[G.diff])
            TOut(dc,BOARD_X+25,my+24,"Novo Recorde!",RGB(100,255,100),14,true);
        TOut(dc,BOARD_X+8,my+44,"R: reiniciar    Esc: menu",RGB(180,180,180),13,false);
    }
}

static void RenderPause(HDC dc) {
    if (!g_paused) return;
    int my=BOARD_Y+BOARD_H*CELL/2;
    RECT pr={BOARD_X+28,my-30,BOARD_X+BOARD_W*CELL-28,my+30};
    HBRUSH pb=CreateSolidBrush(RGB(0,0,0)); FillRect(dc,&pr,pb); DeleteObject(pb);
    TOut(dc,BOARD_X+46,my-14,"PAUSADO",RGB(255,220,0),22,true);
}

// ============================================================
//  WndProc
// ============================================================
static LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_TIMER:
        if (wp==TID_ANIM) {
            if (++G.animFrame>=ANIM_TOTAL) { KillTimer(hwnd,TID_ANIM); FinishClear(hwnd); }
            InvalidateRect(hwnd,NULL,FALSE);
        } else if (wp==TID_FALL&&G.state==GS_PLAY&&!g_paused&&!G.animActive) {
            if (!Collide(G.piece,G.rot,G.px,G.py+1)) G.py++;
            else Lock(hwnd);
            KillTimer(hwnd,TID_FALL);
            if (!G.animActive&&G.state==GS_PLAY) SetTimer(hwnd,TID_FALL,FallMs(),NULL);
            InvalidateRect(hwnd,NULL,FALSE);
        }
        break;

    case WM_LBUTTONDOWN: {
        POINT pt={LOWORD(lp),HIWORD(lp)};
        if (G.state==GS_MENU) {
            for (int i=0;i<DIFF_COUNT;i++)
                if (PtInRect(&g_menuDiff[i],pt)) { StartGame(hwnd,i); InvalidateRect(hwnd,NULL,FALSE); }
            for (int i=0;i<PAL_COUNT;i++)
                if (PtInRect(&g_menuPal[i],pt)) { G.palette=i; InvalidateRect(hwnd,NULL,FALSE); }
        } else {
            if (PtInRect(&g_btnRot,  pt)) { G.rotCCW=!G.rotCCW;   InvalidateRect(hwnd,NULL,FALSE); }
            if (PtInRect(&g_btnGrid, pt)) { G.showGrid=!G.showGrid; InvalidateRect(hwnd,NULL,FALSE); }
            if (PtInRect(&g_btnPal,  pt)) { G.palette=(G.palette+1)%PAL_COUNT; InvalidateRect(hwnd,NULL,FALSE); }
            if (PtInRect(&g_btnSound,pt)) { G.soundOn=!G.soundOn;  InvalidateRect(hwnd,NULL,FALSE); }
        }
        break;
    }

    case WM_KEYDOWN:
        if (G.state==GS_MENU) {
            if (wp>='1'&&wp<='5') { StartGame(hwnd,(int)(wp-'1')); InvalidateRect(hwnd,NULL,FALSE); }
            // P para ciclar paleta no menu
            if (wp=='P') { G.palette=(G.palette+1)%PAL_COUNT; InvalidateRect(hwnd,NULL,FALSE); }
            break;
        }
        if (wp==VK_ESCAPE) {
            KillTimer(hwnd,TID_FALL); KillTimer(hwnd,TID_ANIM);
            g_paused=false; G.state=GS_MENU; InvalidateRect(hwnd,NULL,FALSE); break;
        }
        if (wp=='R') {
            KillTimer(hwnd,TID_FALL); KillTimer(hwnd,TID_ANIM);
            g_paused=false; StartGame(hwnd,G.diff); InvalidateRect(hwnd,NULL,FALSE); break;
        }
        if (wp=='P'&&G.state==GS_PLAY) {
            g_paused=!g_paused;
            if (!g_paused&&!G.animActive) { KillTimer(hwnd,TID_FALL); SetTimer(hwnd,TID_FALL,FallMs(),NULL); }
            InvalidateRect(hwnd,NULL,FALSE); break;
        }
        if (G.state!=GS_PLAY||g_paused||G.animActive) break;
        switch(wp) {
        case VK_LEFT:  if (!Collide(G.piece,G.rot,G.px-1,G.py)) G.px--; break;
        case VK_RIGHT: if (!Collide(G.piece,G.rot,G.px+1,G.py)) G.px++; break;
        case VK_DOWN:
            if (!Collide(G.piece,G.rot,G.px,G.py+1)) G.py++;
            else { Lock(hwnd); KillTimer(hwnd,TID_FALL);
                   if (!G.animActive&&G.state==GS_PLAY) SetTimer(hwnd,TID_FALL,FallMs(),NULL); }
            break;
        case VK_UP: { int nr=G.rotCCW?(G.rot+3)%4:(G.rot+1)%4;
                      if (!Collide(G.piece,nr,G.px,G.py)) G.rot=nr; break; }
        case 'Z':   { int nr=G.rotCCW?(G.rot+1)%4:(G.rot+3)%4;
                      if (!Collide(G.piece,nr,G.px,G.py)) G.rot=nr; break; }
        case VK_SPACE:
            while (!Collide(G.piece,G.rot,G.px,G.py+1)) G.py++;
            Lock(hwnd); KillTimer(hwnd,TID_FALL);
            if (!G.animActive&&G.state==GS_PLAY) SetTimer(hwnd,TID_FALL,FallMs(),NULL);
            break;
        }
        InvalidateRect(hwnd,NULL,FALSE);
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc=BeginPaint(hwnd,&ps);
        RECT rc; GetClientRect(hwnd,&rc);
        HDC mdc=CreateCompatibleDC(hdc);
        HBITMAP bm=CreateCompatibleBitmap(hdc,rc.right,rc.bottom);
        HBITMAP obm=(HBITMAP)SelectObject(mdc,bm);
        if (G.state==GS_MENU) RenderMenu(mdc,hwnd);
        else { RenderGame(mdc,hwnd); RenderPause(mdc); }
        BitBlt(hdc,0,0,rc.right,rc.bottom,mdc,0,0,SRCCOPY);
        SelectObject(mdc,obm); DeleteObject(bm); DeleteDC(mdc);
        EndPaint(hwnd,&ps);
        break;
    }
    case WM_DESTROY: PostQuitMessage(0); break;
    }
    return DefWindowProc(hwnd,msg,wp,lp);
}

// ============================================================
//  WinMain
// ============================================================
int WINAPI WinMain(HINSTANCE hInst,HINSTANCE,LPSTR,int nShow) {
    srand((unsigned)time(NULL));

    // descobre o diretorio do exe para localizar os .wav
    GetModuleFileNameA(NULL, g_exeDir, MAX_PATH);
    char* lastSlash = strrchr(g_exeDir, '\\');
    if (lastSlash) *(lastSlash + 1) = '\0';

    memset(&G,0,sizeof(G));
    G.state=GS_MENU; G.showGrid=true; G.palette=0; G.soundOn=true;
    LoadScores();

    WNDCLASSA wc={};
    wc.lpfnWndProc=WndProc; wc.hInstance=hInst;
    wc.lpszClassName="TetrisW";
    wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hIcon=LoadIcon(NULL,IDI_APPLICATION);
    RegisterClassA(&wc);

    RECT wr={0,0,WIN_CW,WIN_CH};
    AdjustWindowRect(&wr,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE);
    HWND hwnd=CreateWindowA("TetrisW","Tetris",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
        CW_USEDEFAULT,CW_USEDEFAULT,
        wr.right-wr.left,wr.bottom-wr.top,NULL,NULL,hInst,NULL);
    ShowWindow(hwnd,nShow); UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg,NULL,0,0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return (int)msg.wParam;
}
