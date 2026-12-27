  struct GlassColumn {
    double x,side,corner,drift,water,line,crest,cosine,sine,seam;
  };
  struct GlassRow {
    double y,depth,decay,ceiling,shallow;
    double main,fill,edge,invMain,invFill,invEdge;
    double cosine,sine,reflection;
  };
  struct GlassLight {
    GlassColumn columns[W];
    GlassRow rows[H];
  };
  struct GlassShaft {double warm,cool,silver,ribbon,focus;};

  // One compact phase table serves the water, fish and reflection. Nothing draws
  // an animated polygon on the pane. The light tapers with depth and refraction
  // moves the narrow parts of each shaft by less than a character at a time.
  void lightGlass(GlassLight& light)const{
    const double t=m.time;
    for(int i=0;i<W;i++){
      const double x=(i+.5)/W;
      const double wave=.53*sin(31*x+.62*t)+.29*sin(61*x-.81*t)+.18*cos(101*x+t*.52);
      const double tide=sin(16*x-.53*t)*.0036+wave*.0021;
      const double incidence=.46*arcLight(x-.253,.39)+.19*arcLight(x-.694,.46);
      const double phase=71*x+.98*sin(24*x+.48*t)+1.68*wave-t*.91;
      const double corner=.48*arcLight(x-.025,.24)+.71*arcLight(x-.976,.26);
      light.columns[i]={x,clip(1.-sq((x-.492)*1.73)),corner,wave,.060+tide,
          .65+.34*wave,incidence,cos(phase),sin(phase),.809+.014*sq((x-.5)*2.)};
    }
    for(int j=0;j<H;j++){
      const double y=(j+.5)/H;
      const double d=clip((y-.057)/.77);
      const double bend=.0064*sin(9.8*y+t*.66)+.0044*sin(20*y-t*.71);
      const double phase=98*y+1.16*sin(29*y-.70*t)+t*.63;
      light.rows[j]={y,d,1.-.57*d-.11*d*d,1.-fade(.052,.28,y),
          1.-fade(.12,.51,y),
          .225+.305*d+bend,.655+.089*d-.64*bend,.920-.094*d+.57*bend,
          1./(.085+.116*d),1./(.075+.085*d),1./(.058+.071*d),
          cos(phase),sin(phase),sin(18*y+.82*t)};
    }
  }

  static inline double spread(double x){
    const double e=1.+x*x;
    return 1./(e*e);
  }

  static inline GlassShaft glassShaft(const GlassColumn& c,const GlassRow& r){
    const double wobble=.0048*c.drift*(.22+.78*r.depth);
    const double q=(c.x-r.main-wobble)*r.invMain;
    const double v=(c.x-r.fill+.72*wobble)*r.invFill;
    const double warm=spread(q);
    const double cool=spread(v);
    const double silver=spread((c.x-r.edge-wobble)*r.invEdge);
    const double refraction=.50+.50*(c.cosine*r.cosine-c.sine*r.sine);
    const double fold=spread(3.8*(q+.27+.15*c.drift))+
        .42*spread(5.0*(q-.30+.17*c.drift))+
        .55*spread(4.1*(v-.18-.13*c.drift));
    const double ribbon=fold*(.58+.42*refraction)*(.59+.41*c.line);
    const double focus=spread(2.14*(q+.13-.06*c.drift));
    return {warm,cool,silver,ribbon,focus};
  }

  struct GlassSample {
    Vec ink;
    double suspended, join, braid, ripple;
  };

  GlassSample sampleGlassLight(const GlassColumn& a,const GlassRow& r,double base,
                              double surfaceEcho,double rays)const{
    const double y=r.y,depth=y-a.seam;
    const auto shaft=glassShaft(a,r);
    const double glow=shaft.warm*.70+shaft.cool*.47+shaft.silver*.20;
    const double corner=a.corner*(.30+.45*r.shallow+.21*r.ceiling);
    const double sun=shaft.focus*r.shallow*rays;
    GlassSample sample{
        Vec{71,102,119}*(base*(.85+.15*a.side))+
        Vec{33,43,42}*(a.side*(.52+.34*r.ceiling))+
        Vec{61,91,105}*corner+
        Vec{76,95,88}*(shaft.warm*rays)+
        Vec{53,82,94}*(shaft.cool*rays*.76)+
        Vec{57,81,91}*(shaft.silver*rays*.48)+
        Vec{65,82,76}*(shaft.ribbon*rays*(.38+.29*r.ceiling))+
        Vec{70,82,73}*sun,
        glow*(.53+.47*r.decay)+.32*sun,0,0,0};
    if(y<.204){
      const double h=y-a.water;
      sample.join=band(h,0,.010)*(.37+a.crest+.15*a.drift);
      const double sheet=arcLight(h-.026-.011*a.drift,.069);
      const double ripple=.50+.50*(a.cosine*r.cosine+a.sine*r.sine);
      sample.braid=sheet*(.32+.68*ripple)*(.22+.89*a.crest);
      const double reflection=sample.join*(.61+.42*a.crest)+sample.braid*.47;
      sample.ink=sample.ink+Vec{63,83,80}*reflection+Vec{42,61,65}*(surfaceEcho*a.crest*.69);
      sample.ink=sample.ink*(.78+.15*a.line+(.22-.15*a.line)*fade(-.016,-.008,h));
    }
    if(depth>-.014){
      const double z=clip(depth/.182);
      const double joint=band(depth,.0004,.006);
      const double floorX=a.x+.011*a.drift*z;
      const double pool=spread((floorX-.488-.045*z)/(.178+.067*z));
      const double spill=spread((floorX-.749+.028*z)/(.117+.056*z));
      const double stripes=.50+.50*(a.cosine*r.cosine-a.sine*r.sine);
      const double cross=.50+.50*(a.cosine*r.cosine+a.sine*r.sine);
      sample.ripple=pool*stripes*stripes*(.34+.28*a.line+.34*cross)+
          .39*spill*sq(1.-stripes)*(.51+.49*a.line);
      const Vec floor=Vec{66,93,109}*(.82+.18*a.side-.08*z)+
          Vec{51,64,68}*(pool*(.55+.42*z)+spill*.44)+
          Vec{39,53,51}*(sample.ripple*.81)+Vec{15,31,42}*(a.corner*.79);
      sample.ink=lerp(sample.ink,floor,fade(-.014,.014,depth))+
          Vec{25,41,42}*(joint*(.26+.47*glow));
    }
    const double peak=max(sample.ink.x,max(sample.ink.y,sample.ink.z));
    if(peak>187.){
      const double excess=peak-187.;
      sample.ink=sample.ink*((187.+excess/(1.+excess*.015))/peak);
    }
    return sample;
  }

  // The shafts are smooth, so evaluate their color at span endpoints and walk
  // the interpolant across the row. The meniscus, character accents, and broken
  // fish reflection still follow each cell. The latter reads resolved ink only.
  void glass(const GlassLight& light){
    constexpr int span=9;
    for(int j=0;j<H;j++){
      const auto& r=light.rows[j];
      const double y=r.y;
      const bool surface=y<.204;
      const bool floor=y>.795;
      const double base=1.-.27*fade(.15,.81,y);
      const double echo=1.-fade(.064,.192,y);
      const double rays=fade(.053,.099,y)*r.decay;
      auto left=sampleGlassLight(light.columns[0],r,base,echo,rays);
      for(int begin=0;begin<W;begin+=span){
        const int end=min(begin+span,W);
        const int next=min(end,W-1);
        const double step=1./max(1,next-begin);
        const auto right=sampleGlassLight(light.columns[next],r,base,echo,rays);
        const Vec colorStep=(right.ink-left.ink)*step;
        const double grainStep=(right.suspended-left.suspended)*step;
        const double rippleStep=(right.ripple-left.ripple)*step;
        Vec ground=left.ink;
        double suspended=left.suspended,ripple=left.ripple;
        for(int i=begin,k=j*W+i;i<end;i++,k++,ground=ground+colorStep,
            suspended+=grainStep,ripple+=rippleStep){
          if(occupied[k])continue;
          const auto& a=light.columns[i];
          const double grain=grainAt(k+73);
          Vec c=ground;
          int ch=code(' ');
          if(grain>.9956-.0125*suspended){
            const double pin=grain>.9995 ? .86 : .24+.25*suspended;
            c=c+Vec{24,34,35}*pin;
            ch=code(grain>.99942&&suspended>.49?':':'.');
          }
          if(surface){
            const double h=y-a.water;
            const double join=band(h,0,.010)*(.37+a.crest+.15*a.drift);
            const double mixUp=(i-begin)*step;
            const double braid=mix(left.braid,right.braid,mixUp);
            if(join>.49)ch=code(grain>.73?'~':'-');
            else if(braid>.33&&grain>.45)ch=code(grain>.77?'_':'-');
          }
          if(floor){
            const double depth=y-a.seam;
            const double z=clip(depth/.182);
            const double seam=band(depth,.0004,.006);
            if(seam>.61&&grain>.34)ch=code(grain>.76?'_':'-');
            else if(grain>.9875-.016*ripple&&z>.05)ch=code(grain>.998?'~':'.');
            if(depth>.006 && z<.98){
              const int u=int(i+(.024*W)*z*(.70*a.drift+.42*r.reflection));
              const int v=int(H*(a.seam-2.94*depth+.034*r.reflection+.018*a.drift));
              if(u>=0&&u<W&&v>=0&&v<j){
                const int src=u+W*v;
                if(occupied[src]){
                  const uint8_t* pixel=cells+4*src;
                  const double stripes=.50+.50*(a.cosine*r.cosine-a.sine*r.sine);
                  const double rippled=clip(.65+.26*r.reflection+.23*a.drift+.14*stripes);
                  const double pigment=.191*rippled*fade(.99,.30,z);
                  c=c+Vec{double(pixel[1]),double(pixel[2]),double(pixel[3])}*pigment;
                  if(rippled>.38&&grain>.40)ch=code(grain>.82?'~':'_');
                }
              }
            }
          }
          toneCell(k,ch,c,1.);
        }
        left=right;
      }
    }
  }

  Vec litFish(Vec pigment,const GlassLight& light,int i,int j,double crest,int material)const{
    // Keep the original color and ink of eyes and barbels. The body receives a
    // small broad bounce and a material-dependent shoulder on near-white glints.
    if(material==iris||material==whisker||material==lip)return pigment;
    const auto shaft=glassShaft(light.columns[i],light.rows[j]);
    const bool scale=material==skinLeft||material==skinRight;
    const double key=(.53*shaft.warm+.29*shaft.cool+.14*shaft.ribbon);
    const double face=scale?fade(-.47,.8,crest):.31;
    const double luminance=.24*pigment.x+.65*pigment.y+.11*pigment.z;
    const double bounce=key*(.35+.65*face)*(1.-.78*fade(110.,210.,luminance));
    const Vec tint=kind==red?Vec{16,8,5}:kind==gold?Vec{16,11,7}:Vec{10,13,14};
    Vec c=pigment+tint*bounce;
    const double pearly=fade(136.,234.,luminance);
    const double bright=max(c.x,max(c.y,c.z));
    const double over=max(0.,bright-194.);
    const double shoulder=over/(1.+over*.007);
    const double specular=kind==silver?.77:kind==gold?.53:.28;
    return c*(1.-specular*pearly*(over-shoulder)/max(1.,bright));
  }
