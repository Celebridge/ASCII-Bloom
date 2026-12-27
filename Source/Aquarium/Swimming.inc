  // Stock codes: neon, pencil, apricot, blue emperor, golden/rainbow
  // Congo, displaying blue-eye, panda, violet, stream minnow.
  void seedTank(){
    if(habitatID==haoliang){seedTetras();return;}
    number=0;seed=83025u+habitatID*813u;
    auto add=[&](int type,int amount,double len,double band,double height){
      for(int i=0;i<amount;i++){
        auto &f=shoal[number];f=Fish{};
        f.id=number;f.type=type;f.group=type;
        f.L=len*(.87+.26*random());f.bias=tau*random();f.lane=2*random()-1;
        f.tempo=random();f.mass=random();f.beat=tau*random();f.v=.115+.044*f.tempo;
        double best=-1;
        for(int m=0;m<70;m++){
          double x=(random()-.5)*(habitatID==garden?.95:1.42);
          double z=(random()-.47)*.68;
          double y=band+height*(random()-.5)+.053*sin(5.75*x+.5*type);
          if(type==6)y=min(.307,y);
          // Leave the upper lanes open for the displaying pair.
          if(habitatID!=creek && type!=6 && y*eye/(eye-z)>.184)y-=.157;
          if(abs(x)*eye/(eye-z)>.718||y*eye/(eye-z)>.360)continue;
          double gap=2;
          for(int b=0;b<number;b++){
            const auto&o=shoal[b];
            double d=sq(x*eye/(eye-z)-o.x*eye/(eye-o.z))+sq(2.5*(y*eye/(eye-z)-o.y*eye/(eye-o.z)));
            gap=min(gap,d);
          }
          if(gap>best){best=gap;f.x=x;f.y=y;f.z=z;}
          if(gap>.021)break;
        }
        const bool left=habitatID==creek ? i%6!=1 : (type==1||type==3||i%6==5);
        f.yaw=(left?pi:0)+(random()-.5)*.66;f.tilt=(random()-.5)*.31;
        f.ux=cos(f.yaw)*cos(f.tilt);f.uy=sin(f.tilt);f.uz=sin(f.yaw)*cos(f.tilt);
        number++;
      }
    };
    if(habitatID==old){
      add(0,12,.097,-.021,.319);add(1,3,.107,.131,.185);
      add(2,2,.100,.07,.23);add(3,4,.108,.025,.265);
      add(4,3,.137,.064,.27);add(5,2,.137,.051,.25);
      add(6,2,.089,.235,.098);
    }else if(habitatID==creek){
      add(9,26,.119,.001,.39);add(1,6,.117,.167,.218);
    }else{
      add(0,18,.091,.026,.354);add(3,4,.110,.073,.21);
      add(6,3,.081,.237,.12);add(4,2,.121,.055,.217);
    }
  }
  void step(double dt){
    const bool shoaling=habitatID==haoliang;
    const double eye=shoaling?1.52:aquarium::eye,centre=shoaling?.457:aquarium::centre;
    time+=dt;
    const double freshet=surge();
    extraFlow+=dt*1.88*freshet;
    shy=max(0,shy-dt*.245);
    retreat+=(fade(.06,.59,shy)-retreat)*min(1,dt*(shy>.58?5.15:1.9));
    while(wakes.size() && time-wakes[0].born>1.35)wakes.pop_front();
    pnt.age+=dt;
    const double last=wakes.size()?time-wakes[wakes.size()-1].born:10;
    pnt.force+=((pnt.active&&last>.7?1-fade(3.5,7.5,pnt.age):0)-pnt.force)*min(1,dt*4);
    const double current=sin(.42*time),stream=sin(.283*time+.2);
    const double cloud=sin(time*.182+.65)+.17*sin(time*.553+.432);
    // Use a little screen-space separation as well as 3D collision
    // avoidance, especially when one school passes another in depth.
    double Xs[capacity],Ys[capacity],sizes[capacity];
    if(!shoaling)for(int i=0;i<number;i++){
      const auto&f=shoal[i];double ahead=.28*f.v;
      double proj=eye/(eye-f.z-f.uz*ahead);
      Xs[i]=(f.x+ahead*f.ux)*proj; Ys[i]=(f.y+ahead*f.uy)*proj;
      sizes[i]=f.L*proj*(.33+.27*abs(f.ux));
    }
    for(int ia=0;ia<number;ia++){auto &a=shoal[ia];
      double screenX=0,screenY=0;
      double ax=0,ay=0,az=0,cx=0,cy=0,cz=0,rx=0,ry=0,rz=0,w=0;
      for(int ib=0;ib<number;ib++){auto &b=shoal[ib];
        if(&a==&b)continue;
        const double x=b.x-a.x,y=b.y-a.y,z=b.z-a.z,d=x*x+1.42*y*y+.89*z*z;
        if(!shoaling){
          const double dx=Xs[ia]-Xs[ib],dy=Ys[ia]-Ys[ib];
          const double visible=(habitatID==garden?1.25:1.06)*(sizes[ia]+sizes[ib]);
          double gap2=dx*dx+4.38*dy*dy;
          if(gap2<visible*visible){
            const double gap=sqrt(.000012+gap2);
            const double avoid=(1.-gap/visible)/gap;
            screenX+=dx*avoid;screenY+=2.26*dy*avoid;
          }
        }
        if(d>.134)continue;
        const double side=x*a.ux+y*a.uy+z*a.uz;
        const double v=(1-d/.134)*(side<-.06?.43:1)*(a.type==b.type?1:.145);
        const double align=v*(.4+.6*max(0,a.ux*b.ux+a.uy*b.uy+a.uz*b.uz));
        ax+=b.ux*align;ay+=b.uy*align;az+=b.uz*align;
        cx+=x*v;cy+=y*v;cz+=z*v;w+=v;
        const double rr=(a.L+b.L)*(shoaling?.53:.59);
        const double sideDist=max(.000001,d-.53*side*side+.65*y*y);
        if(sideDist<rr*rr){
          const double power=(1-sqrt(sideDist)/rr)/sqrt(sideDist);
          rx-=x*power;ry-=1.40*y*power;rz-=z*power;
        }
      }
      const double inv=1/max(.55,w),u=(a.x-.032*stream)/.68,
            v=(a.z+.066-.064*sin(time*.37+2*a.x)-.056*a.lane)/.465;
      // A slow circulating current bends around the end glass. It is
      // weaker than a nearby moving neighbour and has no fixed rail.
      const double out=1-u*u*u*u-v*v,around=v/sqrt(.087+v*v);
      // A broad eddy meanders across the tank. Its return stroke reaches
      // different depths at different times rather than flipping all fish.
      double sx,sy,sz;
      if(shoaling){
        const double tide=clip(2.32*(cloud-.30*a.x-.35*a.z-.39*a.lane),-1,1);
        const double flowX=around*tide+.37*u*abs(u)*out+.72*sin(time*.59+a.z)+.12*stream;
        const double flowZ=-u*(.20+.88*u*u)*tide+.71*v*out+.24*cos(.704*time+a.x*3.1);
        const double wave=.109*sin(a.x*3.45+time*.49+a.z*3.05)+.034*current+.042*stream;
        const double yGoal=.018+wave+.173*a.lane-.131*a.z+.037*cos(.74*time+a.bias);
        sx=.71*a.ux+.79*flowX+.98*ax*inv+2.95*cx*inv+3.7*rx+.171*sin(.79*time+a.bias)+.071*stream;
        sy=.44*a.uy+.69*ay*inv+.87*cy*inv+2.66*ry+3.62*(yGoal-a.y)+.174*sin(1.12*time+a.bias)+.102*sin(.66*time+2.5*a.x);
        sz=.68*a.uz+.85*flowZ+.93*az*inv+2.61*cz*inv+3.65*rz+.156*sin(.54*time+a.bias*1.78)+.07*current;
      }else{
        const double q=sin(time*.435+a.group*2.1+.36*a.bias);
        const double tide=clip(2.16*(cloud-.30*a.x-.35*a.z-.39*a.lane+.43*q),-1,1);
        double flowX=around*tide+.39*u*abs(u)*out+.52*sin(time*.42+a.z+a.group*2.5)+.16*stream;
        double flowZ=-u*(.20+1.08*u*u)*tide+.71*v*out+.20*cos(.482*time+a.x*2.9);
        const double wave=.083*sin(a.x*3.45+time*.54+a.z*2.2)+.04*current+.03*stream;
        const double yGoal=(a.type==6?.257:a.type==1?.149:(a.type==4||a.type==5)?.055:a.type==3?.027:-.04)+wave*(a.type==6?.33:a.type==1?.65:1)+(a.type==6?.052:.133)*a.lane-.082*a.z+.04*cos(.60*time+a.bias);
        sx=.74*a.ux+.71*flowX+1.13*ax*inv+2.61*cx*inv+3.45*rx
              +.195*sin(.82*time+a.bias)+.078*stream;
        sy=.53*a.uy+.82*ay*inv+1.18*cy*inv+2.4*ry+3.8*(yGoal-a.y)
              +.245*sin(1.12*time+a.bias)+.104*sin(.66*time+2.5*a.x);
        sz=.78*a.uz+.81*flowZ+.98*az*inv+2.52*cz*inv+3.65*rz
              +.196*sin(.54*time+a.bias*1.78)+.10*current;
        sx+=(habitatID==garden?1.10:.82)*screenX; sy+=1.28*screenY;
        if(habitatID!=creek){
          // Other fish yield to the two big fans, without clamping their
          // depth or teleporting them as they glide past the waterline.
          double alongside=fade(.58,.245,abs(Xs[ia]));
          double stage=fade(.59,.916,cos(time*.239-.79));
          double d=time-showTime;
          stage=max(stage,fade(.01,1.14,d)*fade(8.7,6.1,d));
          sy-=alongside*(.53+.86*stage)*fade(.083,.197,Ys[ia]);
          if(a.type==6)sx+=signum(a.x)*.76*alongside*stage;
        }
        if(habitatID==creek){
          // Push into the current, rest behind boulders, then rejoin the shoal.
          double rush=.26+.31*sq(clip(sin(.398*time-.52)))+.91*freshet;
          double pool=fade(.52,.72,Xs[ia])*fade(.075,-.118,Ys[ia]);
          sx-=rush*(1.-.88*pool)*fade(-.72,-.33,a.x);
          if(a.x<-.41)sz+=1.14*sin(time*.53+1.3*a.lane);
          sx+=1.29*fade(-.38,-.63,a.x);
        }
        if(habitatID==garden){
          sy+=1.51*fade(.03,-.20,a.y)*fade(.25,.53,abs(a.x));
          sx-=signum(a.x)*.64*fade(.25,.56,abs(a.x));
        }
      }
      const double ahead=.086+.25*a.v;
      const double px=a.x+ahead*a.ux,py=a.y+ahead*a.uy,pz=a.z+ahead*a.uz;
      const double bounds=shoaling?.748-.43*max(0,pz-.08):.750-.47*max(0,pz-.01);
      sx-=signum(px)*3.7*fade(bounds-.145,bounds+.035,abs(px));
      sy+=3.6*(fade(-.205,-.355,py)-fade(.222,.375,py));
      sz+=3.94*(fade(-.468,-.642,pz)-fade(.362,.536,pz));
      // Driftwood arches away from us toward the bank. Fish can pass
      // behind its crest or through the gap, or turn into the foreground.
      const double proj=eye/(eye-pz),X=.5+px*proj/ar,Y=centre-py*proj;
      if(shoaling){
        const double left=fade(.32,.06,X)*fade(.48,.80,Y),right=fade(.70,.92,X)*fade(.52,.82,Y);
        sy+=1.85*(left+right);sx+=left-right;sz+=.64*(left+right);
      }else{
        const double root=fade(.34,.54,X)*(1-fade(.72,.82,X))*fade(.415,.673,Y);
        const double flanks=fade(.18,.014,X)*fade(.59,.80,Y)+fade(.746,.9,X)*fade(.35,.68,Y);
        const double avoid=root*(1-fade(.0,.255,pz));
        if(habitatID==old){
        sy+=1.05*avoid+.71*flanks;
        sx-=.4*flanks;
        sz+=(pz>-.2?2.32:-.94)*avoid+.93*flanks;
        }else if(habitatID==creek){
           sy+=2.4*fade(.54,.72,Y)+1.44*fade(.68,.90,X)*fade(.30,.52,Y);
        }
        if(a.type==6)sy+=2.21*fade(.266,.38,Y);
        sy+=4.3*fade(.675,.806,Y)-3.41*fade(.116,.021,Y);
      }
      double hurry=0;
      if(pnt.force>.001){
        const double proj=eye/(eye-a.z);
        const double dx=(pnt.x-.5)*ar-a.x*proj,dy=centre-pnt.y-a.y*proj;
        const double dist=sqrt(dx*dx+dy*dy),attention=pnt.force*fade(.66,.13,dist)*(.19+1.02*a.mass*a.mass);
        const double seek=attention*min(7.4,2.95/max(.05,dist))*fade(.044,.156,dist);
        sx=sx*(1-attention*.29)+seek*dx;sy+=seek*.84*dy;sz+=1.1*attention*(.315-a.z);
        hurry=.21*attention;
      }
      double alarm=0;
      for(const auto&q:wakes){
        const double age=time-q.born,mag=eye/(eye-a.z),dx=a.x*mag-(q.x-.5)*ar,dy=a.y*mag-(centre-q.y);
        const double rad=sqrt(dx*dx+dy*dy+.01*sq(.43-a.z));
        const double impulse=q.strength*fade(.61,.04,rad)*fade(0,.10,age-rad*.32)*(1-fade(.17,.92,age));
        const double force=5.4*impulse/max(.04,rad);
        sx+=dx*force;sy+=dy*force*.74;sz-=impulse*1.9;
        alarm=max(alarm,impulse);
      }
      a.panic=max(alarm,a.panic*exp(-dt*2.3));
      const double cruise=reef?reef->steer(a,sx,sy,sz):1.;
      a.fx=sx;a.fy=sy;a.fz=sz;
      if(shoaling){
        a.energy=cruise*(.105+.085*a.tempo+.027*(1+sin(a.bias+time*1.54))+.045*hurry+.25*a.panic);
        continue;
      }
      const double surge=pow(.5+.5*sin(time*2.1+a.bias+.72*cos(time*1.11+a.group)),4);
      a.energy=(.071+.061*a.tempo+.067*surge)*(a.type==1?.8:1)+.055*hurry+.235*a.panic;
    }
    for(int ia=0;ia<number;ia++){auto &a=shoal[ia];
      const double delta=atan2(a.fz,a.fx)-a.yaw;
      const double maxTurn=shoaling?2.35+.63*a.tempo+3.13*a.panic:2.61+.71*a.tempo+3.31*a.panic;
      double angle=atan2(sin(delta),cos(delta));
      if(abs(angle)>2.55 && abs(a.turn)>.64)angle=abs(angle)*signum(a.turn);
      const double target=clip(angle*3.7,-maxTurn,maxTurn);
      a.turn+=(target-a.turn)*min(1,dt*(7.4+6*a.panic));
      const double pitch=clip(atan2(a.fy,sqrt(a.fx*a.fx+a.fz*a.fz)),-.59,.59);
      a.tilt+=clip((pitch-a.tilt)*4,-1.7,1.7)*dt;
      a.yaw+=dt*a.turn;
      const double bank=clip(-a.turn*.29,-.72,.72)+.103*sin(time*2.10+a.bias)+.061*sin(time*1.87+4*a.x);
      a.roll+=(bank-a.roll)*min(1,dt*5.7);
      a.ux=cos(a.yaw)*cos(a.tilt);a.uz=sin(a.yaw)*cos(a.tilt);a.uy=sin(a.tilt);
      const double speed=a.energy*(1-.17*min(1,abs(a.turn)*.46));
      a.v+=(speed-a.v)*min(1,dt*(reef&&speed<a.v?7.4:3.85));
      const double drift=habitatID==creek?(.047+.077*freshet+.018*sin(time+4*a.y))*fade(.70,.39,a.x):0.;
      a.x=clip(a.x+(shoaling?dt*a.ux*a.v:dt*(a.ux*a.v+drift)),-.82,.82);
      a.y=clip(a.y+dt*a.uy*a.v,-.36,.38);
      a.z=clip(a.z+dt*a.uz*a.v,-.655,.554);
      a.beat+=dt*tau*(1.17+min(3,a.v/a.L)*.72+.45*a.panic+.12*sin(a.bias+time*2.13));
    }
  }
