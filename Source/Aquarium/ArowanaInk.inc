  struct Pigment {Vec rgb;int code;};
  static inline uint8_t byte(double x){return uint8_t(clip(x,0.,255.)+.5);}
  static int density(double v,double grain){
    return pick(" .,:~-;+*i!rtsvxcuzoYfOAKNXZ5W%#M8@$",clip(.043+v*.719+.25*grain));
  }
  struct Glaze {Vec shadow,deep,field,edge,lustre,shine,fin,ray;};
  static constexpr Glaze dyes[3]={
    {{24,5,19},{65,8,30},{192,12,24},{255,36,19},{255,70,32},{255,191,141},{177,7,21},{255,39,26}},
    {{18,21,29},{24,38,67},{163,89,21},{254,172,36},{255,198,69},{255,239,176},{136,53,14},{255,151,43}},
    {{15,26,51},{38,61,91},{84,123,163},{151,185,216},{190,222,235},{253,249,234},{66,85,116},{165,198,210}}
  };
  struct Flare{double side,roll,angle;};
  Flare glaze[bones+1];
  void reflections(){
    for(int j=0;j<=bones;j++){
      auto &p=spine[j];
      double a=p.yaw;
      double q=sin(a)+.31*p.at.x;
      glaze[j]={cos(a),p.roll,q};
    }
  }
  Pigment plate(double s,double v,int side,double noise)const{
    const bool sl=kind==silver;
    const auto& p=dyes[kind];int j=int(clip(s)*bones);
    const auto& light=glaze[j];
    const double pitch=light.angle*side;
    const double rot=light.roll*side;
    const double sky=clip(.65+.37*v+.72*rot);
    const double shadow=clip(1.13-.59*abs(pitch));
    const auto z=section(s);
    const double y=mix(z.b,z.a,.5+.5*v);
    const double t=m.time;
    const double field=sin(8.36*s+1.83*pitch+1.49*sin(.624*t)+t*.432+v*.78);
    const double upper=arcLight(v-(.841-.43*rot-.093*field),.219);
    const double gloss=arcLight(field+.723*pitch,.43)*arcLight(v-.55+.4*rot,.8);
    const double flare=clip(.62*upper+gloss*.71);
    const double fineness=fade(.612,.864,s);
    const double brow=sl?.165:.179;
    double seam=brow+.030*sqrt(max(0.,1.-sq(v+.12)))-.007*v+.0035*sin(4.65*t+.5);
    if(s<seam){
      const double ridge=band(s,seam-.008,.007);
      const double line=band(s,seam-.019,.005);
      const double throat=fade(-.23,-.93,v);
      const double nostril=band(s,sl?.030:.035,.0055)*band(y,.032,.0052);
      const double plateEdge=band(s,.101+.023*sqrt(max(.0,1.-sq(v+.10)))-.009*v,.007);
      const double curve=band(y,-.044-.031*cos(19*s-3.61),.0039)*band(s,.153,.051);
      const double pore=band(fractD(s*54.),.56,.153)*band(y,.025-(s-.003)*(sl?.756:.887),.0047)*fade(.097,.042,s);
      const double depthBloom=fade(.04,.86,abs(pitch));
      const double jaw=.038-(s-.004)*(sl?.756:.887)-.0062*sin(clip((s-.004)/.10)*pi);
      const double chin=fade(.003,-.003,y-jaw)*fade(.114,.084,s);
      const double rim=band(y,jaw-.007,.007)*fade(.125,.081,s);
      const double cheek=band(s,.106-.016*v-.018*v*v,.013);
      const double lipGlow=band(y,jaw+.005,.003)*fade(.085,.02,s);
      const double lid=band(y,.044+.013*(s-.060),.004)*band(s,.067,.053);
      const double operculum=band(s,.133+.012*v-.011*v*v,.0035);
      double a=.42+.48*sky+.24*band(s,.159,.048)+.19*cheek;
      Vec col=lerp(p.deep,p.field,clip(a))*(.82+.32*sky);
      if(kind==gold)col=lerp(col,p.lustre,.41+.24*sky);
      if(sl)col=lerp(col,p.edge,.19+.35*sky);
      col=lerp(col,p.edge,.28+.24*sky+.13*sin(67*s+v*2.71));
      col=lerp(col,p.deep,clip((chin*.82+line*.51+operculum*.49)+.26*band(v,.05,.023)*band(s,.14,.070)));
      col=lerp(col,p.lustre,clip((.93*ridge+.63*rim+.78*lid+.8*lipGlow+.65*cheek+.57*flare)*shadow));
      col=lerp(col,p.shine,clip(.33*upper+.42*lid+.41*rim+.21*flare));
      if(seam-s<.0043)col=col*.32;
      // On-axis the long diagonal jaw line opens out into a broad chin.
      col=lerp(col,p.edge,.39*chin);
      col=lerp(col,p.lustre,.38*plateEdge+.18*curve+.24*throat);
      col=lerp(col,p.shine,.49*rim+.18*chin*throat+.19*depthBloom*plateEdge);
      col=lerp(col,p.deep,clip(.41*throat*depthBloom+.62*pore+.48*band(s,.157+.016*v,.004)));
      col=lerp(col,p.shadow,.91*nostril);
      col=col*((1.02+.12*noise)*(.64+.36*shadow));
      int ch=density(.24+.24*sky+.24*flare+.24*ridge+.15*cheek+.13*noise,noise);
      if(ridge>.58)ch=code(side>0?'(' : ')');
      if(chin>.63)ch=pick("=/}xoN",noise);
      if(rim>.61)ch=code(noise>.55?'X':'o');
      if(plateEdge>.51)ch=code(noise>.35?'X':'v');
      if(nostril>.33||pore>.48)ch=code('.');
      return {col,ch};
    }
    // Overlap staggered, rounded plates. The first scale toward the gill
    // casts a dark crescent on the one underneath. Its identity is tied
    // to the local skin coordinates, never to a screen-space pixel.
    double rows=sl?5.7:5.50;
    double row=(.5-.5*v)*rows*(1.-.212*fineness)+.37*fineness+.17*sin(5.75*s-.16)+.054*sin(13*s);
    double x=(s-.139)*(sl?34.8:30.55)+.48*sq(v+.04)+.18*v;
    double selected=2000,along=0,dy=0,best=9;
    int col=0,rowID=0;
    for(int q=int(floor(row))-1;q<=int(floor(row))+1;q++){
      double yy=(row-q)/.795;if(abs(yy)>1)continue;
      double start=ceil(x-.5*q-.75*sqrt(max(0.,1.-yy*yy)))+.5*q;
      if(start<selected){
        selected=start;along=(x-start)/.75;dy=yy;rowID=q;col=int(start*2+128);
        best=sq(along)+sq(yy);
      }
    }
    double d=sqrt(best);
    const double edge=fade(.655,.952,d)*fade(-.49,.47,along);
    const double border=fade(.90,1.022,d)*fade(-.15,.51,along);
    const double inner=arcLight(d-.827,.148)*fade(-.25,.62,along);
    const double count=grainAt((31+rowID)*206+col*7);
    double sweep=.5+.5*sin(17.8*s+4.17*pitch+.76*dy+2.11*rot+.73*t+count*.77+rowID*.293);
    const double flash=clip((.31*upper+.43*gloss)*(.62+.6*count)+sweep*sweep*.187);
    const double tint=clip(.52+.26*dy+.18*along+.14*count+.28*flash);
    Vec color=lerp(p.deep,p.field,tint);
    if(kind==red){
      color=lerp(color,Vec{41,12,52},.92*sky*(1.-edge)*(.89+.11*field));
      color=lerp(color,p.edge,.11*(1.-v)*(.7+.25*sweep));
    }else if(kind==gold){
      color=lerp(color,Vec{38,52,93},(.21+.61*sky)*(1.-edge)*(.66+.34*sweep));
      color=lerp(color,p.edge,.034+.46*(1.-sky)+.33*upper);
    }else{
      color=lerp(color,Vec{129,143,166},.43+.24*field);
      color=lerp(color,p.lustre,.11+.28*sky+.23*upper);
    }
    const double seamLight=clip(.90*edge+.63*inner+.065*flash);
    color=lerp(color,p.edge,seamLight);
    if(sl)color=lerp(color,{230,155,140},.52*inner*(.73+.27*field));
    color=lerp(color,p.lustre,clip(.136*flash+.38*inner+.34*edge*sky+.45*upper+.19*gloss));
    color=lerp(color,p.shine,clip(flash*(.15+inner*.85)+.31*upper*upper*sky));
    color=lerp(color,p.shadow,.67*border);
    if(kind==red)color=lerp(color,Vec{255,29,15},clip(.62*inner+.14*edge)*(1.-.79*flash));
    if(kind==gold)color=lerp(color,Vec{255,207,76},clip(.27*inner+.22*edge+.09*gloss));
    const double low=fade(-.25,-.86,v);
    color=lerp(color,sl?Vec{186,191,192}:kind==red?Vec{195,27,33}:Vec{241,178,76},low*(sl?.83:.51));
    color=color*((.66+.49*sky+.21*count+.095*sweep+.051*noise)*(.77+.23*shadow)*(.98-.21*fineness));
    const double lightness=.19+.24*tint+.45*edge+.44*flash+.105*sky-.23*border-.074*low;
    int ch=density(lightness,noise);
    if(edge>.68&&border<.46&&flash<.23){
      bool turn=side>0;
      ch=abs(dy)<.17?code(turn?'(' : ')'):code((dy>0)==turn?'/':'\\');
      if(noise>.71)ch=code(turn?'{':'}');
    }else if(border>.52)ch=code(noise>.51?':':'.');
    else if(flash>.56&&inner>.46)ch=code(noise>.49?'#':'@');
    return {color,ch};
  }
  Pigment paint(double u,double v,int surface,double r)const{
    const auto& p=dyes[kind];
    if(surface==skinRight||surface==skinLeft)return plate(u,v,surface==skinRight?1:-1,r);
    if(surface==iris){
      double z=sqrt(u*u+v*v);
      Vec rim=kind==silver?Vec{189,220,225}:kind==red?Vec{243,83,38}:Vec{238,169,46};
      Vec a=lerp(Vec{6,8,14},Vec{36,38,43},clip(v*.63));
      if(z>.60)a=lerp(a,rim,(.59+.38*clip(.42-.58*v))*fade(.59,.68,z));
      a=lerp(a,Vec{250,233,177},.73*band(z,.75,.122)*clip(.48-v*.6+u*.28));
      a=lerp(a,p.shadow,fade(.87,.99,z));
      double pin=arcLight(u+.245,.27)*arcLight(v-.387,.28);
      a=lerp(a,Vec{255,248,233},clip(2.46*pin));
      return {a,pin>.16?code('@'):z<.65?code('o'):z>.88?code('.'):code('O')};
    }
    if(surface==lip)return {lerp(p.shadow,p.field,.18),code('-')};
    if(surface==whisker)return {lerp(p.lustre,p.shine,.45+u*.49),code(r>.5?'+':'=')};
    const bool sl=kind==silver;
    const double count=surface==tailFin?17:surface==wing?11:surface==pelvic?8:
                 surface==backFin?(sl?45:20):(sl?54:27);
    double rib=fractD(u*count+.16*sin(6*u+v+.33*m.time))- .5;
    double ray=fade(.30,.042,abs(rib));
    double swish=.5+.5*sin(u*9.2+1.2*v-.9*m.time+.42*m.beat);
    double line=arcLight(v-.924,.06),rim=fade(.84,.99,v);
    double shade=.57+.24*swish+.21*v+.28*ray;
    double light=clip(.5*ray+.23*swish+.14*v+.17*line);
    Vec color=lerp(p.fin,p.ray,light);
    if(surface==wing){
      color=lerp(color,p.lustre,.22+.60*fade(.46,.06,u));
      color=lerp(color,p.shine,.74*fade(.16,.015,u));
      shade+=.11;
    }
    if(sl){
      color=lerp(color,{235,164,131},clip(rim*.61+.16*line));
      color=lerp(color,p.shine,.35*ray);
    }else if(surface==backFin)color=lerp(color,p.lustre,.17*swish+.21*line);
    color=lerp(color,p.shine,.36*line);
    color=color*(shade*(.93+.08*r)*(.84+.16*fade(.0,.21,v)));
    double tone=.20+.22*swish+.39*ray+.14*line+.16*rim;
    int ch=density(tone,r);
    if(ray>.67)ch=surface==tailFin?code(r>.35?'X':'='):code(r>.56?'#':'|');
    else if(ray<.18)ch=r>.37?code('~'):code('-');
    if(v>.92)ch=code(r>.29?'*':'+');
    return {color,ch};
  }
  void toneCell(int k,int ch,Vec c,double v){
    cells[4*k]=uint8_t(ch);
    cells[4*k+1]=byte(c.x*v);cells[4*k+2]=byte(c.y*v);cells[4*k+3]=byte(c.z*v);
  }
  #include "Glass.inc"
  const uint8_t* render(bool includeFish=true){
    for(int k=0;k<N;k++){occupied[k]=0;for(int c=0;c<4;c++) cells[k*4+c]=0;}
    pose();reflections();
    GlassLight daylight;lightGlass(daylight);
    if(includeFish){trunk();fins();face();}
    xmin=W;xmax=-1;ymin=H;ymax=-1;present=0;
    for(int j=0;j<H;j++)for(int i=0,k=j*W;i<W;i++,k++){
      if(!occupied[k])continue;
      int start=i*MX+j*MY*wx;
      int n=0,material=0,count=0;double u=0,v=0;
      const double r=grainAt(k+14);
      for(int y=0;y<MY;y++)for(int x=0;x<MX;x++){
        const auto&f=frag[start+wx*y+x];if(f.z<-6)continue;
        if(!material||f.material>material){material=f.material;count=0;u=0;v=0;}
        if(material==f.material){u+=f.u;v+=f.v;count++;}
        n++;
      }
      if(n==0||!count)continue;
      auto p=paint(u/count,v/count,material,r);
      double coverage=clip(1.35*n/(MX*MY));
      if(material==whisker)coverage=max(.53,coverage);
      toneCell(k,p.code,litFish(p.rgb,daylight,i,j,v/count,material),coverage);
      present++;
      if(i<xmin)xmin=i;if(i>xmax)xmax=i;if(j<ymin)ymin=j;if(j>ymax)ymax=j;
    }
    glass(daylight);
    return cells;
  }
