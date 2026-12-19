#include "../src/WheelOfFortune.cpp"
#include <cstdio>
static std::vector<uint32_t> W_,O_,C_;
static void sample(const std::vector<uint32_t>& t,int N,float u,float v,float*o){ int x=std::min(N-1,std::max(0,(int)(u*N))), y=std::min(N-1,std::max(0,(int)(v*N)));
  uint32_t p=t[(size_t)y*N+x]; o[0]=((p>>16)&255)/255.f;o[1]=((p>>8)&255)/255.f;o[2]=(p&255)/255.f;o[3]=(p>>24)/255.f;}
static void frame(WheelOfFortune& w,const char* fn,double now,bool rnd,float bg=0){
  int Wd=960,Ht=540; std::vector<unsigned char> img(Wd*Ht*3);
  if(rnd) w.testCard(C_); else w.testWheel(W_,O_);
  float m=std::min(Wd,Ht); float ax=Wd/m, ay=Ht/m; float angle=w.tAngle(); float cs=w.tCardSize(); float pulse=w.tPulse(now);
  float ra[3],rb[3]; w.tRays(ra,rb); float time=(float)now;
  for(int j=0;j<Ht;j++)for(int i=0;i<Wd;i++){
    float uvx=(i+.5f)/Wd, uvy=1.f-(j+.5f)/Ht; float px_=(uvx-.5f)*ax/1.8f, py_=((1-uvy)-.5f)*ay/1.8f; float r[4]={0,0,0,0};
    if(!rnd){ float c=cos(angle),s=sin(angle); float qx=c*px_+s*py_+.5f, qy=-s*px_+c*py_+.5f; float wv[4]={0},ov[4]={0};
      if(qx>=0&&qy>=0&&qx<=1&&qy<=1) sample(W_,TEX,qx,qy,wv); if(px_+.5f>=0&&py_+.5f>=0&&px_+.5f<=1&&py_+.5f<=1) sample(O_,TEX,px_+.5f,py_+.5f,ov);
      for(int k=0;k<4;k++) r[k]=ov[k]+wv[k]*(1-ov[3]);
    } else { float cx=px_/cs, cy=py_/cs; float rr=.07f; float dx=fabs(cx)-(.5f-rr), dy=fabs(cy)-(.5f-rr);
      float sd=sqrtf(std::max(dx,0.f)*std::max(dx,0.f)+std::max(dy,0.f)*std::max(dy,0.f))+std::min(std::max(dx,dy),0.f)-rr;
      float aa=1.f/(cs*1.8f*m)*1.f; float inside=std::clamp(.5f-sd/aa,0.f,1.f);
      if(inside>0){ float a=atan2(cy,cx)+time*.12f; float v=sin(a*14.f); float t=v>0?1:0; float col[3]; float l=1+.12f*(1-std::clamp(sqrtf(cx*cx+cy*cy)*1.6f,0.f,1.f));
        for(int k=0;k<3;k++) col[k]=(ra[k]*(1-t)+rb[k]*t)*l*inside;
        float qx=cx/(1+pulse)+.5f, qy=cy/(1+pulse)+.5f; float o[4]={0};
        if(qx>=0&&qy>=0&&qx<=1&&qy<=1) sample(C_,CARD,qx,qy,o);
        for(int k=0;k<3;k++) r[k]=o[k]*inside+col[k]*(1-o[3]*inside); r[3]=inside; } }
    r[3]+=bg*(1-r[3]); float B[3]={0.16f,0.16f,0.19f};
    for(int k=0;k<3;k++) img[(j*Wd+i)*3+k]=(unsigned char)std::min(255.f,(r[k]+B[k]*(1-r[3]))*255.f);
  }
  FILE*f=fopen(fn,"wb");fprintf(f,"P6 %d %d 255\n",Wd,Ht);fwrite(img.data(),1,img.size(),f);fclose(f);
}
int main(){
  WheelOfFortune w; double t=100;
  w.testStep(t); frame(w,"r_wheel_default.ppm",t,false);
  w.SetFloatParameter(P_MODE,1); w.testStep(t); frame(w,"r_rnd_idle.ppm",t,true);
  w.SetFloatParameter(P_SPIN,1); w.testStep(t); w.testStep(t+2.0); frame(w,"r_rnd_shuffle.ppm",t+2.0,true); printf("shuffle winner=%d\n",w.tWinner());
  w.testStep(t+7.1); frame(w,"r_rnd_result.ppm",t+7.15,true);
  // photos matched to names from txt
  w.SetTextParameter(P_TXTPATH,"testdata/list.txt"); w.SetTextParameter(P_PHOTOS,"testdata/photos/Олена.jpg"); t=200; w.testStep(t); printf("n=%zu\n",w.tCount());
  w.SetFloatParameter(P_SPIN,1); w.testStep(t); w.testStep(t+3); frame(w,"r_rnd_photo_shuffle.ppm",t+3,true);
  w.testStep(t+7.2); frame(w,"r_rnd_photo_result.ppm",t+7.3,true); printf("winner=%d\n",w.tWinner());
  // photos as list, english, bright, wheel
  w.SetFloatParameter(P_SOURCE,1); w.SetFloatParameter(P_LANGUAGE,1); w.SetFloatParameter(P_PALETTE,3); t=300; w.testStep(t); printf("photos n=%zu\n",w.tCount());
  for(int k=0;k<3;k++){ w.SetFloatParameter(P_SPIN,1); w.testStep(t); t+=8; w.testStep(t);} 
  frame(w,"r_rnd_en_result.ppm",t+0.5,true);
  w.SetFloatParameter(P_MODE,0); w.testStep(t); frame(w,"r_wheel_photo.ppm",t,false);
  w.SetFloatParameter(P_MODE,1); w.SetFloatParameter(P_PALETTE,1); w.SetFloatParameter(P_RESET,1); w.testStep(t+1); frame(w,"r_rnd_lux_idle.ppm",t+1,true);
}
