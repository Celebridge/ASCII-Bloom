  struct Shrimp { double x,y,dx,dy,len; int tint; };
  // Fire, velvet, lemon, snow, tangerine, rili. Bodies made of 33 rings.
  static constexpr double shrimpInks[][3]={
    {1.25,.193,.119},{.159,.665,1.24},{1.30,.974,.111},{.919,1.12,1.13},
    {1.29,.515,.094},{1.28,.15,.177},{.17,1.05,.67}
  };
  void inverts(){
    static constexpr Shrimp homes[6][10]={
      {{.173,.792,.023,-.022,.061,0},{.109,.737,.025,-.009,.048,1},{.84,.797,.029,-.012,.052,3},
      {.587,.716,.033,-.021,.05,2},{.925,.756,.018,-.042,.045,0},{.371,.774,.026,-.012,.045,1},
      {.745,.639,.020,.015,.048,5},{.86,.911,.022,.003,.050,1},{.51,.818,.024,-.01,.047,6},{.068,.87,.021,0,.042,2}},
      {{.821,.535,.033,-.016,.055,0},{.699,.726,.023,0,.048,2},{.123,.760,.027,.002,.048,4},
      {.918,.51,.021,.007,.056,5},{.576,.792,.026,.006,.046,1},{.26,.795,.025,-.013,.050,0},
      {.481,.929,.018,-.004,.039,3},{.871,.893,.032,-.006,.051,6},{.196,.894,.020,0,.049,2},{.935,.71,.015,-.017,.052,4}},
      {{.242,.58,.02,-.017,.056,2},{.294,.531,.023,-.021,.052,0},{.163,.226,.023,-.008,.048,3},
      {.705,.824,.027,.008,.05,5},{.22,.80,.018,.006,.052,4},{.803,.708,.022,-.024,.050,2},
      {.726,.922,.031,-.018,.055,1},{.305,.88,.029,-.012,.048,0},{.562,.822,.015,.004,.045,0},{.88,.64,.013,-.022,.049,3}},
      {{.356,.536,.042,-.041,.184,0},{.608,.746,.050,-.01,.134,1},{.802,.547,.035,.011,.141,2},
      {.214,.277,.035,-.024,.117,3},{.802,.916,.044,.003,.161,5},{.137,.904,.047,-.003,.120,4},
      {.90,.688,.025,.012,.090,6},{.472,.922,.048,.012,.086,2},{.392,.767,.022,-.012,.10,5},{.62,.441,.024,-.013,.081,0}},
      {{.339,.394,.072,-.032,.214,1},{.638,.715,.064,-.021,.134,4},{.750,.307,.04,-.024,.141,2},
       {.109,.568,.049,-.024,.126,0},{.772,.877,.064,-.007,.167,5},{.153,.853,.041,-.006,.126,3},
       {.91,.529,.036,.018,.115,6},{.43,.839,.044,.003,.124,2},{},{}} ,
      {{.335,.402,.051,-.045,.211,0},{.579,.731,.061,.013,.146,1},{.728,.341,.036,.041,.155,2},
       {.183,.284,.044,-.066,.131,3},{.778,.888,.063,.003,.165,5},{.125,.834,.044,-.003,.119,4},
       {.899,.658,.044,-.015,.113,4},{.391,.854,.053,.014,.135,0},{},{}}
    };
    int which=detail?3+habitatID:habitatID;
    for(int i=0;i<(detail?8:10);i++) Prawn(time,homes[which][i],i);
  }
  void Prawn(double t,const Shrimp& site,int ix){
    bool close=detail;
    const bool host=habitatID==old&&ix==0;
    const auto& dye=shrimpInks[site.tint];
    const double clock=t*(.77+.041*ix)+ix*2.76;
    const double phase=fmod(t,27.7);
    const double timid=host?fade(5.6,9.28,phase)*(1-fade(15.2,21.1,phase)):0;
    const double h=timid+(1-timid)*retreat;
    double walk=.335*clock+.37*sin(.68*clock)+.12*sin(.91*clock);
    double along=sin(walk),direction=cos(walk);
    double flip=atan2(.116*along,direction);
    const double turn=fade(.026,.975,h);
    const double yaw=(host?.047+2.856*turn:flip)+.051*sin(1.23*clock)+.023*sin(2.61*clock);
    const double axis=atan2(-site.dy,ar*site.dx);
    double posX=site.x+site.dx*along,posY=site.y+site.dy*along;
    if(host){
      posX=site.x+site.dx*(.60-.84*h)+.004*sin(.72*t);
      posY=site.y+site.dy*(.45-1.21*h)+.005*sin(.94*t);
    }else{
      posX-=.011*retreat*cos(yaw);
      posY-=.025*retreat*(.46+.44*sin(1.91*ix));
    }
    const double scale=site.len/112;
    const double pitch=(host?.68-.25*turn:axis*cos(yaw)+.034)+.064*cos(.99*clock)+.033*sin(6.97*clock);
    const double headX=cos(pitch)*cos(yaw)*49,headY=-sin(pitch)*49;
    const double len=102.-(host?11:0)*h;
    const double illumination=(1-(host?.30:.15)*h)*(.99+.044*sin(1.98*clock));
    const double px=scale*W/ar,py=scale*H;
    auto X=[&](double x){return posX*W-.5+x*px;};auto Y=[&](double y){return posY*H-.5+y*py;};
    t=clock;
    V spine[33],tangent[33],top[int(33)],side[int(33)];
    V pos={headX,headY,0};
    for(int j=0;j<=32;j++){
      const double s=j/32.;
      const double q=pitch+.30*sin(4.1*s)-.32*s*s-.35*fade(.71,.98,s)
              +.081*cos(2.11*t+5*s)+.09*sin(5*t+3*s)*s*s;
      const double r=yaw+.23*sin(3*s+t*.60)*s+.47*sin(yaw)*s-.11*s;
      V F={cos(q)*cos(r),-sin(q),cos(q)*sin(r)};
      V U={-sin(q)*cos(r),-cos(q),-sin(q)*sin(r)};
      double V[3]={-sin(r),0,cos(r)};
      if(j>0)pos={pos[0]-len*F[0]/32,pos[1]-len*F[1]/32,pos[2]-len*F[2]/32};
      spine[int(j)]=pos;tangent[int(j)]=F;top[int(j)]=U;side[int(j)]={V[0],V[1],V[2]};
    }
    auto at=[&](int j,double f=0,double u=0,double v=0){
      auto p=spine[int(j)],a=tangent[int(j)],b=top[int(j)],c=side[int(j)];
      return V{p[0]+f*a[0]+u*b[0]+v*c[0],p[1]+f*a[1]+u*b[1]+v*c[1],p[2]+f*a[2]+u*b[2]+v*c[2]};
    };
    auto stroke=[&](V a,V b,double r0,double r1,double R,double G,double B,double opacity,int mark){
      if(R>G*1.8 && R>.26){G=R*dye[1];B=R*dye[2];R*=dye[0];}
      const double x=X(a[0]),y=Y(a[1]),x2=X(b[0]),y2=Y(b[1]);
      const double dx=(x2-x)/px,dy=(y2-y)/py;
      const double l=dx*dx+dy*dy+.00001,wide=max(r0,r1),blur=.56/py;
      const double lo=max(0,floor(min(x,x2)-px*(wide+blur))),hi=min(W-1,ceil(max(x,x2)+px*(wide+blur)));
      const double loY=max(0,floor(min(y,y2)-py*(wide+blur))),hiY=min(H-1,ceil(max(y,y2)+py*(wide+blur)));
      for(int j=loY;j<=hiY;j++)for(int i=lo;i<=hi;i++){
        const double xx=(i-x)/px,yy=(j-y)/py;
        const double u=clip((xx*dx+yy*dy)/l),r=mix(r0,r1,u);
        const double dist=sqrt(sq(xx-u*dx)+sq(yy-u*dy));
        const double amount=opacity*clip(r*py*1.94)*fade(r+blur,r-blur,dist);
        if(amount<=.004)continue;
        const double k=j*W+i,p=k*3;
        rgb[int(p)]=mix(rgb[int(p)],R,amount);rgb[int(p+1)]=mix(rgb[int(p+1)],G,amount);rgb[int(p+2)]=mix(rgb[int(p+2)],B,amount);
        if(amount>.24)symbol[int(k)]=mark;
      }
    };
    auto strokeID=[](V a,V b){return abs(a[0]-b[0])<.78*abs(a[1]-b[1])?code('|'):(a[0]-b[0])*(a[1]-b[1])>0?60:code('/');};
    auto feeler=[&](int dir,bool big){
      auto base=at(0,3,big?5:1,dir*3.5);
      const double reach=(big?95:49)*(1-.43*h)*(1-.19*sin(t*2.1+dir));
      auto a=base;
      const double angle=pitch+dir*(big?.43:.76)+.20*sin(1.27*t+dir*1.71);
      for(int k=1;k<=20;k++){
        const double u=k/20.;
        const double d=reach*u,curve=angle+.141*sin(2.13*t+dir*3+3*u)+.20*u;
        V b={base[int(0)]+cos(curve)*d*cos(yaw)+dir*(.093+.22*sin(yaw))*d,
          base[int(1)]-sin(curve)*d+.13*d*u+dir*4*sin(3*t)*u,0};
        stroke(a,b,1.79-.90*u,1.65-.77*u,illumination*1.22,illumination*.95,.65*illumination,
          (1-u*.80)*.95,strokeID(a,b));
        a=b;
      }
    };
    if(close){
      for(int sign=-1;sign<=1;sign+=2)for(int i=0;i<7;i++){
        const double j=6+i*2;
        const double motion=sin(8.6*t+i*.95+sign*1.55)+.42*cos(14.6*t-i*.89);
        auto a=at(j,0,-6,5*sign),b=at(j,-3+3*motion,-12.3,sign*(10+i*.49));
        auto c=at(j,8+motion*5,-19.7+2.8*sin(t*8+i*.82),sign*(12+i*.58));
        stroke(a,b,1.68,1.27,.96*illumination,.353*illumination,.137,.97,strokeID(a,b));
        stroke(b,c,1.36,.68,1.1*illumination,.52*illumination,.192,.95,strokeID(b,c));
      }
      for(int dir=-1;dir<=1;dir+=2){feeler(dir,true);feeler(dir,false);}
      for(int n=0;n<6;n++){
        auto a=at(2,1,-4,n-3),b=at(1,12+sin(n*3+12*t)*2,-5-n*1.95+1.31*sin(t*13+n),n-3);
        stroke(a,b,1.2,.45,.93*illumination,.35,.195,.77,strokeID(a,b));
      }
    }
    auto tail=at(30);
    for(int n=-2;n<=2;n++){
      const double u=n/2.;
      auto b=at(32,-12+abs(u)*4,8.5*u+1.6*cos(t*3.1),3.2*u);
      stroke(tail,b,3.8,1.25,.86*illumination,.147,.043,.78,strokeID(tail,b));
    }
    vertexCount=0;
    // Use a depth range separate from the tank. Discard the previous
    // samples only around the animal, leaving all other sites untouched.
    const int x0=int(clip(floor(X(-93)-2),0,W)),x1=int(clip(ceil(X(93)+2),0,W));
    const int y0=int(clip(floor(Y(-101)-2),0,H)),y1=int(clip(ceil(Y(101)+2),0,H));
    for(int j=y0*MY;j<y1*MY;j++)for(int i=x0*MX;i<x1*MX;i++)zz[j*wx+i]=-6;
    const double sections=16;
    for(int j=0;j<=32;j++){
      const double s=j/32.;
      const double rad=(4.03+9.4*pow(max(0,sin((s+.012)*3.94)),.61)*(1-.39*fade(.32,.86,s)))
        *(1-.49*fade(.71,1,s))+(j>=26?1.95:0);
      const double seam=j>11&&j<31&&(j-12)%3==0;
      const double shell=rad*(seam?.848:1)*(close?1.13:1.47);
      auto a=top[int(j)],b=side[int(j)];
      for(int k=0;k<sections;k++){
        const double y=cos(k*tau/sections),z=sin(k*tau/sections);
        auto p=at(j,0,shell*y,shell*z*.654);int id=vertexCount++;
        vx[int(id)]=(X(p[0])+.5)*MX-.5;vy[int(id)]=(Y(p[1])+.5)*MY-.5;vz[int(id)]=2+p[2]*.001;
        const double light=clip(-.79*(y*a[1]+z*b[1])+.52*(y*a[2]+z*b[2]));
        const double sheen=.285*pow(light,8);
        vl[int(id)]=illumination*(.682+.247*light+sheen+.066*sin(s*48+3*y)+.096*y)*(seam?.67:1);
        if(j&&k){
          const double a=id-1-sections,b=a+1;
          triangle(a,b,id-1,1);triangle(id,b,id-1,1);
        }
      }
      if(j){
        const double a=j*sections;
        triangle(a-1,a-sections,a,1);triangle(a-1,a,a+sections-1,1);
      }
    }
    for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){
      const double k=j*W+i,p=3*k;
      double n=0,v=0;
      for(int y=0;y<MY;y++)for(int x=0;x<MX;x++){
        const double m=(j*MY+y)*wx+i*MX+x;
        if(zz[int(m)]>-3){n++;v+=lum[int(m)];}
      }
      if(!n)continue;
      const double alpha=clip(1.18*n/(MX*MY));
      v=v/n*(.93+.16*grain[int(k)])*(close?1.22:1.43);
      const double shine=.47*fade(.863,1.268,v);
      const double band=abs(i-posX*W)/(px*len);
      const bool clear=site.tint==5&&band<.18;
      for(int c=0;c<3;c++)rgb[int(p+c)]=mix(rgb[int(p+c)],clear?(c==0?.83:.78):v*dye[c]+shine,alpha*(clear?.45:1.));
      symbol[int(k)]=pick("~:ivXO%#@",v*.80+.24*grain[int(k)]);
    }
    auto base=at(2,1,5),snout=at(0,13,8);
    stroke(base,snout,3.5,.7,1.16*illumination,.258,.11,.91,strokeID(base,snout));
    if(close){
      for(int dir=-1;dir<=1;dir+=2){
        if(dir*cos(yaw)<-.4)continue;
        auto eye=at(1,1,3,dir*6);
        stroke(eye,eye,3.15,3,.114,.032,.017,1,code('@'));
        V glint={eye[0]-.8,eye[1]-1.13,0};
        stroke(glint,glint,1.54,1.54,1,.93,.74,.92,code('*'));
      }
    }
  }
