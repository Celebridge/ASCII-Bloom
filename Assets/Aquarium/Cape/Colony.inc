    // The projected envelope of a tapered tube. Each stroke carries its
    // depth along the axis and across the rounded face of the branch.
    void branch(Point a,Point b,double r0,double r1,Colour pigment,int salt,bool terminal=false){
        const Point d=b-a;
        const double length=sqrt(sq(d.x)+sq(d.y));
        if(length<.00001)return;
        const Point axis=d.unit();
        const Point side{-d.y/length,d.x/length,0};
        const Point toward{-d.x*axis.z/length,-d.y*axis.z/length,sqrt(sq(axis.x)+sq(axis.y))};
        const double pitch=1./h;
        const double pad=r0+pitch;
        area(min(a.x,b.x)-pad,min(a.y,b.y)-pad,max(a.x,b.x)+pad,max(a.y,b.y)+pad,
             [&](int i,int j,double x,double y){
            double t=clip(((x-a.x)*d.x+(y-a.y)*d.y)/sq(length));
            const Point c=a+d*t;
            double dx=x-c.x,dy=y-c.y,dist=sqrt(sq(dx)+sq(dy));
            const double graininess=grain(i,j,salt);
            double radius=max(.34*pitch,mix(r0,r1,t)*(.918+.13*graininess));
            double alpha=fade(radius+.47*pitch,radius-.44*pitch,dist);
            if(alpha<.104)return;
            const double across=clip((dx*side.x+dy*side.y)/radius,-1.,1.);
            const double arc=sqrt(max(0.,1.-sq(across)));
            Point n=side*across+toward*arc;
            double z=c.z+radius*n.z;
            double glint=max(0.,n.dot(sun));
            const double furrow=.08*sin(16*across+1.8*sin(5*t+salt));
            double light=.39+.63*glint+.17*arc+.13*max(0.,-n.y)+.115*t+.22*(graininess-.45)+furrow;
            if(terminal)light+=.063;
            Colour color=pigment*light+rgb(0xf7c490)*(.18*sq(glint)+.046*t);
            if(graininess>.87&&glint>.45)color=color+rgb(0xffe3ab)*.21;
            color=between(color,rgb(0x0d3c54),.38*fade(.19,-.23,z));
            int stroke=abs(d.y)>2.2*abs(d.x)?code('|'):abs(d.x)>2.58*abs(d.y)?code('-'):
                d.y*d.x<0?code('/'):code('\\');
            if(terminal&&graininess>.49)stroke=pick("+:v;*",(graininess-.49)*2);
            else if(radius>.75*pitch){
                if(across<-.65)stroke=pick(":;(|",graininess);
                else if(across>.64)stroke=pick("!i7)}",graininess);
                else if(graininess>.44)stroke=pick("rjti7xv",glint*.65+graininess*.31);
            }
            put(i,j,z,stroke,color,2,alpha);
        });
    }
    // Depth is sampled at the attachment point before any new polyp is
    // drawn. Stems can grow out of an existing stone, not out of the water.
    Point root(double u,double top,double inset,int material=1)const{
        int i=int(clip(u*w,0,w-1));
        for(int j=max(0,int(top*h));j<h;j++)if(field[j*w+i].tag==material){
            int k=min(h-1,j+int(inset*h));
            if(field[k*w+i].tag!=material)k=j;
            return at(u,(k+.5)/h,front[k*w+i]+.002);
        }
        return at(u,1.03,.014);
    }
    void fan(Point p,double reach,double lift,double lean,double depth,Colour copper,int seed,int forks){
        // Each crown is a curved sheet with a distinct root and bowed ribs.
        // The open intervals between forks remain water all the way through.
        int tick=0;
        auto random=[&](){return grain(++tick,31,seed);};
        auto grow=[&](auto& self,Point a,double angle,double size,double radius,int generation)->void{
            const int steps=2+generation;
            double direction=angle;
            const double q=random()-.5;
            const double step=size/steps;
            for(int n=1;n<=steps;n++){
                direction=clip(direction+.405*(random()-.5)-.196*q,-1.21,1.21);
                if(generation<3)direction*=.88;
                double x=a.x+step*(sin(direction)*reach*ar+lean*ar);
                double y=a.y-step*(.15+.85*cos(direction))*lift;
                double s=(x-p.x)/(ar*reach);
                double rise=clip((p.y-y)/lift);
                const double z=mix(p.z,depth,fade(.012,.39,rise))+
                    (.039*sin(s*4+seed)+.035*q+.021*s+.024*sin(4*rise))*fade(.0,.44,rise);
                Point b{x,y,mix(a.z,z,.53)};
                const double r=radius*(1-.31*(n-1)/steps);
                const double k=.61+.31*rise+.21*random();
                branch(a,b,r,r*.88,copper*k,seed+tick,generation<=1);
                if(n>1&&generation>=2&&random()>.66){
                    const double side=random()>.5?1.:-1.;
                    const auto pin=b+Point{side*.008,-.006-.012*random(),.007};
                    branch(b,pin,.0021,.00105,copper*.92,seed+tick,true);
                }
                if(n==steps&&generation==0){
                    // The last tips turn up to catch the sun.
                    Point tip=b+Point{.001*(q-.4),-.0027-.004*random(),.002};
                    branch(b,tip,.00162,.00125,between(copper,rgb(0xffdda0),.30+.28*random()),seed+tick,true);
                }
                a=b;
            }
            if(generation==0)return;
            double split=.272+.481*random();
            const double along=.562+.26*random();
            const double other=.57+.198*random();
            self(self,a,direction*.69-split,along*size,max(.00112,radius*.68),generation-1);
            self(self,a,direction*.71+split*.87,other*size,max(.00110,radius*.655),generation-1);
        };
        double base=.107;
        Point foot=p+Point{lean*ar*base,-base*lift,0};
        foot.z=mix(p.z,depth,.34);
        branch(p,foot,.0127,.0093,copper*.68,seed);
        // Short holdfasts fan out along the substrate.
        for(int i=-3;i<=3;i++){
            const double s=i/3.;
            Point q=p+Point{.020*s,.001+.007*random(),.01+.013*random()};
            branch(p*.72+foot*.28,q,.0058,.0013,copper*(.31+.21*random()),seed+i);
            dome(q,.0048+.002*random(),.006,rgb(0x776651),seed+32+i,false);
        }
        for(int n=0;n<forks;n++){
            double direction=1.76*(double(n)/(forks-1)-.5)+.18*(random()-.5);
            double size=.247+.125*random()-.042*abs(direction);
            grow(grow,foot,direction,size,.0064+.0017*random(),5);
        }
    }
    // An irregular disc has a bright fluted rim, a folded upper face, a
    // darker pored underside and a foot in the same z-buffer as the reef.
    void table(Point foot,double reach,double height,double tilt,Colour ink,int seed){
        double rx=reach*ar,ry=.205*rx;
        Point centre=foot+Point{-.09*rx,-height,.022};
        Point split=foot+Point{.038*rx,-height*.63,.014};
        branch(foot,split,.17*rx,.103*rx,ink*.48,seed);
        for(double side:{-1.,1.})
            branch(split,centre+Point{side*rx*.37,.006,0},rx*.094,rx*.046,ink*.66,seed+13);
        const double range=ry*1.72+abs(tilt)*rx;
        area(centre.x-rx*1.32,centre.y-range,centre.x+rx*1.32,centre.y+range,
             [&](int i,int j,double x,double y){
            double u=(x-centre.x)/rx;
            double offset=(y-centre.y-tilt*(x-centre.x))/ry+.29*sq(u);
            double theta=atan2(offset,u);
            const double fold=.075*sin(theta*7+seed)+.038*sin(theta*15+seed*.3)+.031*cos(theta*26);
            double lip=1.+fold+.018*(grain(i,j,seed)-.5);
            const double r=sqrt(sq(u)+sq(offset))/lip;
            const double rim=sqrt(max(.0,sq(lip)-sq(u)));
            const double depth=centre.z+rx*(.82*offset-.036*sq(u));
            const double channels=sin(theta*42+1.5*sin(theta*7)+r*3+seed);
            const double striae=cos(58*r+2.6*channels);
            const double dust=grain(i,j,seed+7);
            if(r<1.){
                const double lit=.60+.093*channels+.12*striae+.14*dust+.083*u-.13*offset+
                    .135*noise(9*u,11*offset,seed);
                const double v=fade(.72,.98,r);
                const auto color=between(ink*lit,rgb(0xf6d4ac),v*(.16+.332*dust));
                int ch=v>.54?pick("~-+=<",dust):pick(".:;+-/xr",.46+.21*channels+.36*(dust-.5));
                put(i,j,depth+.008*fold,ch,color,4);
            }else if(rim>0.&&offset>0.&&offset<rim+.41+.037*channels){
                double f=clip((offset-rim)/.39);
                double lit=(.78-.46*f)*(.8+.20*dust+.19*channels);
                put(i,j,centre.z+rx*(.79*rim-.045*f),pick(":;i/|v",dust),ink*lit,4);
            }
        });
    }
    // A massive coral grows in lobes. Offset rows of cups follow the
    // curvature, with rims picking out the upper surface.
    void dome(Point p,double rx,double ry,Colour ink,int seed,bool coral){
        rx*=ar;
        area(p.x-rx*1.16,p.y-ry*1.16,p.x+rx*1.16,p.y+ry*1.16,[&](int i,int j,double x,double y){
            double dx=(x-p.x)/rx,dy=(y-p.y)/ry;
            const double scale=coral?1.8:1.;
            const double folds=.212*noise(4*dx,4*dy,seed+14)+.127*noise(7*dx,6*dy,seed);
            double q=sq(dx)+sq(dy)+scale*folds+.09*noise(21*dx,17*dy,seed+1);
            if(q>=1.)return;
            double dz=sqrt(1.-q),z=p.z+dz*min(rx,ry)*.88;
            double ndl=clip(.42*dx-.76*dy+.4*dz);
            double graininess=grain(i,j,seed);
            double light=.22+.55*ndl+.173*graininess+.12*dz-.66*folds;
            int glyph=pick(" ,;:~=/+vr",.61*light+.21*graininess);
            if(coral){
                double v=asin(clip(dy,-1.,1.))*ry*100;
                double u=atan2(dx,dz)*rx*94+.5*(int(floor(v))&1);
                double d=sqrt(sq(v-floor(v)-.5)+sq(u-floor(u)-.5));
                light+=.44*fade(.11,.31,d)*fade(.53,.33,d)-.16;
                glyph=d<.23?code('.'):pick("c::o+*",graininess);
            }
            put(i,j,z,glyph,ink*light,coral?4:1);
        });
    }
    // Channelling sponges on the lips of the reef. The rim is elliptical,
    // and occludes the darker hollow and the opposite wall.
    void tubes(Point start,double size,Colour ink,int seed,int count){
        for(int n=0;n<count;n++){
            const double t=2.*n/(count-1)-1.;
            double length=size*(.51+.62*grain(n,3,seed));
            double width=size*(.088+.06*grain(n,4,seed));
            Point p=start+Point{size*.3*t,.006*grain(n,1,seed),.019*grain(n,2,seed)};
            Point bend=p+Point{t*length*.27,-length*.53,.005};
            Point rim=bend+Point{t*length*.117,-length*.47,.012};
            auto pigment=ink*(.72+.33*grain(n,9,seed));
            branch(p,bend,.69*width,width,pigment,seed+n);
            branch(bend,rim,width,1.076*width,pigment,seed+2*n);
            const double lipZ=rim.z+1.29*width;
            area(rim.x-1.32*width,rim.y-width,rim.x+1.32*width,rim.y+width,[&](int i,int j,double x,double y){
                const double u=(x-rim.x)/width,v=(y-rim.y)/width-.11*t*u;
                const double r=sqrt(sq(u)+sq(2.15*v));
                if(r>1.08)return;
                double a=fade(.45,.81,r);
                auto col=between(pigment*.137,between(pigment,rgb(0xf3c176),.29),a);
                put(i,j,lipZ,a>.46?code('o'):code(':'),col,4);
            });
        }
    }
    void terrace(double u,double top,double spread,int n,int seed,Colour ink){
        const Point base=root(u,top,.047);
        for(int i=0;i<n;i++){
            const double side=(i&1)?-1.:1.;
            Point p=base+Point{spread*side*(.33+.46*grain(i,2,seed)),
                              .51*spread*(i-n*.5),.029*i};
            const double radius=spread*(.49+.46*grain(i,7,seed));
            table(p,radius,.032+spread*grain(i,9,seed)*.22,.119*side,
                  ink*(.62+.301*grain(i,3,seed)),seed+i*53);
        }
    }
    void garden(){
        // Stagger the three fans across the receding shoulder of the arch.
        const auto a=root(.809,.46,.010);
        const auto b=root(.983,.448,.017);
        const auto c=root(.905,.447,.027);
        fan(a,.094,.169,-.033,-.159,rgb(0x659a97),32,4);
        fan(b,.065,.138,.011,.018,rgb(0xc66a43),51,3);
        fan(c,.151,.272,-.051,.244,rgb(0xf58233),17,6);

        const auto teal=rgb(0x56a497),slate=rgb(0x486988),violet=rgb(0x8a6b9e);
        terrace(.762,.522,.047,4,312,teal);
        table(root(.737,.553,.026),.049,.039,-.047,teal*.78,42);
        table(root(.822,.56,.06),.042,.036,-.132,teal,53);
        table(root(.8,.641,.025),.041,.020,.058,slate,74);
        table(root(.874,.62,.022),.037,.021,.081,teal*.91,81);
        tubes(root(.941,.515,.035),.052,rgb(0xbc6636),391,6);
        tubes(root(.849,.544,.032),.046,rgb(0x987c4a),61,5);
        dome(root(.981,.54,.079),.063,.037,violet,731,true);
        dome(root(.956,.58,.091),.028,.029,violet*1.07,420,true);
        dome(root(.985,.59,.092),.032,.039,violet*.79,99,true);

        // A broken shelf of slate and loose corallites near the glass.
        for(int i=0;i<82;i++){
            double u=grain(i,7,99);
            if(u>.29&&u<.588)continue;
            double r=.003+.020*sq(grain(i,65,340));
            double base=.035+.079*grain(i,6,102);
            auto p=root(u,.853,base);
            if(p.y>1.01)continue;
            dome(p,r,r*(.65+.60*grain(i,77,490)),rgb(0x46616d)*(.49+.54*grain(i,32,42)),i+634,false);
        }
        fan(root(.11,.722,.023),.072,.144,.022,.242,rgb(0x82aaa2),94,4);
        fan(root(.037,.726,.029),.067,.109,-.02,.163,rgb(0x468184),39,3);
        terrace(.133,.798,.046,3,714,teal);
        table(root(.147,.826,.051),.049,.021,-.132,teal*.86,33);
        tubes(root(.174,.825,.025),.063,rgb(0xa26037),242,5);
        dome(root(.059,.829,.069),.054,.036,violet*.8,61,true);
        dome(root(.23,.898,.036),.046,.048,teal*.58,970,true);
        dome(root(.674,.866,.080),.042,.041,teal*.69,44,true);
        tubes(root(.744,.849,.029),.046,rgb(0xc67c4d),94,5);
        terrace(.992,.87,.041,4,889,teal);
        fan(root(.922,.891,.021),.036,.071,-.008,.328,violet,832,3);
        table(root(.989,.834,.052),.070,.034,-.116,teal*.91,67);
        table(root(.974,.935,.017),.043,.033,-.07,slate,370);
        // Tiny encrusting colonies bridge the stone and larger forms.
        for(int i=0;i<164;i++){
            const int col=int(grain(i,47,404)*(w-1));
            const int row=int((.622+.366*grain(i,19,587))*h);
            const int k=row*w+col;
            if(field[k].tag!=1||front[k]<-.11)continue;
            Point p=at((col+.5)/w,(row+.5)/h,front[k]+.003);
            Colour hue=i%3==0?rgb(0xb2894a):i%3==1?rgb(0x755989):rgb(0x469784);
            for(int n=0;n<2+i%4;n++){
                const double r=.0019+.0032*grain(n,i,1013);
                auto q=p+Point{.016*(grain(n,i,17)-.5),.009*(grain(n,i,34)-.5),.002};
                dome(q,.7*r,r,hue*(.65+.41*grain(n,i,777)),i+12*n,true);
            }
        }
    }
    void shadeContacts(){
        constexpr std::array<double,5> distances={.004,.012,.028,.052,.097};
        for(int j=1;j<h;j++)for(int i=1;i<w-1;i++){
            int k=j*w+i;
            if(!field[k].tag)continue;
            double mask=0;
            for(double step:distances){
                int col=min(w-1,i+int(w*step*.37/ar+.5)),row=max(0,j-max(1,int(h*step)));
                double diff=front[row*w+col]-front[k];
                mask+=fade(.004,.022,diff-.30*step)*fade(.267,.136,diff);
            }
            double light=1.-min(.385,mask*.128);
            auto& a=field[k];a.r=channel(a.r*light);a.g=channel(a.g*light);a.b=channel(a.b*light);
        }
    }
