  static int plantMark(double dx,double dy,double weight=.46){
    if(abs(dx)>2.22*abs(dy))return code('-');
    if(abs(dx)<weight*abs(dy))return code('|');
    return code(dx*dy>0?'\\':'/');
  }

  bool plantVisible(const Region& o,int k,float depth) const {
    if(depth>=waterDepth[k])return true;
    // The garden and bay sand paths use foreground depth for the animals.
    // Their separately planted banks can overhang the path.
    const auto& lower=o.sites[k];
    return lower.tag==3&&plants->backdrop!=7&&waterDepth[k]==lower.depth*.01f;
  }

  void plantInk(int k,const Plants::Stroke& s,double tone,double coverage,double light,int mark) {
    const double gain=light/255.;
    tone=clip(tone);
    for(int c=0;c<3;c++){
      const double pigment=mix(s.lo[c],s.hi[c],tone)*gain;
      rgb[3*k+c]=mix(rgb[3*k+c],pigment,coverage);
    }
    if(coverage>.37)symbol[k]=mark;
    if(coverage>.49)waterDepth[k]=s.z;
  }

  template<bool grass> void ribbonStroke(const Region& o,const Plants::Stroke& s,const double* flow,double light){
    const double height=-s.dy;
    const double phase=grainAt(4919+173*s.root)*tau;
    const int top=stdClamp(int(floor((s.y-height)*H)),0,H);
    const int foot=stdClamp(int(ceil(s.y*H)),0,H);
    for(int j=top;j<foot;j++){
      const double d=(s.y-(j+.5)/H)/height;
      if(d<=0||d>=1)continue;
      const double curl=fade(.57,1.,d);
      const double bend=sin(pi*d);
      const double center=(s.x+s.dx*d+s.bend*bend+s.curl*curl+flow[j+1])*W;
      const double curlU=clip((d-.57)/.43);
      const double derivative=s.dx+s.bend*pi*cos(pi*d)+s.curl*6*curlU*(1-curlU)/.43;
      const double slope=-derivative*ar/height+(flow[j+2]-flow[j])*H*ar*.5;
      const double fold=grass?1.:.81+.19*cos(7.1*d+phase+time*.31*d);
      const double opening=grass?.86+.14*bend:.31+.69*fade(0,.28,d);
      const double taper=grass?1-.88*sq(d):1-.99*fade(.61,1.,d);
      const double breadth=s.width*W*fold*opening*taper*min(1.63,sqrt(1+slope*slope));
      const double sheen=.53+.37*cos(4.1*d+phase-time*.25*d);
      const int trace=plantMark(slope,1.,grass?.42:.54);
      const int lo=stdClamp(int(floor(center-breadth-.20)),0,W);
      const int hi=stdClamp(int(ceil(center+breadth+.20)),0,W);
      for(int i=lo;i<hi;i++){
        const int k=j*W+i;
        if(!plantVisible(o,k,s.z))continue;
        const double x=i+.5-center;
        const double coverage=clip(.65+(breadth-abs(x))*.93);
        if(coverage<.08)continue;
        const double side=x/(breadth+.18);
        const double midrib=clip(1-2.8*abs(side+.45*(sheen-.5)));
        const double fleck=grainAt((j+419)*1237+int((side+1.5)*5)+313*s.root);
        const double face=grass?0.:.10*(sheen-.49)*side-.073*clip(side);
        const double tone=s.tone/255.+(grass?.22:.24)*d+(grass?.10:.21)*midrib*sheen
                         -.16*abs(side)+face+.047*(fleck-.5);
        int mark=trace;
        if(grass){
          if(d>.78&&breadth<.78)mark=code('\'');
          else if(trace==code('|')&&breadth<.6&&d>.48)mark=code('i');
        }else if(breadth>1.42){
          if(midrib<.26&&abs(side)<.76)mark=fleck<.27?code(':'):fleck<.70?code('.'):code(' ');
          if(abs(side)>.83&&side>0)mark=fleck<.36?code(','):code(' ');
        }
        plantInk(k,s,tone,coverage*.96,light,mark);
      }
    }
  }

  void ribbonInk(const Region& o,const Plants::Stroke& s,const double* flow,double light){
    if(s.style==Plants::Grass)ribbonStroke<true>(o,s,flow,light);
    else ribbonStroke<false>(o,s,flow,light);
  }

  template<Plants::Style Style> void leafStroke(const Region& o,const Plants::Stroke& s,
                                                const double* flow,double light,double leafTime){
    constexpr bool Stalk=Style==Plants::Stem;
    constexpr bool oval=Style==Plants::Oval;
    constexpr bool ruffled=Style==Plants::Ruffled;
    const double dx=s.dx*ar,dy=s.dy;
    const double length=sqrt(dx*dx+dy*dy),cx=s.x*ar;
    const double ex=dx/length,ey=dy/length;
    const double cell=ar/W,columns=W/ar;
    const double margin=(Stalk?max(s.width,s.curl):s.width*1.28+abs(s.bend))+cell;
    const int top=stdClamp(int(floor((s.y+min(0.,dy)-margin)*H)),0,H);
    const int foot=stdClamp(int(ceil((s.y+max(0.,dy)+margin)*H)),0,H);
    const double lo=cx+min(0.,dx)-margin,hi=cx+max(0.,dx)+margin;
    const double base=s.tone/255.;
    const bool broad=s.width>.011;
    const double bias=grainAt(s.root+9319);
    const double shift=broad?.064*sin(.53*leafTime+bias*tau):0.;
    const double tear=oval&&s.width>.021&&bias<.32?.57+.71*bias:-1.;
    const double step=cell*ex/length,across=-cell*ey;
    const double curvature=4*s.bend/length;
    const double facing=signum(ex-.45*ey);
    for(int j=top;j<foot;j++){
      const double y=(j+.5)/H-s.y;
      const double skew=(flow[j+2]-flow[j])*H*ar*.5;
      const double drift=flow[j+1]*ar;
      const double center=abs(ey)>.34?cx+y*ex/ey:cx;
      const double band=abs(ey)>.34?margin/abs(ey):2.;
      const int start=stdClamp(int(floor((max(lo,center-band)+drift)*columns)),0,W);
      const int end=stdClamp(int(ceil((min(hi,center+band)+drift)*columns)),0,W);
      const int stemMark=Stalk?plantMark(ex+skew*ey,ey):0;
      const double x=(start+.5)*cell-drift-cx;
      double q=(x*ex+y*ey)/length,side0=y*ex-x*ey;
      for(int i=start;i<end;i++,q+=step,side0+=across){
        if(Stalk?(q<-.10||q>1.10):(q<=0||q>=1))continue;
        const int k=j*W+i;
        if(!plantVisible(o,k,s.z))continue;
        const double u=clip(q);
        if constexpr(Stalk){
          const double cap=length*abs(q-u);
          const double radius=mix(s.width,s.curl,u);
          const double edge=cap>0?sqrt(sq(side0)+sq(cap)):abs(side0);
          const double cover=clip(.52+(radius-edge)*columns);
          if(cover>.08)plantInk(k,s,base+.088*signum(-side0*facing)+.11*u,cover*.97,light,stemMark);
          continue;
        }
        const double arc=4*u*(1-u);
        const double side=side0-s.bend*arc;
        double radius=s.width*(oval||ruffled?sqrt(arc):arc)*(1.18-.40*u);
        if(oval||ruffled)radius*=1+(.15-.29*bias)*signum(side)*(1-1.8*u);
        if(ruffled)radius*=1+.13*sin(51*u+1.15*signum(side));
        const double edge=abs(side);
        double coverage=clip(.52+(radius-edge)*columns);
        if(coverage<.08)continue;
        const double local=side/(radius+cell*.24);
        if(tear>0&&abs(u-tear)<.081){
          const double slit=sq((u-tear)/.068)+sq((local-.59+.47*(u-tear))/.25);
          coverage*=fade(.55,1.15,slit);
          if(coverage<.08)continue;
        }
        const double sideToLight=local*facing;
        const double shoulder=broad?clip(1-sq((sideToLight+.32-.27*u)*1.83)):0.;
        const double edgeLight=broad&&sideToLight<-.52?fade(.63,1.,-sideToLight)*fade(.02,.38,u):0.;
        const double face=broad?.15*shoulder-.12*sideToLight-.074:sideToLight<0?.085:-.093;
        const double veinAt=broad?2.+u*(ruffled?7.8:oval?5.7:4.2)+.104*arc
                           -(side>0?.59:.40)*abs(local)+.18*bias*signum(side):0.;
        const double c=veinAt-int(veinAt);
        const bool vein=c>.86&&u>.12&&u<.94&&abs(local)<.89;
        const double ribSlope=curvature*(1-2*u);
        const double tangentY=ey+ex*ribSlope;
        const double tangentX=ex-ey*ribSlope+skew*tangentY;
        const bool midrib=edge<cell*.78;
        const double grain=grainAt(int(u*97)+int((local+2)*9)*241+s.root*977);
        int mark=code(' ');
        if(midrib)mark=plantMark(tangentX,tangentY,.43+.18*grain);
        else if(vein){
          const double rib=.92*signum(side);
          mark=plantMark(tangentX-rib*tangentY,tangentY+rib*tangentX);
        }else if(edge>radius-cell*.73&&edgeLight>.14&&grain<.71){
          mark=plantMark(tangentX-.34*signum(side)*tangentY,tangentY);
        }else if(broad&&u>.23&&shoulder>.65&&c>.61)mark=code(',');
        else if(grain<.22)mark=grain<.16?code('.'):code(face>0?',':':');
        const double tone=base+face+.21*midrib+.12*vein+.11*edgeLight+.17*(u-.43)+shift*local
                          +.038*(grain-.5);
        plantInk(k,s,tone,coverage*.97,light,mark);
      }
    }
  }

  template<bool Stalk> void leafInk(const Region& o,const Plants::Stroke& s,const double* flow,
                                   double light,double leafTime){
    if constexpr(Stalk)leafStroke<Plants::Stem>(o,s,flow,light,leafTime);
    else if(s.style==Plants::Oval)leafStroke<Plants::Oval>(o,s,flow,light,leafTime);
    else if(s.style==Plants::Ruffled)leafStroke<Plants::Ruffled>(o,s,flow,light,leafTime);
    else leafStroke<Plants::Leaf>(o,s,flow,light,leafTime);
  }

  Region plantedBackdrop(const Region& o) {
    if(!plants||plants->backdrop!=2){
      if(plantedBank)plantedBank.reset();
      bankLeaves=nullptr;bankSource=nullptr;bankEnd=0;
      return o;
    }
    if(bankSource==o.sites&&bankLeaves==plants)return {plantedBank.get()};
    bankSource=o.sites;bankLeaves=plants;bankEnd=0;
    bankStill.fill(false);
    // Small distant leaves merge into the quiet bank. Rasterize those
    // planes once, then let the same moving light travel over their ink.
    plantedBank=std::make_unique<Site[]>(N);
    for(int k=0;k<N;k++){
      const auto& a=o.sites[k];
      rgb[3*k]=a.r/255.f;rgb[3*k+1]=a.g/255.f;rgb[3*k+2]=a.b/255.f;
      symbol[k]=a.glyph;
      waterDepth[k]=a.depth*.01f;
    }
    const double rest[H+2]{};
    for(unsigned first=0,end=0;first<plants->strokeCount;first=end){
      const auto& root=plants->strokes[first];
      do {end++;}while(end<plants->strokeCount&&plants->strokes[end].root==root.root);
      const bool still=root.style<Plants::Ribbon&&
                       (root.z<-.24f||(root.z<-.18f&&root.style==Plants::Stem));
      if(!still)continue;
      bankStill[root.root]=true;
      if(first==bankEnd)bankEnd=end;
      for(unsigned i=first;i<end;i++){
        const auto& s=plants->strokes[i];
        if(s.style==Plants::Stem)leafInk<true>(o,s,rest,1.,0.);
        else if(s.style<Plants::Ribbon)leafInk<false>(o,s,rest,1.,0.);
      }
    }
    for(int k=0;k<N;k++){
      auto a=o.sites[k];
      if(waterDepth[k]!=a.depth*.01f){
        a.depth=int8_t(lround(waterDepth[k]*100.));
        a.tag=2;
      }
      a.r=channel(rgb[3*k]);a.g=channel(rgb[3*k+1]);a.b=channel(rgb[3*k+2]);
      a.glyph=symbol[k];
      plantedBank[k]=a;
    }
    return {plantedBank.get()};
  }

  void rootedFoliage(const Region& o,double brightness,bool lit) {
    if(!plants)return;
    // The first and last samples sit outside the grid so a tangent can
    // use the same central difference even at the surface and the rim.
    double offset[H+2];
    unsigned first=bankEnd;
    while(first<plants->strokeCount){
      const auto& head=plants->strokes[first];
      const auto& root=plants->roots[head.root];
      if(plants->backdrop==2&&bankStill[head.root]){
        do {first++;}while(first<plants->strokeCount&&plants->strokes[first].root==head.root);
        continue;
      }
      int top=H,foot=0;
      unsigned end=first;
      while(end<plants->strokeCount&&plants->strokes[end].root==head.root){
        const auto& s=plants->strokes[end++];
        const double pad=s.style>=Plants::Ribbon?0.:max(s.width*1.28+abs(s.bend),s.curl)+ar/W;
        top=std::min(top,stdClamp(int(floor((s.y+min(0.,s.dy)-pad)*H)),0,H));
        foot=std::max(foot,stdClamp(int(ceil((s.y+max(0.,s.dy)+pad)*H)),0,H));
      }
      const int k=stdClamp(int(root.y*H),0,H-1)*W+stdClamp(int(root.x*W),0,W-1);
      if(plants->backdrop==7&&o.sites[k].tag==1&&waterDepth[k]>head.z+.024){
        first=end;
        continue;
      }
      const PlantFlow movement(root,time,head.root);
      for(int j=top;j<=foot+1;j++)offset[j]=movement.at((j-.5)/H);
      const double light=lit?brightness*(.93+.23*RiverLight::scale(optics->shafts.at(
          clip(root.x),clip(root.y-root.reach*.53)))):brightness;
      for(;first<end;first++){
        const auto& s=plants->strokes[first];
        if(s.style>=Plants::Ribbon)ribbonInk(o,s,offset,light);
        else if(s.style==Plants::Stem)leafInk<true>(o,s,offset,light,time);
        else leafInk<false>(o,s,offset,light,time);
      }
    }
  }
  std::unique_ptr<Site[]> plantedBank;
  const Site *bankSource=nullptr;
  const Plants *bankLeaves=nullptr;
  unsigned bankEnd=0;
  std::array<bool,Plants::maxRoots> bankStill{};
