#include <windows.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <algorithm>
#include <string>
using namespace std;
const int W=900,H=900;
struct Electron{float x,y,vx,vy;};
struct Nucleon{float x,y,vx,vy;bool isProton;};
vector<Electron> electrons;
vector<Nucleon> nucleons;
vector<DWORD> pixels(W*H,0);
int mode=0,frame=0;
bool exploding=false;
float explodeT=0;
float rf(){return(float)rand()/RAND_MAX;}
float rs(){return rf()*2.0f-1.0f;}
inline DWORD cadd(DWORD ch,float v){return(DWORD)min(255,(int)(ch+v));}
void initElectrons(int n,float minR,float maxR,float flat){
    electrons.resize(n);
    for(auto&e:electrons){
        float a=rf()*6.2832f,a2=(rf()-0.5f)*3.1416f;
        float r=minR+pow(rf(),0.5f)*(maxR-minR);
        float sp=sqrt(25.0f/r)*0.7f;
        e.x=W/2+cos(a)*cos(a2)*r;e.y=H/2+sin(a2)*r*flat;
        e.vx=-sin(a)*sp;e.vy=cos(a)*sp*0.3f;
    }
}
void initNucleons(int n){
    nucleons.resize(n);
    for(int i=0;i<n;i++){
        float a=rf()*6.2832f,r=4.0f+rf()*10.0f;
        nucleons[i]={W/2+cos(a)*r,H/2+sin(a)*r,rs()*0.1f,rs()*0.1f,i%2==0};
    }
}
void setMode(int m){
    mode=m;exploding=false;explodeT=0;
    fill(pixels.begin(),pixels.end(),0);
    electrons.clear();nucleons.clear();
    if(m==0){initElectrons(50000,40,320,0.6f);initNucleons(1);}
    else if(m==1){initElectrons(30000,60,300,0.6f);initNucleons(24);}
    else if(m==2){initElectrons(60000,20,380,0.45f);initNucleons(2);}
    else if(m==3){initElectrons(40000,40,280,0.6f);initNucleons(20);exploding=true;}
}
void drawNucleon(int cx,int cy,bool isP,float sc=1.0f){
    int rad=(int)(14*sc);
    for(int dy=-rad;dy<=rad;dy++)for(int dx=-rad;dx<=rad;dx++){
        float d=sqrt((float)(dx*dx+dy*dy));if(d>rad)continue;
        float g=(1.0f-d/rad);g=g*g*g;
        int px=cx+dx,py=cy+dy;if(px<0||px>=W||py<0||py>=H)continue;
        DWORD&p=pixels[py*W+px];
        DWORD pr=(p>>16)&0xFF,pg=(p>>8)&0xFF,pb=p&0xFF;
        if(isP){pr=cadd(pr,g*255);pg=cadd(pg,g*100);pb=cadd(pb,g*20);}
        else{pr=cadd(pr,g*20);pg=cadd(pg,g*160);pb=cadd(pb,g*255);}
        p=(pr<<16)|(pg<<8)|pb;
    }
}
void drawGlow(float intensity=1.0f){
    for(int dy=-40;dy<=40;dy++)for(int dx=-40;dx<=40;dx++){
        float d=sqrt((float)(dx*dx+dy*dy));if(d>40)continue;
        float g=(1.0f-d/40.0f);g=g*g*g*intensity;
        int px=W/2+dx,py=H/2+dy;if(px<0||px>=W||py<0||py>=H)continue;
        DWORD&p=pixels[py*W+px];
        p=((cadd((p>>16)&0xFF,g*255))<<16)|((cadd((p>>8)&0xFF,g*200))<<8)|(cadd(p&0xFF,g*120));
    }
}
void plotE(int px,int py,float t,float a=0.38f){
    if(px<0||px>=W||py<0||py>=H)return;
    DWORD r,g,b;
    if(t<0.3f){float f=t/0.3f;r=255;g=(DWORD)(200-f*150);b=(DWORD)(150+f*100);}
    else if(t<0.6f){float f=(t-0.3f)/0.3f;r=(DWORD)(255-f*120);g=(DWORD)(50-f*30);b=250;}
    else{float f=(t-0.6f)/0.4f;r=(DWORD)(135-f*80);g=20;b=(DWORD)(250-f*100);}
    DWORD&pixel=pixels[py*W+px];
    pixel=((cadd((pixel>>16)&0xFF,r*a))<<16)|((cadd((pixel>>8)&0xFF,g*a))<<8)|(cadd(pixel&0xFF,b*a));
}
LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
    if(m==WM_KEYDOWN){if(w==49)setMode(0);if(w==50)setMode(1);if(w==51)setMode(2);if(w==52)setMode(3);}
    return DefWindowProc(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPSTR,int){
    srand(time(0));
    WNDCLASS wc={};wc.lpfnWndProc=WndProc;wc.hInstance=hi;wc.lpszClassName="ATOM";
    RegisterClass(&wc);
    HWND hwnd=CreateWindow("ATOM","Atom Simulator  |  1=Cloud  2=Nuclear  3=Nebula  4=EXPLOSION",
        WS_OVERLAPPEDWINDOW,30,30,W,H,0,0,hi,0);
    ShowWindow(hwnd,SW_SHOW);
    setMode(0);
    HDC hdc=GetDC(hwnd);
    BITMAPINFO bmi={};
    bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth=W;bmi.bmiHeader.biHeight=-H;
    bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;
    bmi.bmiHeader.biCompression=BI_RGB;
    MSG msg={};
    while(true){
        while(PeekMessage(&msg,0,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT)goto done;
            TranslateMessage(&msg);DispatchMessage(&msg);
        }
        frame++;
        float fR=0.95f,fG=0.92f,fB=0.96f;
        if(mode==2){fR=0.93f;fG=0.89f;fB=0.97f;}
        for(auto&px:pixels){DWORD r=(px>>16)&0xFF,g=(px>>8)&0xFF,b=px&0xFF;px=((DWORD)(r*fR)<<16)|((DWORD)(g*fG)<<8)|(DWORD)(b*fB);}
        if(!exploding||explodeT<0.3f)drawGlow(exploding?(1.0f-explodeT*3.0f):1.0f);
        if(exploding){
            explodeT+=0.008f;
            for(auto&n:nucleons){
                float dx=n.x-W/2,dy=n.y-H/2,dist=sqrt(dx*dx+dy*dy)+0.1f;
                if(explodeT<0.15f){n.vx-=dx/dist*0.8f;n.vy-=dy/dist*0.8f;}
                else{
                    float pw=6.0f+explodeT*12.0f;
                    n.vx+=dx/dist*pw+rs()*1.5f;n.vy+=dy/dist*pw+rs()*1.5f;
                    if(explodeT<0.25f)for(auto&e:electrons){float ex=e.x-W/2,ey=e.y-H/2,ed=sqrt(ex*ex+ey*ey)+0.1f;e.vx+=ex/ed*3.0f;e.vy+=ey/ed*3.0f;}
                }
                n.vx*=0.96f;n.vy*=0.96f;n.x+=n.vx;n.y+=n.vy;
                if(n.x>=0&&n.x<W&&n.y>=0&&n.y<H)drawNucleon((int)n.x,(int)n.y,n.isProton,min(2.5f,1.0f+explodeT*2.0f));
            }
        } else {
            for(int i=0;i<(int)nucleons.size();i++){
                float fx=0,fy=0;
                for(int j=0;j<(int)nucleons.size();j++){
                    if(i==j)continue;
                    float dx=nucleons[i].x-nucleons[j].x,dy=nucleons[i].y-nucleons[j].y;
                    float dist=sqrt(dx*dx+dy*dy)+0.001f,nx=dx/dist,ny=dy/dist;
                    float snf=(10.0f-dist)*0.12f,hard=(dist<6.0f)?8.0f/(dist*dist):0;
                    float em=(nucleons[i].isProton&&nucleons[j].isProton)?0.3f/(dist*dist):0;
                    fx+=nx*(-snf+hard+em);fy+=ny*(-snf+hard+em);
                }
                float cx=nucleons[i].x-W/2,cy=nucleons[i].y-H/2;
                fx-=cx*0.003f;fy-=cy*0.003f;fx+=rs()*0.05f;fy+=rs()*0.05f;
                nucleons[i].vx=(nucleons[i].vx+fx)*0.85f;nucleons[i].vy=(nucleons[i].vy+fy)*0.85f;
                nucleons[i].x+=nucleons[i].vx;nucleons[i].y+=nucleons[i].vy;
                drawNucleon((int)nucleons[i].x,(int)nucleons[i].y,nucleons[i].isProton);
            }
        }
        for(auto&e:electrons){
            float dx=e.x-W/2,dy=e.y-H/2,dist=sqrt(dx*dx+dy*dy)+0.1f;
            if(exploding&&explodeT>0.15f){e.vx*=1.002f;e.vy*=1.002f;}
            else{float f=25.0f/(dist*dist);e.vx=(e.vx-dx/dist*f)*0.99f;e.vy=(e.vy-dy/dist*f*0.4f)*0.99f;}
            e.x+=e.vx;e.y+=e.vy;
            if(e.x<0)e.x=W;if(e.x>=W)e.x=0;if(e.y<0)e.y=H;if(e.y>=H)e.y=0;
            int px=(int)e.x,py=(int)e.y;
            float t=min(1.0f,dist/280.0f);
            if(mode==2){
                float tt=min(1.0f,dist/350.0f);
                DWORD r=(DWORD)(80+tt*60),g=(DWORD)(10+tt*20),b=(DWORD)(200+tt*55);
                if(px>=0&&px<W&&py>=0&&py<H){DWORD&pixel=pixels[py*W+px];pixel=((cadd((pixel>>16)&0xFF,r*0.4f))<<16)|((cadd((pixel>>8)&0xFF,g*0.4f))<<8)|(cadd(pixel&0xFF,b*0.4f));}
            } else if(exploding&&explodeT>0.15f){
                if(px>=0&&px<W&&py>=0&&py<H){
                    float heat=min(1.0f,explodeT);
                    DWORD r2=255,g2=(DWORD)(180-heat*150),b2=(DWORD)(50-heat*50);
                    DWORD&pixel=pixels[py*W+px];
                    pixel=((cadd((pixel>>16)&0xFF,r2*0.5f))<<16)|((cadd((pixel>>8)&0xFF,g2*0.5f))<<8)|(cadd(pixel&0xFF,b2*0.5f));
                }
            } else plotE(px,py,t,0.38f);
        }
        if(exploding&&explodeT>0.14f&&explodeT<0.22f){
            float flash=(1.0f-abs(explodeT-0.18f)/0.08f);flash=flash*flash*220.0f;
            for(int i=0;i<W*H;i++){DWORD&p=pixels[i];p=((cadd((p>>16)&0xFF,flash))<<16)|((cadd((p>>8)&0xFF,flash*0.6f))<<8)|(cadd(p&0xFF,flash*0.3f));}
        }
        SetDIBitsToDevice(hdc,0,0,W,H,0,0,0,H,pixels.data(),&bmi,DIB_RGB_COLORS);
        Sleep(16);
    }
    done:return 0;
}
