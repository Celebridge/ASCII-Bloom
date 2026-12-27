  static constexpr int slopeUp=code('/'),slopeDown=code('\\'),dot=code('.');
  void eelgrass(const Bank& bank,float* light,uint8_t* kind){
    static constexpr char leafT[]=".:;|~:+=/rvaxuMW";
    for(const auto& g:bank.grass){
      int top=std::max(0,int(floor((g.by-g.h)*H))),bottom=std::min(H,int(floor(g.by*H)));
      double oldX=g.bx*W;
      for(int j=bottom-1;j>=top;j--){
        const double d=clip((g.by-(j+.5)/H)/g.h);
        const double movement=(.101*sin(time*.88+g.bx*8+d*2.3+g.wind*.27)+.036*sin(time*1.39+g.wind+4*d))*d*d*g.flex;
        const double center=(g.bx+g.dx*d+g.curve*sq(sin(d*2.82))/ar+g.h*(movement+.09*sin(d*5+g.wind)*d)/ar)*W;
        const double twist=.49+.51*abs(cos(g.twist*8*d+g.wind+time*.23*d));
        const double radius=max(.42,.5*W/ar*g.width*twist*(.36+1.23*pow(max(0,sin(d*pi)),.62))*(1-d*d*d));
        const double skew=center-oldX;
        const int l=int(max(0,floor(center-radius-.28*abs(skew)))),r=int(min(W,ceil(center+radius+.28*abs(skew))));
        const double sheen=.66+.32*cos(g.wind+d*3.3+time*.21);
        for(int i=l;i<r;i++){
          const int k=i+j*W;
          if(g.z<waterDepth[k])continue;
          const double s=(i+.5-center)/(radius+.22*abs(skew));
          if(abs(s)>1.2)continue;
          const double edge=clip((1.12-abs(s))*radius+.22);
          const double glint=clip(sheen+.37*s+.19*grain[k]+.28*exp(-sq(5*s)));
          const double v=.020+1.90*g.shade*(.39+.61*d)*glint*(.76+.24*twist);
          light[k]=mix(light[k],v,edge*.97);kind[k]=4;waterDepth[k]=g.z;
          symbol[k]=abs(skew)>.53?(skew<0?slopeDown:slopeUp):(abs(s)<.25?code('|'):code(leafT[int(glint*12)]));
        }
        oldX=center;
      }
    }
  }
  void streambed(const River<W>& river,float* light,uint8_t* kind){
    const double t=time;
    lightBox.ensure(3,W,H);
    std::array<RiverLight::Column,W> columns;
    for(int i=0;i<W;i++)columns[i]=optics->column((i+.5)/W);
    for(int j=0;j<H;j++){
      const double y=(j+.5)/H,fall=exp(-2.26*max(.0,y-.08));
      const double penetration=fade(.001,.135,y);
      RiverLight::Field::Scanline shafts,glass;
      optics->shafts.row(shafts,y);optics->glass.row(glass,y);
      const double causticGain=.109*fade(.108,.209,y);
      for(int i=0,k=j*W;i<W;i++,k++){
        const double x=(i+.5)/W;
        const auto& a=river.cells[k];
        const double rough=a.rough/127.,g=a.grain2/127.;
        const float u=clip(x+.0024*rough)*(RiverLight::cols-1);
        double l=a.bed/65535.;
        kind[k]=a.shade;symbol[k]=a.mark;waterDepth[k]=a.depth/3000.f;
        if(!a.shade){
          const double beam=RiverLight::scale(shafts.at(u));
          const double caustic=RiverLight::scale(glass.at(u));
          l+=fall*(.391*beam*(.96+.12*g)*penetration+causticGain*caustic);
          if(y<.19){
            const auto face=optics->visible(columns[i],y,rough,grain[k]);
            l+=face.light;
            if(grainAt(k+91873)<face.reflection)
                symbol[k]=code(face.crest>.34?'=':face.crest>.10?'~':'-');
          }
        }else if(a.shade==1){
          const double d=clip((waterDepth[k]+.66)/1.23);
          const double focus=optics->floor.at(x,clip(d+.015*rough));
          l+=.135*clip(focus,0,1.8)*(.48+.76*grain[k])*fade(.99,.52,d);
        }else{
          l*=.936+.46*RiverLight::scale(shafts.at(u));
        }
        light[k]=lightBox.silver(k,l,a.shade,grain[k]);
      }
    }
    eelgrass(river.bank,light,kind);
    for(const auto&m:river.bank.dust){
      double x=fract(m.x+t*(.0017+.008*m.z)+.004*sin(t*.45+m.phase));
      double y=fract(m.y-t*(.006+.012*m.z)+.008*sin(.8*t+m.phase));
      int k=stdClamp(int(y*H),0,H-1)*W+stdClamp(int(x*W),0,W-1);
      if(waterDepth[k]<m.z-.68){
        light[k]+=(.046+.12*m.g*m.g)*(.38+.82*optics->shafts.at(x,y)+.45*m.z)*fade(.004,.09,y)*fade(.92,.74,y);
        symbol[k]=m.g>.86?code('+'):dot;kind[k]=5;
      }
    }
    for(const auto& b:river.bank.bubbles){
      const double progress=fract(b.y+t*(.056+.065*b.s));
      const double x=b.x+.006*sin(progress*20+b.ph)+.004*sin(progress*43+b.ph)+.022*progress;
      const double y=.803-.78*progress;
      const int k=stdClamp(int(y*H),0,H-1)*W+stdClamp(int(x*W),0,W-1);
      if(waterDepth[k]<-.066){
        light[k]+=(.081+b.s*.29)*fade(0,.1,progress)*fade(1,.96,progress);
        kind[k]=5;symbol[k]=b.s>.66?code('o'):dot;
      }
    }
  }
  void shoalShadows(float* light,const uint8_t* kind){
    std::array<double,W> horizontal;
    for(int n=0;n<number;n++){
      const auto& f=shoal[n];
      const double height=.41+f.y;
      const double x=(.5+(f.x-.46*height)/ar)*W,y=(.91+f.z*.142-.057*height)*H;
      const double span=(.62*abs(f.ux)*f.L+.041+.13*height)*W/ar;
      const double tall=(.015+.037*height+.010*abs(f.uz))*H;
      const int first=int(max(0,floor(x-span))),last=int(ceil(min(W,x+span)));
      if(first>=last)continue;
      const double opacity=clip(1.26-height);
      // All rows of this elliptical shadow share the same column offsets.
      for(int i=first;i<last;i++)horizontal[i]=sq((i-x)/span);
      for(int j=int(max(ceil(.71*H),floor(y-tall)));j<min(H,y+tall);j++){
        const double v=sq((j-y)/tall);
        for(int i=first,k=j*W+first;i<last;i++,k++){
          if(kind[k]!=1)continue;
          const double amount=1-v-horizontal[i];
          if(amount>0)light[k]*=1-.21*sq(amount)*opacity;
        }
      }
    }
    for(const auto& q:wakes){
      const double age=time-q.born;
      if(age>.72)continue;
      const double strength=clip(q.strength)*fade(.72,0,age);
      for(int n=0;n<43;n++){
        const double p=2.399963*n+q.born,rad=(.037+.175*grain[33*n])*(1-exp(-age*5))+.012;
        const int i=int(floor(W*(q.x+rad*cos(p)/ar))),j=int(floor(H*(q.y+rad*sin(p)-.034*age)));
        if(i<0||j<0||i>=W||j>=H)continue;
        const int k=j*W+i;
        light[k]+=.19*strength*grain[15*n];symbol[k]=n%7==0?code('+'):dot;
      }
    }
  }
  void silverFlock(float* light,uint8_t* kind){
    std::fill_n(zz,sub,-6.f);std::fill_n(occupied,N,uint8_t(0));
    for(int n=0;n<number;n++)tetra(shoal[n]);
    for(int j=0;j<H;j++)for(int i=0,k=j*W;i<W;i++,k++){
      if(!occupied[k])continue;
      const double b=max(-4,waterDepth[k]);const int a=i*MX+j*MY*wx;
      double n=0,sum=0,peak=0,black=0,eyeCount=0,pupil=0,foil=0,fin=0;
      for(int r=0;r<MY;r++){
        int w=a+r*wx;
        for(int m=w;m<w+MX;m++){
          if(zz[m]<=b)continue;
          const double v=lum[m];const int id=mat[m];
          n++;peak=max(peak,v);sum+=v;
          if(id==3)black++;
          if(id==4)foil++;
          if(id==5)eyeCount++;
          if(id==6)pupil++;
          if(id==2)fin++;
        }
      }
      if(!n)continue;
      const double cov=n/(MX*MY);
      double bright=sum/n;
      if(pupil>=2){
        bright=.010+.79*bright*(1-pupil/n);symbol[k]=code('o');kind[k]=10;
      }else if(black>=n*.49){
        bright=.013+.31*bright;symbol[k]=grain[k]>.5?slopeUp:slopeDown;kind[k]=9;
      }else{
        bright+=.22*(peak-bright);
        if(black>0)bright*=1-black/n*.68;
        if(eyeCount>0)bright+=.1*peak;
        if(fin>=n*.6){symbol[k]=grain[k]>.48?slopeUp:code('i');kind[k]=8;}
        else{symbol[k]=0;kind[k]=foil>0||eyeCount>0?7:6;}
      }
      light[k]=mix(light[k],bright,clip(cov*1.12));
    }
  }
  // Interpolate a small transfer curve instead of applying pow to
  // every cell. Use the exact curve near the singular slope at black.
  static double inkCurve(double value){
    static const auto lut=[]{
      std::array<float,4097> result;
      for(int i=0;i<=4096;i++)result[i]=std::pow(i/4096.,.66);
      return result;
    }();
    double t=value*4096.;
    if(t<8)return std::pow(value,.66);
    int i=std::min(4095,int(t));
    return mix(lut[i],lut[i+1],t-i);
  }
  const uint8_t* haoliangFrame(const River<W>& river,uint8_t* kind){
    // Reuse the red-channel work area for luminance. The metal stage
    // interprets each cell as glyph, low ink, high ink and palette index.
    auto *light=rgb;
    streambed(river,light,kind);shoalShadows(light,kind);silverFlock(light,kind);
    static constexpr char alphabet[]="  ..,,::;-~=+!irltvuxzcn0oXK8N%MW#@";
    static constexpr char fleck[]=" ..:-=+/|vtrncouxaoX8$NW%#@";
    for(int k=0,p=0;k<N;k++,p+=4){
      const double r=grain[k],v=clip(light[k]);const int m=kind[k];
      const char *c=m==0?alphabet:fleck;
      const int last=m==0?int(sizeof(alphabet)-2):int(sizeof(fleck)-2);
      int id=symbol[k];

      double low,high;int col;
      if(m==0){
        low=.75*v;high=min(.88,1.94*v+.026*r);col=0;
        if(r>.47&&v<.11)id=dot;
        if(v<.23&&r<.35)id=code(r<.13?':':',');
      }else if(m<=5){
        low=.60*v;high=min(1,2.15*v+.035*r);col=m==4?2:m==3?3:0;
      }else if(m>=9){
        low=.004+.65*v;high=.023+1.20*v;col=0;
      }else{
        low=v*(.73+.12*r);high=clip(.112+1.31*v+.081*r);col=m==7?4:1;
        if(m==7&&v>.76)id=code(r>.48?'=':'M');
      }
      if(!id)id=code(c[stdClamp(int(last*inkCurve(v)+2.3*r-1.1),1,last)]);
      cells[p]=id;cells[p+1]=channel(low);cells[p+2]=channel(high);cells[p+3]=col;
    }
    return cells;
  }
