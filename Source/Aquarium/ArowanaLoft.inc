  enum Surface { skinRight=1,skinLeft,tailFin,backFin,bottomFin,wing,pelvic,whisker,feel,iris,lip,glint };
  // Each section is distance down the spine, height of back, height of
  // keel and radius. The small South American tail carries a long skirt.
  struct Section {double s,top,keel,width;};
  static constexpr Section asian[]={
    {0,.043,.037,.003},{.009,.044,.022,.014},{.022,.044,.001,.023},
    {.042,.052,-.022,.033},{.068,.064,-.044,.042},{.111,.070,-.066,.050},
    {.158,.076,-.081,.059},{.211,.086,-.089,.062},{.291,.097,-.101,.066},
    {.387,.102,-.109,.064},{.49,.104,-.106,.060},{.588,.101,-.092,.052},
    {.665,.095,-.067,.038},{.726,.082,-.044,.027},{.772,.059,-.023,.017},
    {.802,.049,-.014,.011},{.837,.049,-.013,.008},{.851,.043,-.009,.004},
    {.86,.023,.016,.0005},{1,.020,.017,.0003}
  };
  static constexpr Section amazon[]={
    {0,.045,.040,.003},{.009,.046,.027,.010},{.022,.048,.009,.018},
    {.042,.054,-.013,.025},{.068,.059,-.033,.032},{.111,.065,-.050,.042},
    {.158,.069,-.057,.044},{.211,.075,-.062,.044},{.291,.075,-.064,.044},
    {.387,.076,-.066,.041},{.49,.073,-.062,.036},{.588,.070,-.049,.031},
    {.665,.065,-.028,.026},{.726,.061,-.008,.020},{.772,.057,.004,.016},
    {.83,.053,.016,.012},{.869,.052,.024,.007},{.888,.047,.026,.005},
    {.899,.039,.035,.0005},{1,.038,.035,.0003}
  };
  void prepareHull(){
    const Section *data=kind==silver?amazon:asian;
    constexpr int count=sizeof(asian)/sizeof(*asian);
    for(int i=0,idx=0;i<=bones;i++){
      const double u=i/double(bones);
      while(idx<count-2&&u>data[idx+1].s)idx++;
      const auto &a=data[idx>0?idx-1:0],&b=data[idx],&c=data[idx+1],&d=data[idx<count-2?idx+2:count-1];
      const double ds=c.s-b.s,t=(u-b.s)/ds;
      auto spline=[&](double A,double B,double C,double D){
        return (1-t)*(1-t)*(B*(1+2*t)+(C-A)/(c.s-a.s)*t*ds)
          +t*t*(C*(3-2*t)+(B-D)/(d.s-b.s)*(1-t)*ds);
      };
      double t0=spline(a.top,b.top,c.top,d.top);
      double b0=spline(a.keel,b.keel,c.keel,d.keel);
      if(kind==gold){double dr=fade(.15,.42,u)*fade(.84,.49,u);t0-=.007*dr;b0+=.003*dr;}
      hull[i]={t0,b0,max(.0001,spline(a.width,b.width,c.width,d.width))};
    }
  }
  Loft section(double s)const{
    double idx=clip(s)*bones;int i=int(idx);if(i>=bones)return hull[bones];
    auto &a=hull[i],&b=hull[i+1];
    return {mix(a.a,b.a,idx-i),mix(a.b,b.b,idx-i),mix(a.r,b.r,idx-i)};
  }
  void trunk(){
    constexpr int count=30;
    Node prev[count+1],row[count+1];
    double a[count+1],b[count+1];
    for(int i=0;i<=count;i++){
      const double phi=(double(i)/count-.5)*pi;
      a[i]=sin(phi);b[i]=cos(phi);
    }
    for(int sign=-1;sign<=1;sign+=2){
      for(int n=0;n<=bones;n++){
        const double s=n/double(bones);if(s>(kind==silver?.902:.862))break;
        const Loft h=hull[n];const auto& p=spine[n];
        const double gill=.0026*sin(4.65*m.time+.5)*band(s,.177,.039);
        for(int i=0;i<=count;i++){
          const double v=a[i],hr=mix(h.b,h.a,.5+.5*v),radius=b[i]*(h.r+gill)*(1+.115*v*v);
          row[i]=project(p.at+(p.up*hr+p.side*(sign*radius))*length,s,v);
          if(i&&n)panel(prev[i-1],row[i-1],row[i],prev[i],sign>0?skinRight:skinLeft);
        }
        for(int j=0;j<=count;j++)prev[j]=row[j];
      }
    }
  }
  // Appendages use ray index and distance along each ray as their own
  // material coordinates. Both sides of a membrane are visible.
  template<class F> void sail(int parts,int span,int surface,const F& point){
    Node a[21],b[21];
    for(int j=0;j<=parts;j++){
      const double u=j/double(parts);
      for(int k=0;k<=span;k++){
        const double v=k/double(span);
        b[k]=project(point(u,v),u,v);
        if(k&&j)panel(a[k-1],b[k-1],b[k],a[k],surface);
      }
      for(int k=0;k<=span;k++)a[k]=b[k];
    }
  }
  void fins(){
    const bool ribbon=kind==silver;
    const double t=m.time;
    const double pump=.5+.5*cos(m.beat-4.4);
    const double tailH=ribbon?.036:.017;
    const double fH=(ribbon?.045:.103)*(.96+.065*pump+.07*m.excite);
    sail(60,14,tailFin,[&](double u,double v){
      const double a=2*u-1;
      const double base=ribbon?.863:.808;
      double reach=ribbon?.139-.046*a*a:.188-.052*a*a-.044*sq(a*a);
      reach+=.0017*cos(99*u)*(.73+.27*sin(m.beat+.21));
      double s=base+reach*v;
      double tip=sin(a*1.486)*fH;
      double h=tailH+mix(a*(ribbon?.012:.022),tip*(.985+.015*sin(93*u)),v*(1.06-.06*v));
      h+=.0048*v*sin(m.beat-6.2+2*u);
      return at(s,h,v*v*(.010*sin(5*u+m.beat-6.74)+.007*sin(t*4-5*u)));
    });
    for(int side=-1;side<=1;side+=2){
      bool upper=side>0;
      double start=ribbon?(upper?.506:.392):(upper?.654:.516);
      double stop=ribbon?.872:.809;
      sail(ribbon?88:57,9,upper?backFin:bottomFin,[&](double u,double v){
        const double base=mix(start,stop,u);
        const auto h=section(base);
        double root=(upper?h.a:h.b)-side*.013;
        // Distal outline is independent of the thickness of the hull.
        double tipX,tipY;
        if(ribbon){
          tipX=mix(start+.061,stop+.071,u)+.023*sin(pi*u);
          tipY=upper?(.092+.012*sin(pi*u)-.020*u):(-.113+.117*u*u-.008*sin(4.36*u));
          tipY+=side*(.0033*sin(2.91*m.beat-14.1*u)+.004*cos(2.8*m.beat-7.7*u));
        }else if(upper){
          tipX=.680+.157*u+.036*sin(pi*u);
          tipY=.106+.042*sin(pi*(u+.102))-.041*u;
        }else{
          tipX=.554+.270*u+.044*sin(pi*u);
          tipY=-.124+.086*sq(u)-.033*sin(pi*u+.39);
        }
        double rise=fade(-.028,.162,u)*fade(1.07,.78,u);
        if(ribbon)rise=fade(-.07,.083,u)*fade(1.23,.76,u);
        double s=mix(base,tipX,v);
        double y=mix(root, mix(root,tipY,.33+.67*rise),v);
        y+=side*.0023*v*v*sin((upper?20.:27.)*tau*u+.3);
        double sway=(ribbon?.017:.011)*v*v*sin(m.beat*1.76-4.4*v-8.1*u);
        return at(s,y,sway);
      });
    }
    for(int sign=-1;sign<=1;sign+=2){
      const double side=sign;
      const double beat=.5+.5*sin(m.beat*1.47+side*.37+.2);
      const double open=.22+.42*beat+.21*m.excite+.19*sin(.85*t-.45*side);
      // Fold the outside paddle before the turn at the end glass.
      double centre=spine[27].at.x;
      double outer=fade(.28,.595,abs(centre))*fade(.08,.65,spine[27].side.x*side*signum(centre));
      const double faceOn=fade(.53,.95,sin(spine[13].yaw));
      const double spread=clip(open+.42*faceOn,.03,.96)*(1.-.87*outer);
      sail(24,16,wing,[&](double u,double v){
        const double x0=(ribbon?.168:.188)+u*.049;
        const double h0=(ribbon?-.033:-.058)+.011*u;
        const double w=(ribbon?.200:.241)*(1.-.71*u)*(.99-.17*spread);
        const double x=x0+v*w;
        const double y=h0-v*((ribbon?.008:.019)+.069*spread-.025*faceOn)*(1.-.79*u)+.029*v*u-.021*sin(pi*v)*(1.-u)+.016*v*v*sin(m.beat-1.68*v+side);
        const double r=(ribbon?.038:.053)+v*(.030+.101*spread+.040*faceOn)*(1.-.48*u)+.016*sin(pi*v);
        return at(x,y,r*side);
      });
      // The long ventral filaments on silver arowanas trail under the belly.
      sail(19,12,pelvic,[&](double u,double v){
        double start=(ribbon?.311:.395)+u*.042;
        double reach=(ribbon?.151:.112)*(.49+.51*sq(1.-u));
        double x=start+reach*v;
        double y=(ribbon?-.054:-.086)-v*(.045+.021*beat+.006*side-.018*u)-.012*sin(v*pi);
        y+=.008*v*v*sin(5.7*t+2*u-5*v);
        return at(x,y,side*((ribbon?.013:.017)+v*(.032+.026*beat)));
      });
    }
  }
  // Sweep cylindrical filaments in the local frame. A change in yaw
  // uncovers the far barbel, even in a front-on view of the mouth.
  template<class T> void tube(int n,int surface,double r0,double r1,const T& fn){
    for(int i=0;i<n;i++){
      const double a=i/double(n),b=(i+1.)/n;
      const Vec p=fn(a),q=fn(b);
      const double ra=mix(r0,r1,a),rb=mix(r0,r1,b);
      const Node v=project(p),w=project(q);
      const double dx=w.x-v.x,dy=w.y-v.y;
      const double inv=1./sqrt(dx*dx+dy*dy+.0000001);
      auto ray=[&](const Node&pt,double f,double radius,double s){
        double aa=radius*wx/ar*camera/(camera-pt.z);
        return Node{pt.x-dy*inv*s*aa,pt.y+dx*inv*s*aa,pt.z+radius*.31,f,s};
      };
      panel(ray(v,a,ra,-1),ray(w,b,rb,-1),ray(w,b,rb,1),ray(v,a,ra,1),surface);
    }
  }
  void face(){
    bool sl=kind==silver;
    const double t=m.time;
    for(int sign=-1;sign<=1;sign+=2){
      const auto& root=spine[0];
      const double y=root.yaw,a=root.pitch;
      Vec front={cos(a)*cos(y),sin(a),cos(a)*sin(y)};
      tube(19,whisker,.0038,.00108,[&](double u){
        const double tilt=.009+.011*sin(t*1.25+.64*sign)+.005*sign+.009*root.roll;
        const double height=.040+tilt*u*u-.0024*sin(5*u+1.41*t)*u;
        const double r=sign*((sl?.005:.006)+.040*u+.005*sin(1.86*t+sign)*u);
        return root.at+(root.up*height+root.side*r+front*((sl?.064:.067)*u-.006))*length;
      });
      const double ex=sl?.066:.071,ey=sl?.0234:.022;
      const double R=sl?.017:.0206;
      auto mount=[&](double s,double h,double bump){
        auto z=section(s);
        double n=clip((h-z.b)/(z.a-z.b)*2-1,-1,1);
        double r=z.r*sqrt(max(.0,1.-n*n))*(1+.115*n*n);
        return at(s,h,sign*(r+bump));
      };
      // A shallow domed cornea with a dark pupil and an upper catchlight.
      for(int i=0;i<36;i++){
        double a=i*tau/36.,b=(i+1)*tau/36.;
        auto eyeVertex=[&](double r,double q){
          double u=r*cos(q),v=r*sin(q);
          return project(mount(ex+u*R,ey+v*R,.0005+.0097*(1.-r*r)),u,v);
        };
        for(int k=0;k<4;k++)panel(eyeVertex(k*.25,a),eyeVertex(k*.25,b),eyeVertex((k+1)*.25,b),eyeVertex((k+1)*.25,a),iris);
      }
      tube(27,lip,.00148,.00082,[&](double u){
        double s=.004+(sl?.102:.097)*u;
        double h=.038-(sl?.077:.086)*u-.0062*sin(u*pi);
        return mount(s,h,.0019);
      });
    }
  }
