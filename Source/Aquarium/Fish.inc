  #include "FishLight.inc"
  template<bool lit=false,bool clear=false> void triangle(int a,int b,int c,int material,int winding=0){
    const double ax=vx[int(a)],ay=vy[int(a)],bx=vx[int(b)],by=vy[int(b)],cx=vx[int(c)],cy=vy[int(c)];
    const double abx=bx-ax,aby=by-ay,acx=cx-ax,acy=cy-ay,d=abx*acy-aby*acx;
    if((winding*d>0)||abs(d)<.0001)return;
    const double left=max(0,ceil(min(ax,bx,cx))),top=max(0,ceil(min(ay,by,cy)));
    const double right=min(wx-1,floor(max(ax,bx,cx))),bottom=min(hy-1,floor(max(ay,by,cy)));
    if(right<left||bottom<top)return;
    // The clipped limits already lie on sample coordinates. Keep the loop
    // bounds in that integer representation through the raster walk.
    const int x0=int(left),x1=int(right),y0=int(top),y1=int(bottom);
    const double inverse=1/d,ux=acy*inverse,uy=-acx*inverse,vx0=-aby*inverse,vy0=abx*inverse;
    const double za=vz[int(a)],zb=vz[int(b)]-za,zc=vz[int(c)]-za,la=vl[int(a)],lb=vl[int(b)]-la,lc=vl[int(c)]-la;
    double sa=0,sb=0,sc=0,ha=0,hb=0,hc=0;
    if constexpr(lit){
      sa=vertexSheen[a];sb=vertexSheen[b]-sa;sc=vertexSheen[c]-sa;
      ha=vertexHue[a];hb=vertexHue[b]-ha;hc=vertexHue[c]-ha;
    }
    for(int y=y0;y<=y1;y++){
      const int cellRow=(y/MY)*W;
      int k=y*wx+x0;double u=(x0-ax)*ux+(y-ay)*uy,v=(x0-ax)*vx0+(y-ay)*vy0;
      for(int x=x0;x<=x1;x++,k++,u+=ux,v+=vx0){
        if(u<-.0005||v<-.0005||u+v>1.0005)continue;
        const double z=za+zb*u+zc*v;
        if(z<zz[int(k)])continue;
        if constexpr(clear){
          // A near pectoral fin changes the surface of the body beneath it.
          // Its membrane outside the body transmits the water instead.
          if(zz[k]>-6.f && zz[k]>waterDepth[cellRow+x/MX] && !(mat[k]&finInk)){
            const double value=la+lb*u+lc*v;
            const double alpha=finOpacity(material&~finInk,value);
            if(alpha<.82){
              lum[k]=mix(lum[k],.81*lum[k]+.22*value,alpha);
              continue;
            }
          }
        }
        occupied[cellRow+x/MX]=1;
        zz[int(k)]=z;lum[int(k)]=la+lb*u+lc*v;mat[int(k)]=material;
        if constexpr(lit){
          const int shine=int(.5+14*clip(sa+sb*u+sc*v));
          const int color=int(.5+15*clip(ha+hb*u+hc*v));
          glimmer[k]=(shine<<4)|color;
        }else glimmer[int(k)]=spectral;
      }
    }
  }
  struct FishSection {
    double x,y,z,sx,sy,sz;
  };
  FishSection crossSection(double s)const{
    const double u=clip(s*32,0,31.99999);
    const int n=int(u),m=n+1;
    const double q=u-n;
    return {mix(spineX[n],spineX[m],q),mix(spineY[n],spineY[m],q),
            mix(spineZ[n],spineZ[m],q),mix(sideX[n],sideX[m],q),
            mix(sideY[n],sideY[m],q),mix(sideZ[n],sideZ[m],q)};
  }
  int world(const FishSection& section,double h,double r,double k,double bias=0){
    h*=slim;
    const double x=section.x+fishL*(upX*h+section.sx*r);
    const double y=section.y+fishL*(upY*h+section.sy*r);
    const double z=section.z+fishL*(upZ*h+section.sz*r);
    const double lens=customStock?exhibitEye:habitatID==haoliang?1.52:eye;
    const double mag=lens/(lens-z),id=vertexCount++;
    vx[int(id)]=(.5+x*mag/ar)*wx-.5;
    vy[int(id)]=((habitatID==haoliang&&!customStock?.457:centre)-y*mag)*hy-.5;
    vz[int(id)]=z+bias*fishL;
    vl[int(id)]=k;
    return id;
  }
  int world(double s,double h,double r,double k,double bias=0){
    return world(crossSection(s),h,r,k,bias);
  }
  void sheet(double ax,double ay,double bx,double by,double cx,double cy,double dx,double dy,double l0,double l1,int material=2,double z=0,double bias=0){
    const double a=world(ax,ay,z,l0,bias),b=world(bx,by,z,l1,bias);
    const double c=world(cx,cy,z,l1,bias),d=world(dx,dy,z,l0,bias);
    const int ink=customStock?material|finInk:material;
    triangle(a,b,c,ink);triangle(a,c,d,ink);
  }
  void tetra(const Fish&f){
    vertexCount=0;
    const double fi=f.ux,fj=f.uy,fk=f.uz,ss=sin(f.yaw),cs=cos(f.yaw);
    const double cr=cos(f.roll),sr=sin(f.roll),cp=cos(f.tilt);
    const double SX=-ss*cr-cs*fj*sr,SY=cp*sr,SZ=cs*cr-ss*fj*sr;
    upX=ss*sr-cs*fj*cr;upY=cp*cr;upZ=-cs*sr-ss*fj*cr;
    fishL=f.L;slim=f.type==10?1:f.type==0?.78:f.type==1?.70:f.type==3?.99:f.type==6?.747:f.type==9?.623:f.type==7||f.type==8?.978:.89;
    const double length=fishL/32;
    double x=0,y=0,z=0;
    const double stroke=f.type==7||f.type==8?.267+.089*sin(f.bias+time*2.0):f.type==10?.59:.56;
    const double coast=customStock && (f.type==15||f.type==16||f.type==20||f.type==23)?.76:1.;
    const double amplitude=stroke*coast+.17*f.panic+.10*min(abs(f.turn),1)+.053*sin(f.bias+time*1.4);
    for(int j=0;j<=32;j++){
      const double s=j/32.;
      const double yaw=(.036+amplitude*s*s*s)*sin(f.beat-6.28*s)+.39*f.turn*s*s;
      const double sn=sin(yaw),c=cos(yaw);
      sideX[int(j)]=SX*c+fi*sn;sideY[int(j)]=SY*c+fj*sn;sideZ[int(j)]=SZ*c+fk*sn;
      if(j>0){
        x+=length*(-fi*c+SX*sn);y+=length*(-fj*c+SY*sn);z+=length*(-fk*c+SZ*sn);
      }
      spineX[int(j)]=x;spineY[int(j)]=y;spineZ[int(j)]=z;
    }
    const double tx=f.x-spineX[int(11)],ty=f.y-spineY[int(11)],tz=f.z-spineZ[int(11)];
    for(int j=0;j<=32;j++){spineX[int(j)]+=tx;spineY[int(j)]+=ty;spineZ[int(j)]+=tz;}
    if(f.type==10){penguin(f,fi,fj,fk,SZ);return;}
    if(customStock && f.type>=10){studioFish(f);return;}
    const int species=f.type;
    const bool neon=species==0,pencil=species==1,emperor=species==3,congo=species==4||species==5,
        show=species==6,cat=species==7||species==8,panda=species==7,brook=species==9;
    const auto light=customStock?fishLight(f):FishLight{};
    const double sideView=abs(SZ),pulse=customStock?.28+.37*light.sun+.31*sideView:
      .5+.5*sin(f.bias+f.roll*3.2+time*.94+f.x*4.6);
    const double cover=clip(.81+f.z*.54,.43,1.10);
    const double gain=customStock?light.gain:cover*(.94+.055*pulse+.10*sideView);
    const double lift=show?clip(f.spread):0, sway=sin(f.beat)*.009;
    spectral=customStock?plainInk:int(255*pulse);
    // Each fin is a membrane. Its leading ray is broader and the last
    // couple of cells are just the tips where the isolated filament ends.
    const double fin=(.51+.22*pulse)*gain,tip=.69*gain;
    int edge=show?12:congo?(species==5?18:14):emperor||brook?19:cat?21:2;
    double fork=show?.20+.104*lift:cat?.186:congo?.213:.162;
    for(int s=-1;s<=1;s+=2){
      double split=show?.87:.85;
      sheet(.739,s*.039,.881,s*(fork*.70),split,s*.003,.738,-s*.003,fin*.81,fin,edge);
      sheet(.881,s*fork*.70,1.012,s*fork,.975,s*fork*.54,split,.004*s,fin,tip,edge);
      sheet(.785,.057*s,.999,s*fork,.988,s*fork*.82,.78,.026*s,fin+.11,tip+.06,show?13:edge,.0,.006);
    }
    if(show){
      double h=.105+.217*lift;
      sheet(.246,.101,.294,.19+.075*lift,.348,.202+.052*lift,.389,.112,.91*gain,1.04*gain,12);
      for(int sign=-1;sign<=1;sign+=2){
        const double s=sign,F=s*(h+.035+sway),A=s*.115;
        const double x=.64-.145*lift;
        sheet(.429,A,x,F,x+.097,F*1.027,.60,s*.087,.77*gain,1.0*gain,13);
        sheet(.59,s*.08,x+.097,F*1.027,.754,F*.68,.766,s*.029,.84*gain,.87*gain,15);
        sheet(.448,A,x-.032,F*1.18,x+.005,F,.473,A,.79*gain,1.03*gain,12,0,.016);
        for(int k=0;k<4;k++){
          double dx=k*.043;
          sheet(.488+dx,A*.82,x+.008+dx,F*(1.0-dx),x+.021+dx,F*(.99-dx),.498+dx,A*.82,fin,.90*gain,12,0,.012);
        }
        if(lift>.34){
          // A scattering of pinpoints on the clear rear membranes.
          // Kept on the membrane in local coordinates as it folds back.
          for(int i=0;i<13;i++){
            const double t=.27+.61*grain[(i+2)*21+sign+2];
            const double w=.18+.63*grain[(i+4)*57+sign+1];
            const double u=mix(.491+.187*w,x+.149*w,t);
            const double v=mix(A,F*(1.-.16*w),t);
            const double r=.012*fade(.34,.84,lift);
            int a=world(u-r,v,0,.84*gain,.023),b=world(u+.95*r,v+r,0,.86*gain,.023);
            int c=world(u+.38*r,v-r,0,.88*gain,.023);
            triangle(a,b,c,(i%4)?25:14);
          }
        }
        double flap=.5+.5*cos(f.beat+sign*.61);
        double low=-.16-.16*lift-.069*flap;
        sheet(.224,-.067,.294,low,.334,low+.068,.287,-.076,gain*.80,gain,13,.073*sign);
        sheet(.229,.033,.221+.075*flap,.143+.144*lift,.304,.145+.095*lift,.323,.026,.82*gain,1.05*gain,12,.057*sign);
      }
    }else if(congo){
      const double peak=.278+.018*sin(f.beat*.43);
      sheet(.409,.112,.553,peak,.722,peak+.003,.571,.083,gain*.75,.98*gain,edge);
      sheet(.572,.12,.681,peak+.008,.859,peak+.043+sway,.723,peak-.079,fin,.90*gain,edge);
      sheet(.527,peak-.032,.746,peak+.015,.96,peak+.078+2*sway,.753,peak+.038,.85*gain,1.03*gain,15,.0,.011);
      sheet(.420,-.108,.500,-.251,.66,-.20,.706,-.045,fin*1.16,gain*.87,edge);
      sheet(.53,-.215,.655,-.219,.71,-.123,.679,-.051,.62*gain,.82*gain,edge);
      for(int k=0;k<5;k++){
        double d=k*.026;
        sheet(.49+d,-.09,.50+d,-.25+d*.53,.513+d,-.238+d*.53,.51+d,-.087,.42*gain,.99*gain,8,0,.008);
      }
    }else if(cat){
      int m=panda?7:27;
      sheet(.285,.138,.347,.35,.43,.337,.49,.12,.82*gain,.95*gain,m);
      sheet(.404,.122,.418,.339,.556,.189,.563,.092,.78*gain,.94*gain,m);
      sheet(.285,.124,.342,.374,.356,.333,.304,.12,.75*gain,.92*gain,21,0,.002);
      sheet(.627,.053,.660,.123,.704,.073,.714,.031,.74*gain,tip,m);
      sheet(.59,-.051,.695,-.11,.73,-.072,.68,-.034,tip,.47*gain,21);
      for(int s=-1;s<=1;s+=2){
        sheet(.236,-.078,.18,-.165,.341,-.154,.401,-.075,.65*gain,.93*gain,21,.055*s);
        sheet(.439,-.075,.49,-.151,.543,-.143,.534,-.06,.77*gain,.89*gain,21,.054*s);
        for(int i=0;i<2;i++){
          double y=-.139-.031*f.nibble+.016*sin(8*time+f.bias+.9*i);
          const double d=s*(.038+.03*i+.014*sin(time*4+f.bias));
          const int root=world(.025,-.083,.018*s,.93*gain,.007);
          int m1=world(.0,-.102,d*.65,.93*gain,.008);
          int m2=world(.001,-.088,d*.65,.92*gain,.009);
          int e=world(.0,y,d,.88*gain,.009);
          vx[e]-=wx*.049*f.L*f.ux; vy[e]+=hy*.013*f.L*i;
          triangle(root,m1,m2,21);triangle(e,m1,m2,21);
        }
      }
    }else{
      const double finH=emperor?.274:.204;
      sheet(.35,.099,.512,finH,.564,finH*.73,.542,.096,.9*gain,tip,edge);
      sheet(.497,.19,.601,.138,.617,.10,.50,.095,tip,fin,edge);
      sheet(.43,-.103,.75,-.02,.605,-.122,.49,-.192,fin,tip,edge);
      if(emperor)sheet(.477,.222,.611,.247+sway,.659,.185,.527,.159,fin,.92*gain,19);
    }
    // Swept rings form the keel, gill plate and flank. Pigments stay in
    // fish space so even the stripe on a turning fish can become edge-on.
    const int base=vertexCount;
    const double glint=.12*sq(pulse)+.12*sideView;
    const auto finish=customStock?scaleFinish(species):ScaleFinish{};
    const double keyUp=.45*upX+.81*upY+.36*upZ;
    for(int n=0;n<16;n++){
      double s=body[n][0],h=body[n][1],r=body[n][2],c=body[n][3];
      if(cat){c+=-.070*fade(.26,0,s)+.013*sin(5*s);h*=.97+.175*fade(.45,.08,s);r*=1.12;}
      if(show)h*=.885;
      if(customStock){
        r*=1.+(cat?.12:.17)*fade(.72,.11,s);
        if(!cat)h*=1.+.05*fade(.14,.40,s)*fade(.73,.51,s);
      }
      const int station=int(s*32+.5);
      const auto direction=customStock?scaleNormal(light,station):ScaleNormal{};
      const double keySide=.45*sideX[station]+.81*sideY[station]+.36*sideZ[station];
      const auto &prev=body[std::max(0,n-1)],&next=body[std::min(15,n+1)];
      const double slope=customStock?(next[2]-prev[2])/(next[0]-prev[0]):0;
      for(int q=0;q<samples;q++){
        const double a=profile[q][0],b=profile[q][1];
        double y=c+h*a;
        if(cat&&a<0)y=max(-.114+max(0.,s-.52)*.2,y);
        double l=gain*(.83+.07*abs(b)+.11*(a>.05)+glint*(s>.13&&s<.75));
        if(n==5)l*=.81;
        if(n==0)l*=.73;
        if(a<-.74)l*=.80;
        if(customStock){
          const double detail=n==0?.71:n==5?.86:n==6?1.06:1.;
          litScale(light,direction,finish,s,y,r*b,a*r/h,b,slope,detail,n,q);
        }else{
          const double flank=a*r/h;
          const double direct=clip((flank*keyUp+b*keySide)/sqrt(sq(flank)+sq(b)));
          if(habitatID!=haoliang)l*=.84+.15*direct+.13*abs(b);
          world(s,y,r*b,l);
        }
        if(!n||!q)continue;
        int p=base+(n-1)*samples+q-1;
        double m=.5*(a+profile[q-1][0]),u=.5*(s+body[n-1][0]);
        int pigment=1;
        if(neon){
          pigment=m>-.083&&m<.534&&u>.081&&u<.762?4:(u>(customStock?.398:.143)&&m<-.07?3:11);
        }else if(pencil){
          pigment=m>-.31&&m<.24?7:m>.24?8:9;
        }else if(emperor){
          pigment=m>-.23&&m<.17&&u>.082?7:
            m>=.17&&m<.49?16:u>.49?14:m<-.11?17:28;
        }else if(congo){
          pigment=m>.72?18:m>.07?14:m>-.545?(species==4?22:23):(species==4?8:12);
          if(u<.166) pigment=species==4?24:16;
        }else if(show){
          pigment=u<.27?8:m>.5?13:m<-.55?14:(m>-.095&&m<.115?25:9);
        }else if(cat){
          const bool stripe=abs(u-.153+.037*m)<.062;
          if(panda)pigment=(stripe||(u>.631&&u<.779))?7:m>.71?21:20;
          else {
            bool spot=(((n*43+q*7+(q>10?3:0))%11)<3)&&m>-.46&&u>.061&&u<.542;
            pigment=u>.6?26:spot?29:m>.0?27:20;
          }
        }else if(brook){
          pigment=m>.45?24:m>-.034&&u>.092?30:m<-.34?21:7;
          if(u>.67&&m<.45)pigment=19;
          if(m>.19&&m<.54&&u>.124) pigment=8;
        }else pigment=m>.57?8:9;
        if(customStock){
          triangle<true>(p,p+1,p+samples,pigment);
          triangle<true>(p+samples,p+1+samples,p+1,pigment);
        }else{
          triangle(p,p+1,p+samples,pigment);
          triangle(p+samples,p+1+samples,p+1,pigment);
        }
      }
      if(n>0){
        int i=base+(n-1)*samples;
        int c0=cat?20:neon?3:8;
        if(customStock){
          triangle<true>(i+samples-1,i,i+samples*2-1,c0);
          triangle<true>(i+2*samples-1,i+samples,i,c0);
        }else{
          triangle(i+samples-1,i,i+samples*2-1,c0);triangle(i+2*samples-1,i+samples,i,c0);
        }
      }
    }
    for(int side=-1;side<=1;side+=2){
      double qside=side;
      const double flap=.05+.017*sin(f.beat+qside);
      const int pa=world(.177,-.015,qside*.067,gain*.65);
      const int pb=world(.245,-.072,qside*(.073+flap),gain*.4);
      const int pc=world(.307,-.041,qside*.102,gain*.48);
      const int color=show?12:2;
      if(customStock)triangle<false,true>(pa,pb,pc,color|finInk);
      else triangle(pa,pb,pc,color);
      const double ec=cat?.150:.085,eh=cat?.042:.016;
      const double radius=customStock?(cat?.039:.038):cat?.046:.045;
      double out=customStock?(cat?.095:.071):cat?.094:.068;
      int iris=world(ec,eh,qside*(out+.012),.08);
      int last1=0,last2=0;
      for(int j=0;j<=12;j++){
        const double sn=sin(tau*j/12),c=cos(tau*j/12);
        const double gleam=customStock?.80+.19*sn:1.04;
        int i=world(ec+radius*c,eh+radius*sn,qside*(out+.008*c),gleam*gain);
        int mid=world(ec+radius*.585*c,eh+radius*.585*sn,qside*(out+.009+.006*c),.008);
        if(j){
          const int rim=show||congo?31:emperor?19:5;
          triangle(last1,i,mid,rim);triangle(last1,mid,last2,rim);triangle(iris,last2,mid,6);
        }
        last1=i;last2=mid;
      }
      if(sideView>.31){
        const double pin=customStock?.74:1.;
        int a=world(ec-.023*pin,eh+.027*pin,qside*(out+.019),1);
        int b=world(ec-.024*pin,eh+.003*pin,qside*(out+.020),1);
        int c=world(ec,eh+.013*pin,qside*(out+.021),1);
        triangle(a,b,c,5);
      }
    }
  }
  // Screen-space anchors are back-projected once. Every fin and scale is
  // transformed in the same camera as the free swimmers.
  void place(Fish&f,double x,double y,double z,double yaw,double tilt){
    const double lens=customStock?exhibitEye:eye;
    f.x=(x-.5)*ar*(lens-z)/lens;f.y=(centre-y)*(lens-z)/lens;f.z=z;
    f.yaw=yaw;f.tilt=tilt;
    f.ux=cos(yaw)*cos(tilt);f.uz=sin(yaw)*cos(tilt);f.uy=sin(tilt);
  }
  void dance(){
    const double since=time-showTime;
    const double h=fade(.0,1.25,since)*(1.-fade(6.6,8.35,since));
    const double t=time*.239-.79;
    const double p=t-.68*sin(t);
    const double front=fade(.54,.914,cos(t));
    for(int n=0;n<2;n++){
      const double sign=n==0?1.:-1.;
      const double ordinary=.5+sign*(.307*sin(p)-.069);
      const double poseX=.5+sign*(-.083+.025*sin(1.62*since));
      const double x=mix(ordinary,poseX,h);
      const double y=mix(.182-.032*sign+.033*sin(2.48*t+.87*n)+.055*(1-cos(p))*.5,
                         .207+.031*sign+.016*sin(2.6*since+n),h);
      double yaw=atan2(-.74*sin(p)*sign,cos(p));
      // Choose the short turning direction once per approach. Recomputing
      // it on opposite sides of pi midway through would flip the fish.
      if(h>0){
        const double target=.245*sin(since*2.33+n);
        const double startT=(showTime+(since<3?0.:8.35))*.239-.79;
        const double a=startT-.68*sin(startT);
        const double base=atan2(-.74*sin(a)*sign,cos(a));
        yaw=base+atan2(sin(yaw-base),cos(yaw-base));
        yaw=mix(yaw,target,h);
      }
      Fish f{}; f.type=6;f.id=100+n;f.bias=n*2.;
      const double z=mix(.054+.277*cos(p)-.057*n,.492-n*.076,h);
      double flare=max(front,fade(.60,1.4,since)*(1-fade(5.95,7.4,since)));
      f.spread=.083+flare*(.86+.07*sin(5.35*time+1.4*n));
      f.L=.108+.016*flare+.03*h;
      f.beat=time*14.7+n*1.2; f.turn=.1*sin(t*2.25);
      f.roll=(.10+.12*flare)*sin(2.56*time+n);
      place(f,x,y,z,(n==0?0:pi)+yaw,.057+.105*sin(time*2.95+n)+flare*.09*sin(4.33*time));
      tetra(f);
    }
  }
  void corydoras(){
    static constexpr double lanes[][5][4]={
      {{.083,.268,.896,7},{.273,.427,.944,8},{.566,.745,.889,7},{.713,.905,.932,8},{.421,.591,.904,7}},
      {{.21,.374,.897,7},{.456,.612,.904,8},{.349,.472,.926,7},{.466,.561,.862,8},{.376,.553,.892,7}},
      {{.343,.477,.94,7},{.502,.645,.926,8},{.437,.593,.858,7},{.522,.582,.794,8},{.395,.503,.974,7}}};
    for(int i=0;i<(habitatID==old?5:habitatID==garden?4:3);i++){
      const auto& loc=lanes[habitatID][i];
      const double t=time*(.365+.057*i)+i*2.374+.25;
      const double s=t+.282*sin(1.93*t+i)+.117*sin(3.41*t+.44*i);
      const double travel=sin(s),dr=cos(s),run=clip(.62+.89*cos(1.93*t+i)+.34*cos(3.41*t));
      const double x=mix(loc[0],loc[1],.5+.5*travel);
      double foot=loc[2]+.009*sin(s+1.5*i)+.004*sin(x*46+i);
      const double alarm=fade(.05,.30,shy)*(.65+.35*sin(i*7.3));
      const double spur=pow(clip(cos(.43*time+i*4.2)),14)*.045+.057*alarm;
      // Keep their mouths on top of the gravel plane.
      const double z=.514+.019*sin(s+.91)+.006*i;
      double y=foot-spur;
      double m=(1-run)*.85;
      Fish f{};f.type=int(loc[3]);f.id=200+i; f.L=(habitatID==old?.085:habitatID==creek?.077:.066)+.002*(i%3);
      f.bias=i*2.86;f.nibble=.5+.5*sin(time*11+f.bias);
      f.roll=.08*sin(3*t);
      f.turn=.40*sin(1.61*t);
      f.beat=time*10+5*s+i;
      double yaw=atan2(.22*travel,dr);
      if(habitatID==garden&&i==3)y-=.019*sin(s);
      place(f,x,y,z,yaw,-.052-m*(.12+.135*f.nibble)+.034*sin(11.04*time+i)+.094*alarm);
      bedShadow(f,spur);
      tetra(f);
      if(spur<.02&&m>.39&&f.nibble>.58){
        for(int k=0;k<5;k++){
          int col=int((x+.024*cos(yaw))*W)+k-2,j=int((y+.025)*H)-int(f.nibble*(2+(k%3)));
          if(col<0||col>=W||j<0||j>=H)continue;
          const int p=j*W+col;
          symbol[p]=code(k%2?',':'.');rgb[p*3]+=.26;rgb[3*p+1]+=.219;rgb[3*p+2]+=.1;
        }
      }
    }
  }
  static constexpr double inks[32][3]={
     {1,1,1},{.95,.86,.765},{.86,.783,.72},{1.23,.173,.18},
     {.18,1,1.28},{1,1,.96},{.024,.047,.057},{.068,.065,.095},
     {1.2,.825,.308},{1.13,.62,.355},{.11,1.11,1.06},{.33,.43,.81},
     {1.23,1.12,.224},{1.04,1.16,.792},{1.25,.798,.137},{1.07,1.12,.926},
     {.08,1.10,.99},{.48,.54,1.32},{1.08,.49,.664},{1.29,.235,.12},
     {1.10,1.015,.896},{.908,.985,1.07},{.284,.206,.098},{.332,.781,.954},
     {.515,.766,.764},{.65,.526,.319},{.308,.214,.566},{.871,.697,.818},
     {.42,.326,.897},{.195,.138,.30},{.91,1.19,1.12},{.06,.876,1.39}
  };
  void bedShadow(const Fish& f,double lift=0.){
    if(f.type!=7&&f.type!=8&&f.type!=26)return;
    const double lens=customStock?exhibitEye:eye;
    const double mag=lens/(lens-f.z);
    const double level=centre-f.y*mag;
    // Light comes from above and to the right. As a cory rises the
    // footprint stays on the gravel, spreads out and loses contrast.
    const double away=customStock?.66*max(.0,.846-level):lift;
    const double x=.5+((f.x-.10*f.L)*mag-.29*away)/ar;
    const double y=level+.155*f.L*mag+away;
    const double width=(f.L*mag*(.23+.27*abs(f.ux))+.27*away)/ar;
    const double height=f.L*mag*(.053+.04*abs(f.uz))+.18*away;
    const double approach=fade(.72,.866,y)*fade(.089,.0,away);
    if(approach<.002)return;
    for(int j=int(max(0,floor((y-height)*H)));j<min(H,(y+height)*H);j++) {
      const double dy=sq(((j+.5)/H-y)/height);
      for(int i=int(max(0,floor((x-width)*W)));i<min(W,(x+width)*W);i++) {
        const int k=j*W+i;
        if(waterDepth[k]<-.52 || waterDepth[k]>f.z+.024)continue;
        const double edge=clip(1-dy-sq(((i+.5)/W-x)/width));
        const double shade=1-.29*sq(edge)*approach;
        for(int c=0;c<3;c++)rgb[3*k+c]*=shade;
      }
    }
  }
  void schools(){
    for(int k=0;k<sub;k++)zz[k]=-6;
    for(int k=0;k<N;k++)occupied[k]=0;
    if(customStock){
      std::array<int,capacity> order;
      for(int i=0;i<number;i++){
        order[i]=i;
        bedShadow(shoal[i]);
      }
      // A translucent fin encountered after the fish behind it can catch
      // light across the other fish's flank. Solid parts use depth testing.
      std::sort(order.begin(),order.begin()+number,[&](int a,int b){
        return shoal[a].z==shoal[b].z?a<b:shoal[a].z<shoal[b].z;
      });
      for(int i=0;i<number;i++)tetra(shoal[order[i]]);
      if(layout==7||reefRun(layout))studioFishInk<true>();
      else studioFishInk();
      return;
    }
    for(int i=0;i<number;i++)tetra(shoal[i]);
    if(habitatID!=creek)dance();
    corydoras();
    const auto water=waterLight(habitatID);
    for(int j=0;j<H;j++)for(int i=0,k=j*W;i<W;i++,k++){
      if(!occupied[k]) continue;
      const double b=waterDepth[k]; const int a=i*MX+j*MY*wx;
      double n=0,R=0,G=0,B=0,eyes=0,fins=0,blue=0,red=0,dark=0,glint=0,fan=0,depth=0;
      for(int r=0;r<MY;r++){
        int start=a+r*wx;
        for(int m=start;m<start+MX;m++){
          if(zz[m]<=b)continue;
          const double v=lum[m];int id=mat[m];const auto* sw=studioInk(id);
          depth+=zz[m];
          n++;
          if(id==4){
            const double z=glimmer[m]/255.;
            R+=(.14+.35*z)*v;G+=(.79+.53*z)*v;B+=(1.42-.42*z)*v;
          }else{R+=sw[0]*v;G+=sw[1]*v;B+=sw[2]*v;}
          if(id==4||id==10){blue++;glint=max(glint,v);}
          if(id==3)red++;
          if(id==6)eyes++;
          if(id==7)dark++;
          if(id==2)fins++;
          if(id==12||id==13||id==15)fan++;
        }
      }
      if(!n)continue;
      double coverage=clip(n/(MX*MY)*1.19);
      R/=n;G/=n;B/=n;
      if(optics && !eyes){
        const double beam=RiverLight::scale(optics->shafts.at((i+.5)/W,(j+.5)/H));
        const double facing=.974+.21*beam;
        R*=facing;G*=facing;B*=facing;
      }
      if(fins>=.58*n)coverage*=.72;
      if(blue>0&&blue>=red&&!eyes){
        const double a=clip(blue/n*1.78);
        G=mix(G,max(G,.83*glint),a);B=mix(B,max(B,.91*glint),a);
        R*=1-.21*a;
      }else if(red>0&&!eyes){
        R=max(R,.87*(R+.14)*clip(red/n*1.48));G*=.84;B*=.87;
      }
      const auto ink=throughWater({R,G,B},water,.33*waterPath(depth/n));
      R=ink.red;G=ink.green;B=ink.blue;
      const int p=3*k;
      rgb[p]=mix(rgb[p],R*1.07,coverage);rgb[p+1]=mix(rgb[p+1],G*1.07,coverage);rgb[p+2]=mix(rgb[p+2],B*1.07,coverage);
      double r=grain[k];
      // Keep colour bands distinct without filling every scale with '@'.
      const double tone=clip(max(R,G,B));
      symbol[k]=eyes>=2?code('o'):fan>n*.48?pick("/|vXI+%M",.17+.84*r):
        fins>n*.56?(r>.46?code('/'):60):blue>1?(r>.66?code('#'):code('=')):dark>=3?code('-'):
        pick(ramp,.123+.565*tone+r*.327);
    }
  }
