  // Haoliang: a single species occupies three initial depth bands. The
  // larger fish near the glass have room to bank before the first turn.
  void seedTetras(){
    constexpr double lens=1.52;
    seed=9415;number=0;
    for(int i=0;i<72;i++){
      Fish& f=shoal[i];f={};f.id=i;f.type=10;
      const bool far=i>=72*.73,near=i<7;
      double best=-1;
      for(int trial=0;trial<88;trial++){
        double x=(random()-.5)*(near?.92:far?1.30:1.32)+(far?.01:near?-.006:-.009);
        double z=near?.32+.153*random():far?-.56+.305*random():-.194+.463*random();
        double y=(near?-.088:far?.136:.04)+(.5-random())*(near?.135:far?.201:.312)+.096*x+.047*sin(x*5.6+.8+z);
        double clearance=20;
        for(int j=0;j<i;j++){
          const auto& other=shoal[j];
          double gap=sq((x*lens/(lens-z)-other.x*lens/(lens-other.z))*1.04)+sq((y*lens/(lens-z)-other.y*lens/(lens-other.z))*2.67);
          clearance=min(clearance,gap+.0007*abs(z-other.z));
        }
        if(clearance>best){best=clearance;f.x=x;f.y=y;f.z=z;}
        if(clearance>(near?.05:far?.010:.019))break;
      }
      f.yaw=(far?pi:0)+.46*(random()-.5)-f.x*.23;
      f.tilt=(random()-.5)*.24+(far?-.072:.045);
      f.L=(near?.156:far?.106:.121)*(.85+.30*random());
      f.roll=(random()-.5)*.38;f.beat=random()*tau;
      f.ux=cos(f.tilt)*cos(f.yaw);f.uy=sin(f.tilt);f.uz=cos(f.tilt)*sin(f.yaw);
      f.lane=random()*2-1;f.tempo=random();f.bias=random()*tau;
      f.v=.147+random()*.06;f.mass=random();++number;
    }
  }
