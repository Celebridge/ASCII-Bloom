  void penguin(const Fish &f,double fi,double fj,double fk,double SZ){
    static constexpr double rings[]={-1,-.78,-.49,-.23,-.04,.052,.151,.27,.53,.78,1};
    static const auto profile=[]{
      std::array<std::array<double,2>,20> result{};
      int i=0;
      for(int side:{1,-1})for(int k=0;k<10;k++){
        double y=rings[side>0?k:10-k];
        result[i++]={y,side*sqrt(max(0.,1-y*y))};
      }
      return result;
    }();
    spectral=0;
    const auto near=clip(.53+.87*f.z);
    const auto sun=clip(.48+.27*sin(8.1*f.x+1.7*f.z+time*.59)+.17*sin(15.3*f.x-1.26*time)+.12*cos(f.y*26-time));
    const auto gain=(.39+.61*near)*(.88+.25*sun);
    const auto facing=abs(SZ);
    const auto halfX=.17+sin(.68*time+4*f.y)*.18,halfY=.42+.08*sin(6.3*f.x-time*.43),halfZ=sqrt(1-halfX*halfX-halfY*halfY);
    const auto direction=halfX*fi+halfY*fj+halfZ*fk;
    const auto lightTop=halfX*upX+halfY*upY+halfZ*upZ;
    const auto flash=pow(clip(1-abs(direction)*1.57),4);
    const auto silk=(.68+.25*sun+.18*flash)*gain;
    // Lobes are translucent silver with an unbroken black hook along
    // the ventral keel, across the caudal peduncle and up only one lobe.
    const auto fin=.089+.42*silk,tip=.151+.34*gain;
    sheet(.738,.032,.882,.117,.875,.002,.766,-.022,fin*.91,fin*1.12);
    sheet(.882,.117,.997,.171,.959,.095,.875,.002,fin,tip);
    sheet(.762,.025,.889,-.015,.874,-.111,.743,-.029,fin,tip);
    sheet(.874,-.111,.994,-.156,.943,-.072,.889,-.015,tip*1.16,fin*.64);
    sheet(.752,-.030,.891,.017,.886,-.02,.745,.03,fin,fin*.8);
    sheet(.755,.036,.894,.097,.893,.049,.768,-.025,.014,.019,3,0,.009);
    sheet(.894,.097,.981,.151,.953,.106,.893,.049,.019,.037,3,0,.01);
    sheet(.758,.046,.900,.125,.904,.096,.768,.028,.9*silk,.79*silk,2,0,.018);
    sheet(.9,.125,.999,.17,.978,.142,.904,.096,.84*silk,.60*silk,2,0,.019);
    sheet(.785,-.022,.928,.072,.926,.049,.80,-.041,.65*silk,.77*silk,2,0,.016);
    sheet(.306,.110,.516,.222,.548,.175,.505,.101,fin*1.2,tip);
    sheet(.510,.213,.627,.136,.57,.122,.477,.103,tip,fin*.8);
    sheet(.313,.121,.515,.224,.508,.206,.321,.11,silk*.62,fin*1.3,2,0,.002);
    sheet(.433,-.112,.751,-.021,.618,-.111,.52,-.207,fin,tip);
    for(int side:{-1,1})sheet(.352,-.113,.415,-.108,.473,-.169,.423,-.162,fin,tip,2,.028*side);
    sheet(.628,.056,.67,.101,.701,.085,.696,.045,fin,.86*tip);
    // Cross sections shaded by the actual three-dimensional bank angle.
    const auto base=vertexCount;
    for(int n=0;n<16;n++){
      auto [s,h,r,c]=body[n];
      const auto &prev=body[std::max(0,n-1)],&next=body[std::min(15,n+1)];
      const auto slope=(next[2]-prev[2])/(next[0]-prev[0]);
      const int j=std::min(32,int(round(s*32)));
      const auto lc=halfX*sideX[j]+halfY*sideY[j]+halfZ*sideZ[j];
      for(int q=0;q<samples;q++){
        auto [a,b]=profile[q];
        const auto normY=a*r/h,normZ=b;
        const auto ldot=clip((normY*lightTop+normZ*lc+slope*direction)/sqrt(sq(normY)+sq(normZ)+sq(slope)));
        const double fourth=sq(sq(ldot));
        const double spec=sq(sq(fourth))*fourth;
        double l=.342+.134*abs(b)+.09*(1-s)+.52*spec+.195*flash;
        l+=.135*clip(-a*2.8)-.254*max(0,a);
        l+=.042*sin(f.bias+24.3*s+21*a)*clip(1.4-abs(a))*flash;
        if(a==.151)l+=.37+.20*sun;
        if(a==.052)l-=.162;
        if(n==5)l*=.71;
        if(n==6)l+=.069;
        if(n==0)l*=.48;
        if(a==1)l=.49+.36*sun;
        if(a==-1)l+=.082;
        world(s,c+h*a,r*b,.022+gain*l);
        if(n>0 && q>0){
          const int a0=base+(n-1)*samples+q-1,b0=a0+1;
          const auto tag=(a==.151||profile[q-1][0]==.151)&&s>.17?4:1;
          // The two triangles in a strip have opposite winding. Only the
          // interior flank is closed; never cull the tips or fin membranes.
          const int front=(n>2 && n<15)?1:0;
          triangle(a0,b0,a0+samples,tag,front);
          triangle(a0+samples,b0+samples,b0,tag,-front);
        }
      }
      if(n>0){
        const auto i=base+(n-1)*samples;
        triangle(i+samples-1,i,i+2*samples-1,1);triangle(i+2*samples-1,i+samples,i,1);
      }
    }
    // The belly stripe is laid along the underside, not a screen overlay.
    for(int dir:{1,-1}){
      static constexpr double ribbon[][3]={{.425,-.106,.040},{.513,-.086,.035},{.624,-.057,.029},{.707,-.024,.021},{.781,.003,.016},{.825,.031,.011}};
      int lower=-1,upper=-1;
      for(const auto& p:ribbon){
        const auto aa=world(p[0],p[1]+.010,dir*p[2],.012,.001);
        const auto bb=world(p[0],p[1]-.022,dir*p[2],.018,.001);
        if(upper>=0){triangle(upper,lower,aa,3);triangle(bb,aa,lower,3);}
        lower=bb;upper=aa;
      }
    }
    // Build both cheeks and both pectoral fins. As a fish faces us
    // their projections meet smoothly, with no abrupt left/right swap.
    for(int S:{-1,1}){
      const auto flap=.051+.025*cos(f.beat*1.06+S*.27);
      const auto g=world(.173,.003,S*.069,gain*.72);
      const auto a1=world(.25,-.056,S*(.068+flap),gain*.43);
      const auto a2=world(.336,-.046,S*(.069+.48*flap),gain*.51);
      const auto a3=world(.259,-.004,S*.085,gain*.71);
      triangle(g,a1,a2,2);triangle(a2,a3,g,2);
      const auto look=.084,yc=.019;
      const auto iris=world(look,yc,S*.069,.013);
      int last1=0,last2=0;
      for(int j=0;j<=12;j++){
        const auto sn=sin(tau*j/12),c=cos(tau*j/12);
        const auto i=world(look+.043*c,yc+.043*sn,S*(.060+.011*c),gain*(.93+.29*sn));
        const auto mid=world(look+.026*c,yc+.026*sn,S*(.066+.008*c),.008);
        if(j){triangle(last1,i,mid,5);triangle(last1,mid,last2,5);triangle(iris,last2,mid,6);}
        last1=i;last2=mid;
      }
      if(facing>.21){
        const auto u=world(.077,.048,S*.075,.93*gain);
        const auto v=world(.065,.032,S*.074,.87*gain);
        const auto w=world(.084,.034,S*.071,1);
        triangle(u,v,w,5);
      }
    }
  }
