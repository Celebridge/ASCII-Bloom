float Passage::advance(double now)const{
    double progress=std::max(0.,now-epoch);
    float speed=(back?-1.f:1.f)/float(shortPath?inbound:outbound);
    if(bend.seconds>0){
        if(progress<bend.seconds)return mix(start,bend.join,smooth(0,bend.seconds,progress));
        return saturate(bend.join+speed*float(progress-bend.seconds));
    }
    return saturate(start+speed*float(progress));
}
Point Passage::position(double now)const{
    float f=advance(now);
    float elapsed=std::max(0.f,float(now-epoch)),D=bend.seconds;
    if(!D||elapsed>=D)return pathAt(shortPath,f);
    // While changing direction, carry the original forward velocity into a
    // short bank. Join the reversed tangent smoothly without flipping in place.
    float u=elapsed/D;
    auto target=pathAt(shortPath,advance(epoch+D));
    float dv=(back?-1.f:1.f)*.013f/float(shortPath?inbound:outbound);
    Point v1=delta(pathAt(shortPath,bend.join+dv),pathAt(shortPath,bend.join-dv));
    Point q=lerp(bend.p,target,u*u*(3-2*u));
    q=plus(q,bend.v,D*sq(1-u)*u);
    q=plus(q,v1,-D*sq(u)*(1-u)/.026f);
    return plus(q,bend.side,16*sq(u)*sq(1-u));
}
void Passage::seek(Phase p,double now){
    back=p.returning;shortPath=back;
    epoch=now;start=p.trip;bend={};
}
void Passage::present(Stage stage,double now){
    if(stage==Stage::Idle || back==(stage==Stage::Locked))return;
    auto old=frame(now);
    start=old.trip;epoch=now;back=stage==Stage::Locked;bend={};
    shortPath=back;
    if(start==0.f || start==1.f)return;
    // An unlock during the short descent must still visit the sky. Rejoin
    // the outer loop in its first quarter. Conversely a lock on the long
    // tour takes a shortcut home instead of replaying half the sky backwards.
    if(start<.016f)return;
    float distHome=len(physical(delta(home,old.center)));
    float join=back?.225f:mix(.13f,.248f,smooth(26,231,distHome));
    if(back && distHome<65)join=.13f;
    if(!back && distHome<65)join=.076f;
    auto end=pathAt(shortPath,join);
    auto pull=physical(delta(end,old.center));
    float dist=len(pull);
    float dt=std::clamp(dist/55.f,.78f,5.95f);
    auto side=normal(unitVec(dist>20?pull:old.forward));
    if((old.center.y<95&&side.y<0)||(old.center.y>=95&&side.y>0))
        side={-side.x,-side.y};
    // Keep even the earliest interruption on-screen during a bank.
    auto velocity=old.forward;
    float room=std::min({old.center.x-12.f,562.f-old.center.x,
                         (old.center.y-6.f)*aspect,(195.f-old.center.y)*aspect});
    velocity=plus({},velocity,std::clamp(4.4f*room/(dt*std::max(1.f,len(velocity))),.15f,1.f));
    bend={old.center,logical(velocity),logical(plus({},side,std::min(36.f,dt*10.f))),dt,join};
}
Phase Passage::frame(double now)const{
    Phase f;
    f.trip=advance(now);f.returning=back;
    f.age=float(fmod(now,4096.));f.center=position(now);
    auto velocity=[&](double t){
        auto a=std::max(t-.018,epoch),b=std::max(t+.018,a+.0001);
        return plus({},physical(delta(position(b),position(a))),float(1/(b-a)));
    };
    f.progressRate=(back?-1.f:1.f)/float(shortPath?inbound:outbound);
    f.forward=velocity(now);
    if(now==epoch&&bend.seconds>0)f.forward=physical(bend.v);
    Point v0=unitVec(velocity(now-.116)),v1=unitVec(velocity(now+.116));
    f.roll=std::clamp(cross(v0,v1)*1.85f,-1.f,1.f);
    return f;
}
Phase sample(double t){
    Passage sim;Phase dark;dark.trip=0;dark.returning=true;
    sim.seek(dark,0);
    if(t>=unlockAt)sim.present(Stage::Desktop,unlockAt);
    if(t>=lockAt)sim.present(Stage::Locked,lockAt);
    auto f=sim.frame(t);f.sky=fmod(7.5+t*.5,wavePeriod);return f;
}
Pose pose(Phase p){
    float f=p.trip,t=p.age;
    float light=p.returning?smooth(.002f,.064f,f):smooth(0,.015f,f);
    float power=p.returning?smooth(.081f,.156f,f):smooth(.015f,.037f,f);
    float still=p.returning?smooth(.946f,1.f,f):smooth(.974f,1.f,f);
    Point spot=p.center;
    spot.x+=treeWind(p.sky)*smooth(.94f,.997f,f);
    // In local coordinates the nose points up (0,-1). Measure the true
    // tangent in screen units, including the little side-to-side excursions.
    if(f>.938f){
        auto branchOffset=[&](float dt){
            return treeWind(p.sky+p.skyRate*dt)*smooth(.94f,.997f,f+p.progressRate*dt);
        };
        p.forward.x+=(branchOffset(.01667f)-branchOffset(-.01667f))/.03334f;
    }
    float heading=atan2f(p.forward.x,-p.forward.y);
    if(len(p.forward)<.08f)heading=f>.9f?-.51f:(p.returning?pi:0);
    float perchAngle=-.51f+.024f*sinf(t*1.9f);
    float yaw=heading+std::remainder(perchAngle-heading,2*pi)*smooth(.10f,.90f,still);
    float beat=t*2*pi*2.13f+.82f*sinf(t*3.04f)+.33f*sinf(t*5.49f);
    float wings=.36f+.64f*powf(.5f+.5f*sinf(beat),.51f);
    // A brief stretched glide breaks up the wingbeats. Both wings fold
    // and settle at the branch, with the occasional small opening.
    float glide=smooth(.52f,.96f,sinf(t*1.49f+.7f*sinf(t*.93f)));
    wings=mix(wings,.92f+.035f*sinf(beat),glide*.85f);
    float rest=.45f+.046f*sinf(t*2.05f)+.26f*powf(.5f+.5f*sinf(t*1.13f),9.f);
    return {spot,yaw,mix(wings,rest,still),power,light,p.roll*(1-still),still};
}
