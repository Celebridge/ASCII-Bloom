  void print(const Region &terrain,int exhibit=-1){
    // The keying of the ink is more pronounced than that of the surface.
    // The stream is legible as horizontal lines, the garden as leaf strokes.
    const int id=detail?cove:habitatID;
    const double t=time;
    const double riverT=time+extraFlow;
    const bool creekLight=id==creek;
    const bool gardenLight=id==garden&&(exhibit<0||exhibit==2);
    const bool filtered=optics&&(gardenLight||exhibit>=5);
    const bool forest=exhibit==6, marine=exhibit>=7;
    const double strength=gardenLight?.61:forest?.53:exhibit==8?.75:exhibit==5?.68:exhibit==9?.79:.76;
    const double bright=id==garden?1.45:creekLight?1.31:id==old?1.24:1.13;
    const Region o=plantedBackdrop(terrain);
    const int project=exhibit>=0?exhibit:habitatID;
    lightBox.ensure(project,W,H);
    // A single change in surface slope affects glints, the mottling on
    // the back wall and the sand. Keep the dark gaps between rock shelves.
    RiverLight::Field::Scanline shafts, glass;
    std::array<RiverLight::Column,W> columns;
    std::array<RiverLight::View,(W+1)/2> gardenSurface;
    if(optics)for(int i=0;i<W;i++)columns[i]=optics->column((i+.5)/W);
    const double drift=id==garden?.30:.47;
    // The non-rooted fronds live in the original colour grid. Keep
    // their base on the shelf and sample across the cell, so a slow
    // stroke does not jump an entire column when its direction changes.
    const bool driftFronds=!detail && !plants && (exhibit>=6 && exhibit<=8);
    double wind[W];
    if(driftFronds)for(int i=0;i<W;i++)
        wind[i]=.49*sin((i+.5)/W*14+t*.73);
    for(int j=0;j<H;j++){
      const double y=(j+.5)/H;
      if(optics){optics->shafts.row(shafts,y);optics->glass.row(glass,y);}
      // The garden's surface light is a wash. Two columns can share an
      // optical sample while the individual glyphs keep their own grain.
      if(optics&&(!filtered||gardenLight)&&y<.168)for(int i=0;i<W;i+=2)
        gardenSurface[i/2]=optics->visible(columns[i],y,0.,.5);
      const double penetration=fade(.003,.139,y)*fade(1.13,.04,y)*strength;
      const double wave=sin(y*16.45-t*.97)*.72+.28*cos(y*41.4+t*1.21);
      const double surface=fade(.127,.001,y);
      const double sway=sin(t*1.07+y*8.48)+.50*sin(t*.61-y*15.8);
      const double xshift=(riverT*drift*.115)+wave*.026;
      const double current=windAt(j)+.36*t;
      const double phase2=-67.*xshift+current;
      const double s2=sin(phase2),c2=cos(phase2);
      const double riffle=creekLight?-3.27*riverT+9.61*y+1.82*sin(22.3*y):0.;
      const Site* row=o.sites+j*W;
      std::array<Site,W> shifted;
      if(driftFronds){
        const double anchor=exhibit==7?.84:exhibit==8?(y<.625?.495:.908):.0;
        const double freePart=fade(.015,exhibit==7?.135:.305,abs(y-anchor));
        if(freePart>0){
          const double extent=(exhibit==6?.75:exhibit==8?1.65:1.3)*W/720.;
          // The row sway and column wind sum to at most 1.99. Include
          // another cell for the far end of the interpolation.
          const int limit=int(ceil(1.99*extent*freePart))+1;
          int first=0,last=W;
          while(first<W&&row[first].tag!=2)first++;
          if(first<W){
            while(row[last-1].tag!=2)last--;
            first=std::max(0,first-limit);
            last=std::min(W,last+limit);
            std::copy_n(row,W,shifted.begin());
            for(int i=first;i<last;i++){
              const int tag=row[i].tag;
              if(tag==3||tag==1||tag==4)continue;
              const double sample=clip(i+extent*freePart*(sway+wind[i]),0.,W-1.);
              const int low=int(sample);
              const auto& a=row[low];
              const auto& b=row[std::min(W-1,low+1)];
              if(tag==2||a.tag==2||b.tag==2){
                const double f=sample-low;
                auto& blend=shifted[i];
                blend=f<.5?a:b;
                blend.r=uint8_t(mix(a.r,b.r,f)+.5);
                blend.g=uint8_t(mix(a.g,b.g,f)+.5);
                blend.b=uint8_t(mix(a.b,b.b,f)+.5);
              }
            }
            row=shifted.data();
          }
        }
      }
      const double reflectionFall=fade(.142,.048,y);
      const double baseWater=bright+(id==garden?.061:.037)*wave;
      const double baseSand=bright+.025*wave;
      const double optBright=.29*strength;
      const double optSolid=strength*.28;
      const float scatterR=marine?.32f:forest?1.f:.61f;
      const float scatterG=forest?.64f:.95f;
      const float scatterB=forest?.27f:1.f;
      for(int i=0,k=W*j;i<W;i++,k++){
        const auto& a=row[i];
        const double seed=grain[k];
        const float z=a.depth*.01f;
        waterDepth[k]=z;
        int ch=a.glyph;
        const double x=(i+.5)/W;
        const float tintX=(i+.5f)*((RiverLight::cols-1.f)/W);
        float color[3];
        const auto pigment=[&](double level){
          const double value=level/255.;
          color[0]=a.r*value;color[1]=a.g*value;color[2]=a.b*value;
        };
        if(filtered){
          // The wash and the window use their original sample positions.
          // When both round to the same coordinate they share a refraction.
          const float lightX=x*(RiverLight::cols-1);
          if(!a.tag){
            const double shaft=RiverLight::scale(shafts.at(lightX));
            const double spot=RiverLight::scale(glass.at(lightX));
            double L=bright+(.94*shaft+.32*spot)*penetration;
            if(y<.168){
              const auto face=gardenLight?gardenSurface[i/2]:optics->visible(columns[i],y,seed-.5,seed);
              L+=1.51*face.light*strength;
              if(grainAt(k+91873)<.59*face.reflection*reflectionFall)ch=code(face.crest>.30?'=':'~');
            }
            if(!ch&&seed<.24*shaft*penetration)ch=seed>.033?code(':'):code('.');
            pigment(L);
            const float scatter=.102f*std::max(0.,L-bright);
            color[0]+=scatter*scatterR;
            color[1]+=scatter*scatterG;
            color[2]+=scatter*scatterB;
            float beam=shaft,wall=spot;
            if(lightX!=tintX){
              beam=RiverLight::scale(shafts.at(tintX));
              wall=RiverLight::scale(glass.at(tintX));
            }
            if(!ch&&seed<.058+.061*beam+.052*surface)ch=code(seed>.046?'.':seed>.022?',':':');
            lightBox.tintWater(k,color,beam,wall,seed,y);
          }else if(a.tag==3){
            const double floorZ=clip(.50+.84*z+.016*(seed-.5));
            pigment(bright+optBright*RiverLight::scale(optics->floor.at(x,floorZ)));
            const double sandZ=clip(.54+.79*z+.027*(seed-.5));
            const float sand=RiverLight::scale(optics->floor.at(x,sandZ));
            const float beam=RiverLight::scale(shafts.at(tintX));
            lightBox.tintGround<true>(k,a.tag,color,beam,sand,seed,z);
          }else{
            const double shaft=RiverLight::scale(shafts.at(lightX));
            const double L=bright*(.964+optSolid*shaft);
            pigment(L+(a.tag==2?.067*wave:0.));
            const float beam=lightX==tintX?shaft:RiverLight::scale(shafts.at(tintX));
            lightBox.tintGround<false>(k,a.tag,color,beam,0.f,seed,z);
          }
        }else{
          double L=bright;
          if(creekLight){
            // The baked waterlines carry a moving glint.
            if(!a.tag&&(ch==code('-')||ch==code('~')||ch==code('='))){
              const double pulse=clip(1.68*cos(27.4*x+riffle+.72*seed)-.55);
              const double beam=optics?RiverLight::scale(shafts.at(x*(RiverLight::cols-1))):0.;
              L+=pulse*(.10+.07*beam);
            }
          }else if(!a.tag){
            L=baseWater;
            if(surface>0){
              const double glimmer=waveSine[2][i]*c2+waveCosine[2][i]*s2;
              const double pulse=clip(glimmer*1.65-.57)*surface;
              L+=pulse*.82;
              if(pulse>.36)ch=seed>.62?code('='):code('~');
            }
          }else if(a.tag==3){
            L=baseSand;
          }
          pigment(L);
          const float beam=optics?RiverLight::scale(shafts.at(tintX)):0.f;
          if(!a.tag){
            const float wall=optics?RiverLight::scale(glass.at(tintX)):0.f;
            if(optics){
              if(y<.168){
                const auto face=gardenSurface[i/2];
                float glint=face.light*(creekLight?.23f:.38f);
                color[0]+=.79f*glint;color[1]+=.94f*glint;color[2]+=.88f*glint;
                if(grainAt(k+9517)<.34*face.reflection)ch=code(face.crest>.30?'=':'~');
              }
              if(!ch&&seed<.058+.061*beam+.052*surface)ch=code(seed>.046?'.':seed>.022?',':':');
            }
            lightBox.tintWater(k,color,beam,wall,seed,y);
          }else if(a.tag==3){
            const float sand=optics?RiverLight::scale(optics->floor.at(x,clip(.54+.79*z+.027*(seed-.5)))):0.f;
            lightBox.tintGround<true>(k,a.tag,color,beam,sand,seed,z);
          }else{
            lightBox.tintGround<false>(k,a.tag,color,beam,0.f,seed,z);
          }
        }
        symbol[k]=ch;
        rgb[3*k]=color[0];rgb[3*k+1]=color[1];rgb[3*k+2]=color[2];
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
    rootedFoliage(o,bright*lightBox.leafExposure(),filtered);
  }
  static double windAt(int j){return (hash32(j)&1023)*.012;}
