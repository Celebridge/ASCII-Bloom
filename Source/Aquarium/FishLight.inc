  struct FishLight {
    RiverLight::Dir key,half,view;
    double sun,gain;
  };
  static constexpr int finInk=128,plainInk=255;
  float vertexSheen[1400],vertexHue[1400];

  static RiverLight::Dir unitDirection(RiverLight::Dir q){
    const double scale=1/sqrt(sq(q.x)+sq(q.y)+sq(q.z));
    return {q.x*scale,q.y*scale,q.z*scale};
  }
  static double toward(RiverLight::Dir a,RiverLight::Dir b){
    return a.x*b.x+a.y*b.y+a.z*b.z;
  }
  FishLight fishLight(const Fish& f)const{
    const double mag=exhibitEye/(exhibitEye-f.z);
    const double x=.5+f.x*mag/ar,y=centre-f.y*mag;
    double sun=.32*fade(.98,.16,y),skew=0;
    if(optics){
      // Integrate across the shoulder of the fish. The narrowest ripples
      // resolve in the water, while the larger shafts illuminate the scales.
      const double radius=.010+f.L*mag*.15;
      const auto at=[&](double dx,double dy){return RiverLight::scale(optics->shafts.at(x+dx,y+dy));};
      const double left=at(-radius,0),right=at(radius,0);
      sun=.49*at(0,0)+.19*(left+right)+.13*at(0,-radius*.86);
      skew=right-left;
      sun=clip(.10*fade(.92,.14,y)+1.13*sun);
    }
    const bool isPelagic=pelagic(f.type);
    const auto key=unitDirection({(sunny(layout)?-.46:.42)+.35*skew,
                                  isPelagic?.80:.86,isPelagic?.41:.32});
    const auto view=unitDirection({-f.x,-f.y,exhibitEye-f.z});
    const auto half=unitDirection({key.x+view.x,key.y+view.y,key.z+view.z});
    const double gain=isPelagic ? (.57+.52*clip(.53+.93*f.z))*(.86+.47*sun) :
      (.87+.20*fade(-.58,.50,f.z))*(1.04+.32*sun);
    return {key,half,view,sun,gain};
  }
  struct ScaleFinish { double reflection,facet,belly; };
  static ScaleFinish scaleFinish(int type){
    switch(type){
    case 0: case 5: case 22: case 29: return {1.15,1.,1.};
    case 4: case 11: case 12: case 15: case 18: case 30: return {1.0,.85,1.};
    case 6: case 13: case 14: case 17: case 20: case 23: case 24: return {.86,.70,.80};
    case 7: case 8: return {.31,.39,.44};
    case 19: case 21: case 25: case 26: case 27: return {.52,.43,.65};
    case 31: return {.39,.14,.25};
    case 50: return {1.44,1.20,1.08};
    case 51: return {1.17,.97,.87};
    default: return {.70,.63,.83};
    }
  }
  struct ScaleNormal {
    double keyUp,keySide,keyForward,halfUp,halfSide,halfForward,viewUp,viewSide,viewForward;
  };
  ScaleNormal scaleNormal(const FishLight& light,int station)const{
    const RiverLight::Dir up{upX,upY,upZ},side{sideX[station],sideY[station],sideZ[station]};
    const RiverLight::Dir forward{up.y*side.z-up.z*side.y,up.z*side.x-up.x*side.z,up.x*side.y-up.y*side.x};
    return {toward(light.key,up),toward(light.key,side),toward(light.key,forward),
      toward(light.half,up),toward(light.half,side),toward(light.half,forward),
      toward(light.view,up),toward(light.view,side),toward(light.view,forward)};
  }
  template<bool pelagicFinish=false> void litScale(const FishLight& light,const ScaleNormal& direction,ScaleFinish finish,
                double s,double h,double r,double u,double v,double taper,double detail,
                int station,int arc){
    // Elliptical cross-section and its longitudinal taper form the normal.
    const double len=1/sqrt(sq(u)+sq(v)+sq(taper));
    const double diffuse=clip((u*direction.keyUp+v*direction.keySide+taper*direction.keyForward)*len);
    const double reflected=clip((u*direction.halfUp+v*direction.halfSide+taper*direction.halfForward)*len);
    const double view=clip((u*direction.viewUp+v*direction.viewSide+taper*direction.viewForward)*len);
    const double dorsal=clip(u*len);
    const double belly=clip(-u*len*1.5);
    const double plate=fade(.04,.18,s)*fade(.84,.63,s);
    // Offset neighboring facets on the flank. Their strength is attached to
    // the geometry and does not change until its angle to the light changes.
    const double facet=((station*5+arc*3)%7)/6.;
    const double scale=finish.facet*plate*(facet-.5);
    const double shine=sq(sq(reflected));
    if constexpr(pelagicFinish){
      // These mirror scales carry a passing highlight over a cooler, darker
      // flank. The moving normal and half angle choose which scales light up.
      const double shoulder=s-.275-.16*direction.halfForward;
      const double cheek=s-.146-.075*direction.halfForward;
      const double patch=max(fade(.175,.032,abs(shoulder)),.92*fade(.10,.028,abs(cheek)));
      const double frame=.72+.28*view;
      const double reflection=shine*sq(reflected)*frame*(.36+.64*patch)*(.86+.25*scale);
      const double glint=reflection*(.48+.74*light.sun)*finish.reflection;
      const double scatter=.235+.18*view+.23*diffuse+.12*sq(diffuse)+.096*belly;
      const double surface=scatter+(.21+.30*patch)*glint+.034*scale;
      const int i=world(s,h,r,surface*detail*light.gain);
      vertexSheen[i]=clip(1.65*glint);
      vertexHue[i]=clip(.08+.43*abs(direction.viewSide)+.27*diffuse+.23*reflected);
      return;
    }
    const double lobe=shine*(.28+.72*shine)*(.39+.61*view);
    const double diffuseSheen=lobe*(.40+.92*light.sun)*finish.reflection*
      (.80+.16*plate+.49*scale);
    // The brightest part of the reflection fits between a few rings. The
    // patch travels over the gill plate and shoulder as the fish banks.
    const double head=s-.149-.054*direction.halfForward;
    const double shoulder=s-.333-.091*direction.halfForward;
    const double patch=max(fade(.050,.010,abs(head)),.93*fade(.059,.012,abs(shoulder)));
    const double narrow=sq(sq(shine))*patch*(.34+.66*view);
    const double mirror=narrow*fade(.13,.60,light.sun)*finish.reflection;
    const double sheen=clip(.66*diffuseSheen+1.27*mirror);
    const double chroma=clip(.06+.52*abs(direction.viewSide)+.26*view+.27*diffuse+.14*light.sun);
    // Directional light rounds the shoulder into shadow below the lateral
    // line. The lighter belly also catches a little light off the floor.
    const double bellyLight=.17*finish.belly*belly*(.44+.56*view);
    const double rim=(.046+.094*light.sun)*sq(1-view)*dorsal;
    const double value=.52+.13*view+bellyLight-.11*finish.belly*dorsal+
      (.23+.24*light.sun)*diffuse+.058*scale+rim;
    const int i=world(s,h,r,value*detail*light.gain);
    vertexSheen[i]=sheen;
    vertexHue[i]=chroma;
  }

  struct FishInk {
    double red,green,blue;
  };
  struct WaterLight {
    FishInk scatter,loss;
  };
  static WaterLight waterLight(int habitat){
    if(habitat>=7&&habitat<=9)return {{.066,.305,.349},{.73,.51,.44}};
    if(habitat==20)return {{.052,.273,.417},{.64,.44,.32}};
    if(habitat==21)return {{.071,.333,.409},{.61,.43,.35}};
    if(sunny(habitat))return {{.143,.486,.505},{.46,.39,.32}};
    if(habitat==6)return {{.301,.156,.085},{.56,.66,.76}};
    if(habitat==0)return {{.277,.180,.092},{.54,.63,.72}};
    if(habitat==2)return {{.147,.259,.172},{.64,.54,.67}};
    return {{.071,.235,.300},{.67,.53,.50}};
  }
  static double waterPath(double depth){
    const double length=clip((.55-depth)/1.12);
    return length*(.45+.55*length);
  }
  static FishInk throughWater(FishInk ink,const WaterLight& water,double distance){
    return {mix(ink.red,water.scatter.red,distance*water.loss.red),
            mix(ink.green,water.scatter.green,distance*water.loss.green),
            mix(ink.blue,water.scatter.blue,distance*water.loss.blue)};
  }
  static FishInk reflectedInk(FishInk ink,double sheen,double warmth){
    const double core=fade(.70,.94,sheen);
    return {mix(ink.red,.92+.09*warmth,core),mix(ink.green,.99,core),mix(ink.blue,1.03-.10*warmth,core)};
  }
  static FishInk scaleInk(int dye,double luminance,int light){
    const auto* color=studioInk(dye);
    FishInk ink{color[0]*luminance,color[1]*luminance,color[2]*luminance};
    if(light==plainInk){
      if(dye==4)return {.40*luminance,1.03*luminance,1.26*luminance};
      if(dye==2)return {.91*luminance,.98*luminance,1.04*luminance};
      return ink;
    }
    const double sheen=(light>>4)/14.,hue=(light&15)/15.;
    if(dye==silverStripe){
      const double pearl=fade(.35,.85,hue);
      return {(.69+.59*pearl+.24*sheen)*luminance,(.92+.27*pearl+.20*sheen)*luminance,
        (1.13-.50*pearl+.19*sheen)*luminance};
    }
    if(dye>=scadBack){
      const double shine=sheen*luminance;
      if(dye==fusilierGold || dye==fusilierGoldRay || dye==scadGold)
        return {ink.red+.35*shine,ink.green+.34*shine,ink.blue+.13*shine};
      if(dye==fusilierDorsal || dye==fusilierSide || dye==fusilierBelly){
        const auto* gold=studioInk(fusilierGold);
        return {mix(ink.red,gold[0]*luminance,hue)+mix(1.07,.44,hue)*shine,
                mix(ink.green,gold[1]*luminance,hue)+mix(1.19,.41,hue)*shine,
                mix(ink.blue,gold[2]*luminance,hue)+mix(1.29,.13,hue)*shine};
      }
      if(dye==scadSilver){
        const double flare=(.78+.53*hue)*shine;
        return {.86*ink.red+(1.16+.08*hue)*flare,.92*ink.green+1.21*flare,ink.blue+1.26*flare};
      }
    }
    if(dye==4 || dye==10 || dye==31){
      // Structural blue and green trade strength at grazing and broadside.
      // The red pigment remains in its own stripe.
      const double pink=fade(.67,.27,hue);
      const double r=.10+.37*pink+.22*sq(hue),g=.23+1.10*hue,b=1.30-.16*hue;
      return reflectedInk({(r+.24*sheen)*luminance,(g+.48*sheen)*luminance,(b+.20*sheen)*luminance},sheen,0.);
    }
    if(dye==mint || dye==turquoise || dye==emerald || dye==lagoon){
      const double shifted=fade(.30,.84,hue);
      ink.green*=.62+.55*shifted;
      ink.blue*=1.39-.73*shifted;
    }else if(dye==electricBlue || dye==marineBlue || dye==16 || dye==23){
      ink.green*=.72+.67*hue;
      ink.blue*=1.16-.30*hue;
    }
    const double albedo=max(color[0],color[1],color[2]);
    const double silver=sheen*luminance*fade(.19,.85,albedo)*1.06;
    const double warmth=clip(color[0]-color[2]);
    ink={ink.red+silver*(.80+.21*warmth+.14*hue),ink.green+silver*(.89+.14*hue),ink.blue+silver*(1.07-.17*warmth)};
    return dye==silverSkin?ink:reflectedInk(ink,sheen,warmth);
  }

  static double finOpacity(int dye,double value){
    if(dye==3 || dye==7 || dye==inkSkin || dye==navy)return .93;
    if(dye==glassGill || dye==glassLine)return .20+.37*clip(value);
    if(dye==2)return .28+.46*clip(value);
    if(dye==silver || dye==paleFin)return .26+.47*clip(value);
    if(dye==scadFin)return .37+.42*clip(value);
    if(dye==fusilierGold || dye==fusilierGoldRay)return .73+.22*clip(value);
    return .54+.34*clip(value);
  }

  template<bool reef=false> void studioFishInk(){
    const double warmth=layout==6?.047:layout>=7&&layout<=9?-.042:0.;
    const auto light=waterLight(layout);
    for(int j=0;j<H;j++)for(int i=0,k=j*W;i<W;i++,k++){
      if(!occupied[k])continue;
      // Uncovered fish samples are cleared to -6, while the deep river
      // background can be at -10. Never read the previous frame's ink
      // from those empty samples, even inside a partially covered cell.
      const double floor=std::max(-6.f,waterDepth[k]);
      const bool solidReef=reef && floor>-.50f;
      const int pixel=3*k;
      // Keep the veil water-coloured even in front of rock or plants.
      const double openWater=fade(-.28,-.91,floor);
      auto water=light;
      water.scatter.red=mix(light.scatter.red,rgb[pixel],.34*openWater);
      water.scatter.green=mix(light.scatter.green,rgb[pixel+1],.34*openWater);
      water.scatter.blue=mix(light.scatter.blue,rgb[pixel+2],.34*openWater);
      const int sample=i*MX+j*MY*wx;
      double count=0,opacity=0,red=0,green=0,blue=0,dark=0,eyes=0,membranes=0,bands=0,foil=0,shine=0,mirror=0,depth=0;
      for(int v=0;v<MY;v++)for(int u=0;u<MX;u++){
        const int at=sample+v*wx+u;
        if(zz[at]<=floor)continue;
        const int id=mat[at]&~finInk,lit=glimmer[at];
        const double value=lum[at];
        const bool membrane=(mat[at]&finInk)!=0;
        const double distance=waterPath(zz[at]);
        const double contact=solidReef?1.:.73+.27*fade(0.,.026,zz[at]-floor);
        const double alpha=(membrane?finOpacity(id,value):1.)*contact;
        const auto ink=throughWater(scaleInk(id,value,lit),water,distance);
        count++;
        opacity+=alpha;
        red+=alpha*ink.red;green+=alpha*ink.green;blue+=alpha*ink.blue;
        eyes+=id==6;
        dark+=id==inkSkin||id==7||id==navy||(id==3&&value<.15);
        membranes+=membrane;
        bands+=id==4||id==10;
        foil+=id==silverStripe;
        shine+=lit==plainInk?0:(lit>>4)/14.*(1-.61*distance);
        depth+=distance;
        if(lit!=plainInk && (lit>>4)>=10 && id!=silverSkin && id!=silverStripe)mirror++;
      }
      if(!count)continue;
      // A solid crossing uses the true visible area of the six depth
      // samples. Its ink stays in place until fish cover most of the cell.
      const double coverage=solidReef?opacity/(MX*MY):clip(count/(MX*MY)*1.19)*opacity/count;
      red*=1.07*(1+warmth)/opacity;green*=1.07/opacity;blue*=1.07*(1-warmth)/opacity;
      const double peak=max(red,green,blue);
      const double ceiling=(.95+.05*fade(.95,1.44,peak))/max(.95,peak);
      rgb[pixel]=mix(rgb[pixel],red*ceiling,coverage);
      rgb[pixel+1]=mix(rgb[pixel+1],green*ceiling,coverage);
      rgb[pixel+2]=mix(rgb[pixel+2],blue*ceiling,coverage);
      if(solidReef && coverage<=.50)continue;
      const double grainValue=grain[k];
      const double far=depth/count;
      if(eyes>=2)symbol[k]=code('o');
      else if(mirror>=.37*count && peak>.83)symbol[k]=pick("+xX%#",.59+.36*grainValue-.14*far);
      else if(dark>=.53*count)symbol[k]=pick(".,:-=~",.16+.30*clip(peak)+.57*grainValue);
      else if(membranes>.60*count)symbol[k]=pick(" .,:;/|vX+",.24+.41*clip(peak)+.35*grainValue);
      else if(foil>=.36*count)symbol[k]=pick("=~+vX%#",.25+.47*clip(peak)+.22*grainValue);
      else if(bands>=.57*count)symbol[k]=pick("-=~+rx#",.24+.48*clip(peak)+.24*grainValue);
      else symbol[k]=pick(ramp,.11+.56*clip(peak)+.29*grainValue+.06*shine/count-.075*far);
    }
  }
