    static constexpr double beginning=-1e12;
    static constexpr double stepTime=1./hz;
    struct ReturnArc {
        Point offset,velocity,acceleration;
        double start=0,duration=0,phase=0,bank=0;
        double extend(Pose& pose,double time)const{
            const double u=clip((time-start)/duration),v=1.-u;
            const double seal=v*v*v*(1.+3.*u+6.*u*u);
            const double tangent=u*v*v*v*(1.+3.*u);
            const double curve=.5*u*u*v*v*v;
            pose.p+=offset*seal+velocity*(duration*tangent)+acceleration*(sq(duration)*curve);
            pose.velocity+=offset*(-30.*sq(u*v)/duration)+velocity*(v*v*(1.+2.*u-15.*u*u))+
                           acceleration*(duration*(u*v*v*v-1.5*sq(u*v)));
            pose.acceleration+=offset*(-60.*u*v*(v-u)/sq(duration))+
                               velocity*(-12.*u*v*(3.-5.*u)/duration)+acceleration*(v*v*v-6.*u*v*v+3.*u*u*v);
            const auto& a=pose.acceleration;
            const auto& d=pose.velocity;
            pose.advance=d.length();
            pose.heading=atan2(d.z,d.x);
            pose.pitch=atan2(d.y,hypot(d.x,d.z));
            pose.bank=(d.x*a.z-d.z*a.x)/max(.000001,d.x*d.x+d.z*d.z);
            return seal;
        }
    };
    struct Swimmer {
        int type=0,ordinal=0;
        Point p,escape,acceleration;
        ReturnArc join;
        double yaw=0,pitch=0,turn=0,roll=0,speed=0,phase=0;
        double reacted=beginning,stimulus=beginning,retry=beginning,alarm=0,panic=0;
        bool swimming=false;
        int key()const{return type*79+ordinal;}
    };
    struct Movement {
        int count=0;
        std::array<Swimmer,maxAnimals> fish{};
        Point focus{.5,.44,0};
        double attention=0;
    };
    struct CursorInput {
        Point point{.5,.44,0};
        double moved=beginning,swipe=beginning,quiet=beginning;
        bool present=false,fast=false;
    };
    struct Reaction {
        Point direction;
        double strength=0;
    };
    Plan stock{};
    const ReefSpace* localReef=nullptr;
    Movement simulation{},display{};
    CursorInput cursor{};
    Pulses wakes{};
    int64_t tick=0;
    double drawn=beginning,knocked=beginning;
    bool initialized=false;

    static double lean(int key,double time,double turn){
        return clip(-.151*turn,-.51,.51)+.052*sin(1.4*time+tau*seed(key,3));
    }
    static void followLane(Swimmer &f,const Pose& base,double time){
        f.p=base.p;f.yaw=base.heading;f.pitch=base.pitch;f.turn=base.bank;f.acceleration=base.acceleration;
        f.roll=lean(f.key(),time,f.turn);f.speed=base.advance;
        f.phase=f.panic=0;f.swimming=false;f.join={};
    }
    static void arrange(Movement& m,const Plan& plan,double time){
        auto previous=m.fish;
        const int count=m.count;
        int index=0;
        m.count=0;
        for(int type=0;type<speciesCount;type++){
            if(!available(type)||species(type).action==Action::Shrimp||dragon(type))continue;
            for(int n=0;n<plan.count[type]&&m.count<maxAnimals;n++){
                const int key=type*79+n;
                while(index<count&&previous[index].key()<key)index++;
                auto& f=m.fish[m.count++];
                if(index<count&&previous[index].key()==key){
                    f=previous[index++];
                }else{
                    f={};f.type=type;f.ordinal=n;
                    followLane(f,lanePose(plan.habitat,type,n,time),time);
                }
            }
        }
    }

    static double curiosity(int type){
        if(bottom(type))return .12;
        if(sheltered(type))return .22;
        switch(species(type).action){
            case Action::School:return .94;
            case Action::Dart:return .78;
            case Action::Display:return .68;
            case Action::Glide:return .41;
            default:return .56;
        }
    }
    static double alertness(int type){
        if(bottom(type))return .46;
        if(sheltered(type))return .73;
        if(species(type).action==Action::Glide)return .64;
        return species(type).action==Action::Dart?1.:.88;
    }
    Reaction wakeAt(const Swimmer& f,Point screen,double time)const{
        Reaction strongest;
        for(int i=0;i<wakes.size();i++){
            const auto& w=wakes.list[i];
            const Point away{(screen.x-w.x)*ar,w.y-screen.y,0};
            const double distance=away.length();
            const double lag=.035+distance*.36+.098*seed(f.key(),8);
            const double age=time-w.born-lag;
            if(age<0||age>.25||w.born<=f.reacted-.25)continue;
            const double power=w.strength*fade(.62,.09,distance)*alertness(f.type);
            if(power<=strongest.strength)continue;
            Point aim=away*(1/max(.07,distance));
            aim.z=-.35-.22*seed(f.key(),9);
            strongest={aim,power};
        }
        return strongest;
    }
    static Point turnFromGlass(const Swimmer& f,double size,int id){
        const auto look=f.p+direction(f.yaw,f.pitch)*(.061+.54*f.speed);
        const auto q=toScreen(look);
        const double side=.11+.38*size,top=.073+.49*size;
        const double low=bottom(f.type)?(f.type==26?.89:.925):.91-.36*size;
        Point steer{
            .80*(fade(side+.118,side,q.x)-fade(1.-side-.118,1.-side,q.x)),
            .62*(fade(low-.080,low,q.y)-fade(top+.080,top,q.y)),
            .86*(fade(-.28,-.49,look.z)-fade(.35,.54,look.z))
        };
        if(bottom(f.type)){
            const double high=f.type==26?.761:.820;
            steer.y-=.48*fade(high,high-.07,q.y);
        }else if(id==5||id==6||id==2){
            steer.y+=.34*fade(.54,.74,q.y)*fade(.18,.34,abs(q.x-.50));
        }else if(id==7){
            const double reef=fade(.37,.69,q.x)*fade(.99,.82,q.x)*fade(.22,-.16,look.z);
            if(!sheltered(f.type))steer.y+=.44*reef*fade(.37,.60,q.y);
        }
        return steer;
    }

    void prepareReturn(Swimmer& f,const Pose& base,double time)const{
        const Point offset=f.p-base.p;
        const double distance=offset.length();
        if(distance>.079 || abs(remainder(f.yaw-base.heading,tau))>.56 || f.phase>.78)return;
        const Point velocity=direction(f.yaw,f.pitch)*f.speed-base.velocity;
        if(velocity.length()>.095)return;
        const double duration=clip(1.14+distance/max(.025,.77*base.advance),1.14,2.25);
        ReturnArc join{offset,velocity,f.acceleration-base.acceleration,time,duration,f.phase,
                       f.roll-lean(f.key(),time,f.turn)};
        // Check the recovery arc before committing. It starts with the
        // swimmer's own velocity and finishes tangent to the common lane.
        for(int i=1;i<=12;i++){
            const double at=time+duration*i/12.;
            auto path=lanePose(stock.habitat,f.type,f.ordinal,at);
            const double speed=max(.012,path.advance);
            const double turn=max(3.75,abs(path.bank)+.38);
            join.extend(path,at);
            const auto view=toScreen(path.p);
            if(path.advance<.008 || path.advance>max(.43,speed+.075) ||
               abs(path.bank)>turn || abs(path.pitch)>.77 || path.acceleration.length()>1.26 ||
               view.x<.068 || view.x>.932 || view.y<.076 || view.y>.947 ||
               view.z<-.49 || view.z>.56)return;
        }
        f.join=join;
    }

    void move(Movement& m,double time,double dt)const{
        const double since=time-cursor.moved;
        const double ease=cursor.present&&since>=0?fade(5.9,2.7,since):0.;
        const double hurry=fade(.59,.13,time-cursor.swipe);
        const double interest=ease*(1-hurry);
        m.attention+=(interest-m.attention)*min(1.,dt*(interest>m.attention?2.25:3.45));
        m.focus+=(cursor.point-m.focus)*min(1.,dt*7.);
        const auto prior=m.fish;
        std::array<Point,maxAnimals> views{};
        for(int i=0;i<m.count;i++)views[i]=toScreen(prior[i].p);

        for(int i=0;i<m.count;i++){
            auto& f=m.fish[i];
            const auto& spec=species(f.type);
            const bool floor=bottom(f.type),home=sheltered(f.type);
            const auto base=lanePose(stock.habitat,f.type,f.ordinal,time);
            const auto projected=views[i];
            const int key=f.key();
            const Point ahead=direction(f.yaw,f.pitch);
            Point seek{(m.focus.x-projected.x)*ar,(projected.y-m.focus.y)*.83,.14};
            const double gap=hypot(seek.x,seek.y);
            const double interest=m.attention*curiosity(f.type)*(.45+.55*seed(key,7))*
                                  fade(.56,.19,gap)*fade(.075,.21,gap);
            Reaction reaction=wakeAt(f,projected,time);
            Point alignment,avoid;
            double neighbours=0;
            for(int j=0;j<m.count;j++){
                if(j==i)continue;
                const auto& b=prior[j];
                const Point delta=prior[i].p-b.p;
                const double distance=delta.dot(delta);
                const bool school=f.type==b.type&&spec.action==Action::School;
                if(school&&distance<.19){
                    const double w=fade(.19,.012,distance);
                    alignment+=direction(b.yaw,b.pitch)*(b.speed*w);
                    neighbours+=w;
                }
                const double space=.67*(base.size+species(b.type).length);
                if(distance<sq(space)){
                    const double radius=sqrt(distance+.00004);
                    avoid+=delta*((space-radius)/radius);
                }
                // Only a nearby swimmer in its first stroke can pass on
                // an alarm. The smaller impulse dies out as it spreads.
                if(time-b.reacted<.36 && b.panic>.25 && distance<.083){
                    const double power=(school?.67:.46)*b.panic*fade(.083,.013,distance);
                    if(power>reaction.strength)reaction={b.escape,power};
                }
            }

            if(time-f.reacted>.97&&reaction.strength>.105+.085*seed(key,10)){
                Point escape=reaction.direction;
                escape+=ahead*.31;
                if(floor)escape.y=clip(escape.y*.11,-.065,.12);
                if(home){
                    auto refuge=shelter(stock.habitat,f.type,f.ordinal);
                    refuge.z-=.18;refuge.y-=.048;
                    escape=(toWorld(refuge)-f.p).unit()*.76+escape*.57;
                }
                f.escape=escape.unit();f.reacted=time;f.alarm=clip(reaction.strength);
            }
            const double age=time-f.reacted;
            const double dash=f.alarm*fade(.86,.25,age);
            const double agitation=dash*fade(.045,.17,age);
            f.panic+=(agitation-f.panic)*min(1.,dt*(agitation>f.panic?10.4:4.8));
            const double lure=interest*(1.-fade(.02,.22,dash));
            if(lure>.022||dash>.025)f.stimulus=time;
            if(!f.swimming&&time-f.stimulus>.10){
                followLane(f,base,time);
                continue;
            }
            f.swimming=true;
            if(f.join.duration>0){
                if(time-f.stimulus<.10)f.join={};
                else if(time>=f.join.start+f.join.duration){
                    followLane(f,base,time);
                    continue;
                }else{
                    auto path=base;
                    const double seal=f.join.extend(path,time);
                    f.p=path.p;f.yaw=path.heading;f.pitch=path.pitch;f.turn=path.bank;
                    f.speed=path.advance;f.acceleration=path.acceleration;
                    f.roll=lean(key,time,f.turn)+seal*f.join.bank;
                    f.phase=seal*f.join.phase;
                    continue;
                }
            }

            const auto returnToLane=base.p-f.p;
            const double displacement=returnToLane.length();
            Point tracking=base.velocity+returnToLane*1.78;
            if(neighbours>.01){
                const auto matching=alignment*(1/neighbours);
                tracking+=(matching-base.velocity)*.27*lure;
            }
            seek=seek.unit()*(.49*lure);
            if(floor)seek.y*=.1;
            tracking+=seek;
            const double commitment=fade(.024,.28,dash);
            const double alert=max(commitment,fade(.015,.14,lure));
            const double detour=max(alert,fade(.033,.19,displacement));
            auto steer=tracking*(1.-.92*commitment)+f.escape*(.50*commitment);
            steer+=avoid*((floor?.72:1.26)*alert)+turnFromGlass(f,base.size,stock.habitat)*detour;
            if(floor){
                steer.y=clip(steer.y,-.20,.22);
            }
            double coast=1.;
            if(localReef){
                // Lure and flight should respect the same rock as a
                // passing shoal. Turn the steering vector, not the image.
                Fish scout{};
                scout.x=f.p.x;scout.y=f.p.y;scout.z=f.p.z;scout.v=f.speed;scout.L=base.size;
                scout.ux=ahead.x;scout.uy=ahead.y;scout.uz=ahead.z;scout.lane=(key&1)?1.:-1.;
                auto intent=steer*5.;
                coast=localReef->steer<false>(scout,intent.x,intent.y,intent.z);
                steer=intent*.2;
            }
            double change=atan2(steer.z,steer.x)-f.yaw;
            change=remainder(change,tau);
            if(abs(change)>2.56&&abs(f.turn)>.63&&change*f.turn<0)change+=copysign(tau,f.turn);
            const auto approachingGlass=toScreen(f.p+ahead*.18);
            const double edge=fade(.195,.061,min(approachingGlass.x,1.-approachingGlass.x));
            const double face=fade(.463,.593,approachingGlass.z);
            const double wall=detour*max(edge,face);
            const double limit=max(spec.turn*(floor?.69:.82),abs(base.bank)+.19)+1.71*dash+.66*wall;
            const double desiredTurn=clip(change*5.6,-limit,limit);
            const double angularAcceleration=11.5+22.*dash;
            f.turn+=clip((desiredTurn-f.turn)*(8.1+5.8*dash),
                         -angularAcceleration,angularAcceleration)*dt;
            f.yaw+=f.turn*dt;
            const double pitchLimit=floor?.47:home?.62:.72;
            const double desiredPitch=clip(atan2(steer.y,hypot(steer.x,steer.z)),-pitchLimit,pitchLimit);
            f.pitch+=clip(5.5*(desiredPitch-f.pitch),-1.75,1.75)*dt;

            const double aligned=fade(-.18,.92,direction(f.yaw,f.pitch).dot(f.escape));
            const double stroke=.90+.16*sin(f.phase+spec.cadence*tau*time+key);
            const double push=dash*(.12+.27*aligned)*fade(.05,.23,age)*stroke*(floor?.54:home?.68:1.);
            const double turnDrag=1.-.31*max(alert,fade(.35,1.7,abs(change)))*fade(.47,2.45,abs(f.turn));
            const double cruise=max(.012,hypot(hypot(steer.x,steer.z),steer.y));
            const double ceiling=max(base.advance*1.28,spec.speed*(floor?1.63:home?1.44:1.57)+.058);
            const double brake=(1.-.63*wall)*coast;
            const double goal=(min(ceiling,cruise*(1.-.43*commitment))+push)*turnDrag*brake;
            const double accelerate=clip(5.65*(goal-f.speed),-.64,.71+1.02*dash);
            const auto earlier=ahead*f.speed;
            f.speed=max(.008,f.speed+accelerate*dt);
            const auto velocity=direction(f.yaw,f.pitch)*f.speed;
            f.p+=velocity*dt;
            f.acceleration=(velocity-earlier)*(1/dt);
            f.roll+=(lean(key,time,f.turn)-f.roll)*min(1.,dt*6.4);
            const double strokes=spec.cadence*tau*(.48*f.panic+.16*max(0,accelerate)*alert)*(floor?.64:1.);
            f.phase+=(strokes-clip(f.phase*.81,0.,3.2))*dt;

            if(time-f.stimulus>1.15&&f.panic<.016&&time>=f.retry){
                f.retry=time+.111;
                prepareReturn(f,base,time);
            }
        }
    }

    bool inMotion(const Movement& m,double time)const{
        if(m.attention>.002||(cursor.present&&time-cursor.moved<6.))return true;
        for(int i=0;i<wakes.size();i++)if(wakes.list[i].born>time-1.3)return true;
        for(int i=0;i<m.count;i++)if(m.fish[i].swimming)return true;
        return false;
    }
    void quietFrame(Movement& m,double time)const{
        for(int i=0;i<m.count;i++){
            auto& f=m.fish[i];
            followLane(f,lanePose(stock.habitat,f.type,f.ordinal,time),time);
        }
    }
    void travel(int64_t end){
        // No history is needed until the pointer or a ripple can influence
        // the fish. Seeking a quiet exhibit samples its lanes directly.
        if(!inMotion(simulation,tick*stepTime)){
            tick=end;
            quietFrame(simulation,tick*stepTime);
            return;
        }
        while(tick<end){
            ++tick;
            move(simulation,tick*stepTime,stepTime);
        }
    }
    void acceptPointer(Pointer p,double time){
        if(!p.inside){
            cursor.present=false;cursor.fast=false;cursor.quiet=beginning;
            return;
        }
        if(!p.moved)return;
        if(!cursor.present||time-cursor.moved>.24)cursor.fast=false;
        if(p.speed<.63){
            if(cursor.quiet==beginning)cursor.quiet=time;
            if(time-cursor.quiet>.14)cursor.fast=false;
        }else cursor.quiet=beginning;
        if(p.speed>1.08){
            if(!cursor.fast&&time-cursor.swipe>.48){
                wakes.add({p.x,p.y,min(1.2,.54+.21*p.speed),time});
                cursor.swipe=time;
            }
            cursor.fast=true;
        }
        if(!cursor.present&&simulation.attention<.006){
            simulation.focus={p.x,p.y,0.};
        }
        cursor.present=true;cursor.point={p.x,p.y,0};cursor.moved=time;
    }
    void update(const Plan& plan,double time,AquaCue cue,Pointer pointer){
        const double tap=cue.scene==int(Mode::Studio)?cue.knock:beginning;
        const bool recent=tap<=time&&time-tap<9.;
        const auto frame=int64_t(floor(time*hz+.0000001));
        const bool reset=!initialized || stock.habitat!=plan.habitat || time<drawn || time-drawn>1.;
        if(reset){
            initialized=true;stock=plan;cursor={};simulation={};wakes.clear();knocked=beginning;
            const double start=recent?tap:time;
            tick=int64_t(floor(start*hz+.0000001));
            arrange(simulation,plan,tick*stepTime);
        }
        if(recent&&knocked!=tap){
            wakes.add({cue.x,cue.y,1.35,tap});
            knocked=tap;
        }
        if(reset||time!=drawn){
            travel(frame);
            display=simulation;
            const double remainder=time-tick*stepTime;
            if(remainder>1e-8){
                if(inMotion(display,time))move(display,time,remainder);
                else quietFrame(display,time);
            }
            drawn=time;
        }
        if(stock!=plan){
            stock=plan;
            arrange(simulation,plan,tick*stepTime);
            arrange(display,plan,time);
        }
        acceptPointer(pointer,time);
        while(wakes.size()&&time-wakes[0].born>1.35)wakes.pop_front();
    }

    std::unique_ptr<Passage> currents[2];
    template<int W> void populate(Tank<W>& tank,const Plan& plan,double time,AquaCue cue,Pointer pointer,
                                  const Route* route=nullptr,const ReefSpace* reef=nullptr){
        const bool run=route&&usesSchool(plan.habitat);
        Plan local=plan;
        const int first=plan.habitat==3?10:50;
        if(run){
            local.count[first]=0;
            if(first==50)local.count[51]=0;
        }
        if(!initialized||stock.habitat!=plan.habitat)for(auto& slot:currents)slot.reset();
        localReef=reef;
        update(local,time,cue,pointer);
        localReef=nullptr;
        tank.customStock=true;tank.detail=false;tank.time=time;tank.number=display.count;tank.showTime=beginning;
        tank.habitatID=plan.habitat==1?creek:plan.habitat==0?old:garden;
        tank.wakes=wakes;tank.shy=0;tank.retreat=0;tank.extraFlow=0;
        for(int i=0;i<display.count;i++){
            const auto& q=display.fish[i];const auto& spec=species(q.type);
            const int n=q.ordinal,key=q.key(),type=q.type;
            auto& f=tank.shoal[i];f={};
            f.type=f.group=type;f.id=key;f.bias=tau*seed(key,3);f.L=lengthFor(type,n);
            f.turn=q.turn*.35;f.roll=q.roll;f.panic=q.panic;f.v=q.speed;
            f.x=q.p.x;f.y=q.p.y;f.z=q.p.z;f.yaw=q.yaw;
            f.spread=.19+.51*pulse(.94*time+f.bias);
            if(type==6)f.spread=.09+.88*fade(.59,.95,cos(.42*(time+.21*sin(.85*time+n/2))+1.88*(n/2)+.54*plan.habitat));
            if(type==14)f.spread=.43+.53*pulse(.68*time+f.bias);
            if(type==25)f.spread=.46+.50*pulse(1.77*time+f.bias);
            f.spread*=1.-.44*q.panic;
            const double rate=spec.cadence*(.88+.24*seed(key,6));
            f.beat=rate*tau*time+f.bias+.39*sin(2.17*time+f.bias)+.19*sin(3.14*time+f.bias*2.)+q.phase;
            f.nibble=pulse((type==7||type==8?9.24:3.56)*time+n);
            const double forage=(type==7||type==8?.15:type==21||type==26?.19:0)*f.nibble;
            const double headUp=type==30?.22+.052*sin(1.68*time+n):0.;
            f.tilt=q.pitch+(headUp-forage)*(1.-.83*q.panic);
            const auto forward=direction(f.yaw,f.tilt);
            f.ux=forward.x;f.uy=forward.y;f.uz=forward.z;
        }
        if(run)for(int i=0;i<(first==50?2:1);++i){
            const int type=first+i,count=plan.count[type];
            if(!count){currents[i].reset();continue;}
            if(!currents[i])currents[i]=std::make_unique<Passage>();
            currents[i]->append(tank,*route,type,count,time,cue,pointer,reef);
        }
    }
