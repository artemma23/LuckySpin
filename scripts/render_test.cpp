#include "../src/WheelOfFortune.cpp"
#include <cstdio>
static std::vector<uint32_t> W_,O_,C_,L_;
static void sample(const std::vector<uint32_t>& t,int N,float u,float v,float*o){ int x=std::min(N-1,std::max(0,(int)(u*N))), y=std::min(N-1,std::max(0,(int)(v*N)));
  uint32_t p=t[(size_t)y*N+x]; o[0]=((p>>16)&255)/255.f;o[1]=((p>>8)&255)/255.f;o[2]=(p&255)/255.f;o[3]=(p>>24)/255.f;}
static std::vector<uint32_t> ATL;
static void frame(WheelOfFortune& w,const char* fn,double now,bool rndIgnored,float bg=0){
  bool rnd=w.tRandom();
  if(ATL.empty()) buildEmojiAtlas(ATL);
  int Wd=960,Ht=540; std::vector<unsigned char> img(Wd*Ht*3);
  if(rnd) w.testCard(C_); else w.testWheel(W_,O_); w.testList(L_); float la=w.tListAlpha(now);
  float SA[32],SB[32],SC[32]; int sn=w.tSprites(now,SA,SB,SC);
  float m=std::min(Wd,Ht); float ax=Wd/m, ay=Ht/m; float angle=w.tAngle(); float cs=w.tCardSize(); float pulse=w.tPulse(now);
  float ra[3],rb[3]; w.tRays(ra,rb); float time=(float)now;
  auto spr=[&](float px_,float py_,float*r,int layer,float fade){ for(int i=0;i<sn;i++){ if((int)SB[i*4+3]!=layer) continue;
     float dx=(px_-SA[i*4])/SA[i*4+2], dy=(py_-SA[i*4+1])/SA[i*4+2]; float ca=cosf(SC[i*4]), sa=sinf(SC[i*4]);
     float lx=ca*dx+sa*dy+.5f, ly=-sa*dx+ca*dy+.5f; if(lx<0||ly<0||lx>1||ly>1) continue; if(SB[i*4+2]>.5f) lx=1-lx;
     float u=SB[i*4]+std::clamp(lx,.004f,.996f)*SC[i*4+2], v=SB[i*4+1]+std::clamp(ly,.004f,.996f)*SC[i*4+3];
     int X=std::min(ATLAS_W-1,(int)(u*ATLAS_W)),Y=std::min(ATLAS_H-1,(int)(v*ATLAS_H)); uint32_t p=ATL[(size_t)Y*ATLAS_W+X];
     float c[4]={((p>>16)&255)/255.f,((p>>8)&255)/255.f,(p&255)/255.f,(p>>24)/255.f};
     float band=1-std::clamp((fabsf(lx+ly*.6f-SC[i*4+1])-0.f)/.09f,0.f,1.f); for(int k=0;k<3;k++) c[k]+=band*.55f*c[3];
     float al=SA[i*4+3]*fade; for(int k=0;k<4;k++) c[k]*=al; for(int k=0;k<4;k++) r[k]=std::min(1.f,c[k]+r[k]*(1-c[3])); } };
  for(int j=0;j<Ht;j++)for(int i=0;i<Wd;i++){
    float uvx=(i+.5f)/Wd, uvy=1.f-(j+.5f)/Ht; float px_=(uvx-.5f)*ax/1.8f, py_=((1-uvy)-.5f)*ay/1.8f; float r[4]={0,0,0,0};
    if(!rnd){ float c=cos(angle),s=sin(angle); float qx=c*px_+s*py_+.5f, qy=-s*px_+c*py_+.5f; float wv[4]={0},ov[4]={0};
      if(qx>=0&&qy>=0&&qx<=1&&qy<=1) sample(W_,TEX,qx,qy,wv); if(px_+.5f>=0&&py_+.5f>=0&&px_+.5f<=1&&py_+.5f<=1) sample(O_,TEX,px_+.5f,py_+.5f,ov);
      for(int k=0;k<4;k++) r[k]=ov[k]+wv[k]*(1-ov[3]);
    } else { float cx=px_/cs, cy=py_/cs; float rr=.07f; float dx=fabs(cx)-(.5f-rr), dy=fabs(cy)-(.5f-rr);
      float sd=sqrtf(std::max(dx,0.f)*std::max(dx,0.f)+std::max(dy,0.f)*std::max(dy,0.f))+std::min(std::max(dx,dy),0.f)-rr;
      float aa=1.f/(cs*1.8f*m); float inside=std::clamp(.5f-sd/aa,0.f,1.f);
      if(inside>0){ float a=atan2(cy,cx)+time*.12f; float v=sin(a*14.f); float t=v>0?1:0; float col[3]; float l=1+.12f*(1-std::clamp(sqrtf(cx*cx+cy*cy)*1.6f,0.f,1.f));
        for(int k=0;k<3;k++) col[k]=(ra[k]*(1-t)+rb[k]*t)*l*inside;
        float qx=cx/(1+pulse)+.5f, qy=cy/(1+pulse)+.5f; float o[4]={0};
        if(qx>=0&&qy>=0&&qx<=1&&qy<=1) sample(C_,CARD,qx,qy,o);
        for(int k=0;k<3;k++) r[k]=o[k]*inside+col[k]*(1-o[3]*inside); r[3]=inside; } }
    spr(px_,py_,r,0,1.f);
    for(int k=0;k<4;k++) r[k]*=1-la;
    if(la>0){ float lx=px_/cs+.5f, ly=py_/cs+.5f; if(lx>=0&&ly>=0&&lx<=1&&ly<=1){ float l[4]; sample(L_,CARD,lx,ly,l); for(int k=0;k<4;k++){l[k]*=la;} for(int k=0;k<4;k++) r[k]=l[k]+r[k]*(1-l[3]);} spr(px_,py_,r,1,la);}
    r[3]+=bg*(1-r[3]); float B[3]={0.16f,0.16f,0.19f};
    for(int k=0;k<3;k++) img[(j*Wd+i)*3+k]=(unsigned char)std::min(255.f,(r[k]+B[k]*(1-r[3]))*255.f);
  }
  FILE*f=fopen(fn,"wb");fprintf(f,"P6 %d %d 255\n",Wd,Ht);fwrite(img.data(),1,img.size(),f);fclose(f);
}
static void run(WheelOfFortune& w,double& t,double until){ while(t<until){ t+=0.02; w.testStep(t);} }
int main(){
  WheelOfFortune w; double t=100;
  w.SetTextParameter(P_TXTPATH,"testdata/list.txt"); w.SetTextParameter(P_PHOTOS,"testdata/photos/Олена.jpg");
  w.testStep(t);
  w.SetFloatParameter(P_RANDOMIZE,1); w.testStep(t); frame(w,"e_rnd_shuffle.ppm",t+0.5,true); run(w,t,t+1.0); frame(w,"e_rnd_shuffle.ppm",t,true);
  run(w,t,t+6.6); frame(w,"e_rnd_result.ppm",t,true);
  // Spin Wheel pressed during a running draw must be ignored
  w.SetFloatParameter(P_SPINWHEEL,1); w.testStep(t); printf("after SpinWheel while idle: random=%d spinning=%d\n",w.tRandom(),w.tSpinning());
  run(w,t,t+7.6); frame(w,"e_wheel_result.ppm",t,false);
  w.SetFloatParameter(P_RANDOMIZE,1); w.testStep(t); w.SetFloatParameter(P_SPINWHEEL,1); w.testStep(t); printf("SpinWheel during Randomize draw ignored: random=%d\n",w.tRandom());
  run(w,t,t+7.6);
  // Winners List switch: list appears 2.5 s after the draw, crossfading
  w.SetFloatParameter(P_SHOWLIST,1); run(w,t,t+1.0); frame(w,"e_list_wait.ppm",t,true); printf("list alpha 1s after draw: %.2f\n",w.tListAlpha(t));
  run(w,t,t+1.75); frame(w,"e_list_fading.ppm",t,true); printf("list alpha mid: %.2f\n",w.tListAlpha(t));
  run(w,t,t+1.0); frame(w,"e_list_full.ppm",t,true);
  w.SetFloatParameter(P_RANDOMIZE,1); run(w,t,t+0.3); printf("list alpha 0.3s after new draw: %.2f\n",w.tListAlpha(t));
  run(w,t,t+12); frame(w,"e_list_again.ppm",t,true);
  w.SetFloatParameter(P_EMOJI,0); w.SetFloatParameter(P_SHOWLIST,0); run(w,t,t+1); frame(w,"e_noemoji.ppm",t,true);
  w.SetFloatParameter(P_RESET,1); run(w,t,t+1); frame(w,"e_idle_noemoji.ppm",t,true); w.SetFloatParameter(P_EMOJI,1); w.testStep(t);
  { double base=t; double tt=t-100; double k=std::ceil(tt/3.2)*3.2+100+0.45; run(w,t,k); } frame(w,"e_idle.ppm",t,true);
  w.SetFloatParameter(P_LANGUAGE,1); w.testStep(t); frame(w,"e_idle_en.ppm",t,true); w.SetFloatParameter(P_LANGUAGE,0);
  w.SetFloatParameter(P_SPINWHEEL,1); run(w,t,t+1); frame(w,"e_wheel_spinning.ppm",t,false); run(w,t,t+8);
  w.SetFloatParameter(P_SHOWLIST,1); run(w,t,t+3.5); frame(w,"e_list_a.ppm",t,false); run(w,t,t+3.4); frame(w,"e_list_b.ppm",t,false); run(w,t,t+3.4); frame(w,"e_list_c.ppm",t,false);
}
