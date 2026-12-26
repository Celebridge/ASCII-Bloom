  void print(const Region &o){
    // The keying of the ink is more pronounced than that of the surface.
    // The stream is legible as horizontal lines, the garden as leaf strokes.
    const int id=detail?cove:habitatID;
    const double t=time;
    const double riverT=time+extraFlow;
    const double drift=id==creek?1.0:id==garden?.30:.47;
    double wind[W];
    if(id==garden||id==creek)for(int i=0;i<W;i++)
        wind[i]=.49*sin((i+.5)/W*14+t*.73);
    for(int j=0;j<H;j++){
      const double y=(j+.5)/H;
      const double wave=sin(y*16.45-t*.97)*.72+.28*cos(y*41.4+t*1.21);
      const double surface=fade(.127,.001,y);
      const double sway=sin(t*1.07+y*8.48)+.50*sin(t*.61-y*15.8);
      const double bright=id==garden?1.45:id==creek?1.43:id==old?1.24:1.13;
      const double xshift=(riverT*drift*.115)+wave*.026;
      const double current=windAt(j)+.36*t;
      const double phase0=-16.8*xshift+wave*4.3+sin(41.34*y);
      const double phase1=-33.*xshift+wave+y*44;
      const double phase2=-67.*xshift+current;
      const double s0=sin(phase0),c0=cos(phase0),s1=sin(phase1),c1=cos(phase1),s2=sin(phase2),c2=cos(phase2);
      for(int i=0,k=W*j;i<W;i++,k++){
        const auto &at=o.sites[k];
        int idx=k;
        if((id==garden||id==creek)&&at.tag!=3&&at.tag!=1){
          int offset=int(round((.38+1.02*(1-y))*(sway+wind[i])));
          int q=stdClamp(i+offset,0,W-1)+W*j;
          if(at.tag==2||o.sites[q].tag==2)idx=q;
        }
        const auto &a=o.sites[idx];
        const double seed=grain[k];
        const int p=k*3;
        waterDepth[k]=a.depth*.01f;
        double L=bright;
        if(id==creek&&(a.tag==1||a.tag==4))L*=.72+1.01*a.r/255.;
        int ch=a.glyph;
        if(!a.tag){
          if(id==creek){
            const double run=waveSine[0][i]*c0+waveCosine[0][i]*s0;
            const double line=waveSine[1][i]*c1+waveCosine[1][i]*s1;
            L+=.116*run;
            if(seed>.22&&line>.55&&run>.04)ch=seed>.64?code('~'):code('-');
          }else if(id==garden){
            L+=.061*wave;
          }else L+=.037*wave;
          if(surface>0){
            const double glimmer=waveSine[2][i]*c2+waveCosine[2][i]*s2;
            const double pulse=clip(glimmer*1.65-.57)*surface;
            L+=pulse*.82;
            if(pulse>.36)ch=seed>.62?code('='):code('~');
          }
        }else if(a.tag==2){
          L+=.11*wave;
          if((seed*27.-int(seed*27.))<.12&&wave>.5)ch=code('/');
        }else if(a.tag==3){
          L+=.025*wave;
        }
        symbol[k]=ch;
        rgb[p]=a.r*(L/255.);rgb[p+1]=a.g*(L/255.);rgb[p+2]=a.b*(L/255.);
      }
    }
    // A tap sends two short, broken crests along the glass. Only cells
    // that already belong to water react; the aquascape stays at rest.
    for(const auto&w:wakes){
      const double dt=time-w.born;
      if(dt<0 || dt>.71)continue;
      const double strength=fade(.0,.046,dt)*fade(.69,.101,dt)*w.strength;
      const double reach=W*(.014+.152*dt);
      for(int sign=-1;sign<=1;sign+=2)for(int stripe=0;stripe<2;stripe++){
        const double at=w.x*W+sign*reach*(1.-.36*stripe);
        for(int n=-7;n<=7;n++){
          const int x=int(at)+n;
          const int y=int(w.y*H-dt*(4.1+stripe*4.7)+.74*sin(.45*n+dt*12.));
          if(x<0||x>=W||y<0||y>=H)continue;
          int k=y*W+x;
          if(o.sites[k].tag!=0||grain[k]<.19)continue;
          double f=.187*strength*(1.-abs(n)/7.2);
          rgb[3*k]+=.69*f;rgb[3*k+1]+=.87*f;rgb[3*k+2]+=f;
          if(f>.039)symbol[k]=code(stripe?'-':'~');
        }
      }
    }
    if(detail)return;
    // No painted light cones. Flecks identify the current and tiny bubbles.
    for(int i=0;i<(id==creek?152:72);i++){
      double a=grain[4*i],b=grain[4*i+1],d=grain[4*i+2],phase=grain[4*i+3];
      double x,y;
      if(id==creek){
        x=fract(a+riverT*(.046+.115*d));y=.067+.66*b+.009*sin(18*x+6*phase+1.57*t);
      }else{
        x=.015+.96*a+.009*sin(t*.55+phase*tau);y=fract(b-(.011+.047*d)*t);
      }
      const int k=stdClamp(int(y*H),0,H-1)*W+stdClamp(int(x*W),0,W-1);
      if(o.sites[k].tag!=0)continue;
      double a1=.18+.30*phase*phase;
      if(id!=creek)a1*=fade(.80,.56,y)*fade(.0,.10,y);
      rgb[3*k]+=a1*.63;rgb[3*k+1]+=a1*.90;rgb[3*k+2]+=a1;
      symbol[k]=id==creek?(phase>.79?code('~'):code('-')):(phase>.87?code('o'):code('.'));
    }
  }
  static double windAt(int j){return (hash32(j)&1023)*.012;}
  static double fract(double x){return x-floor(x);}
  static int stdClamp(int x,int a,int b){return x<a?a:x>b?b:x;}
  static inline uint8_t channel(float v){return (uint8_t)(clip(v)*255+.5);}
  const uint8_t* render(const Site* sites){
    print({sites});
    if(!detail)schools();
    inverts();
    for(int k=0;k<N;k++){
      cells[4*k]=symbol[k];
      for(int c=0;c<3;c++)cells[4*k+1+c]=channel(rgb[3*k+c]);
    }
    return cells;
  }
