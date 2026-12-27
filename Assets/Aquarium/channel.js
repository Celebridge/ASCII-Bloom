function channelTerrain(W,H) {
    return reefTerrain(W,H,({base,depth,key,tag,paint,pebble,shelf,colony,
        stag,shade,pair,grain,marks}) => {
        const {abs,ceil,cos,exp,floor,hypot,log,max,min,sin} = Math;
        const clamp = t => max(0,min(1,t));
        const mix = (a,b,t) => a+(b-a)*t;
        const soft = (a,b,x) => {
            const t=clamp((x-a)/(b-a));
            return t*t*(3-2*t);
        };
        const hill = x => exp(-x*x);
        const horizon = .625;
        const bedEdge = u => horizon+.035*cos(8.5*u+.4)-.022*hill((u-.56)/.16)+.004*cos(34*u);
        const centre = t => .602-.176*hill((t-.45)/.27)+.035*soft(.68,1,t);
        const breadth = t => .027+.284*t**1.43;
        const water = pair(0x032546,0x229bb4);
        const sand = pair(0x0b273b,0xffefcc);
        const rubble = pair(0x254550,0xa19e84);

        // The seabed narrows around the far left spur and opens below the
        // viewer. The crests foreshorten with distance and break on the banks.
        for(let y=0;y<H;y++) {
            const v=(y+.5)/H;
            for(let x=0;x<W;x++) {
                const u=(x+.5)/W, n=grain(x,y,308), grainPatch=grain(x>>1,y>>1,71);
                const clearing=hill((u-.45-.16*v)/.51);
                const wash=.061+.462*(1-v)**1.58+.101*clearing+.031*cos(7*u-3*v);
                const mote=v>.10 && n<.0045?marks.dot:0;
                paint(x,y,-1.27,0,mote,water,wash+.013*(n-.5));

                const edge=bedEdge(u);
                if(v<=edge)continue;
                const t=clamp((v-edge)/(1-edge));
                const channel=(u-centre(t))/breadth(t);
                const margin=abs(channel+.065*sin(51*v+6*u)+.051*cos(107*u-13*v));
                const trail=1-soft(.67,1.19,margin);
                const curve=log(.44+.56*t)+.037*sin(12*u+3*t)+.018*sin(33*u-4*t);
                const ripple=sin(curve*(128-5*t)+.89*cos(24*u-10*v));
                const seam=soft(.12,.94,ripple)*(.65+.35*cos(22*u-3*t));
                const shadeFromBank=.16*hill((u-.22)/.118)*hill((v-.87)/.081)
                    +.20*hill((u-.79)/.119)*hill((v-.85)/.074);
                const lowCrest=.035*sin(44*t+12*u+1.8*sin(u*11+6*t))*soft(.18,.73,t);
                const filigree=soft(.65,.95,sin(12*t+36*u+2.6*sin(17*t+18*u)))*
                    soft(.21,.89,cos(13*t-14*u));
                const light=.13+.28*soft(0,.75,t)-shadeFromBank+.142*seam+lowCrest
                    +.144*(n-.5)+.054*sin(45*u+69*v)+.089*filigree;
                const z=-.67+.95*t;
                paint(x,y,z,3,0,rubble,.50*light-.04,soft(0,.16,t));
                const grains="  ..,:;+=~-";
                const trace=seam>.38 && grainPatch<.77?(n<.19?marks.low:n<.56?marks.dash:n<.84?marks.wave:marks.cross)
                    :grains.charCodeAt(floor(10*clamp(.87*n*n+.20*grainPatch+.20*seam)))-32;
                paint(x,y,z,3,trace,sand,light,(.18+.82*trail)*soft(.014,.32,t));
                // The last ridges dissolve into the blue at the far bend.
                // Stipple the material transition so it never forms a ruler edge.
                const k=y*W+x;
                if(grain(x,y,172)>soft(.01,.189,t))tag[k]=0;
                if(grain(x,y,241)>soft(.067,.394,t))key[k]=0;
            }
        }

        const haze = pair(0x154f63,0x3b8391);
        const distant = pair(0x1b4b64,0x649aa2);
        const limestone = pair(0x111c29,0x77806c);
        const blueStone = pair(0x0b182d,0x546d7a);
        const warmedStone = pair(0x1b2228,0x9b886e);
        const buff = pair(0x4c391e,0xf0c97e);
        const ochre = pair(0x4d2732,0xeaa751);
        const clay = pair(0x4b273c,0xe89983);
        const green = pair(0x173539,0x8bbb91);
        const vitreous = pair(0x174052,0x7fb8b9);
        const lilac = pair(0x281249,0xbb81c9);

        // Partly buried coral heads read as shallow silhouettes behind each
        // bend. Leave a small opening between them where the pale sand recedes.
        const floorBase=base.slice(), floorDepth=depth.slice(), floorKey=key.slice(), floorTag=tag.slice();
        const farHeads = [
            [.00,.641,.126,.105,40],[.132,.644,.082,.046,88],[.237,.663,.077,.113,33],
            [.307,.675,.100,.078,81],[.432,.660,.064,.031,42],[.646,.633,.068,.053,23],
            [.739,.635,.093,.083,94],[.861,.641,.096,.107,87],[.967,.643,.116,.082,85]
        ];
        for(const [u,v,w,h,seed] of farHeads) {
            const z=-1.10+(v-.64)*2.7;
            pebble(u,v,w,h,z,haze,seed);
            shelf(u+w*.19,v-h*.69,w*.71,h*.29,z+.023,distant,seed+17);
            if(h>.065)stag(u-w*.22,v-h*.51,w*.52,h*.57,z+.04,haze,seed+51,6);
        }
        for(let y=0;y<H;y++)for(let x=0;x<W;x++) {
            const i=y*W+x;
            if(tag[i]!==1 || depth[i]>-.98)continue;
            const u=(x+.5)/W,v=(y+.5)/H,j=3*i;
            const edge=bedEdge(u), t=clamp((v-edge)/(1-edge));
            const distanceWash=.48+.36*soft(.535,.681,v);
            const burial=soft(.014,.145,t);
            for(let c=0;c<3;c++){
                const hazed=mix(base[j+c],mix(water[0][c],water[1][c],.18),distanceWash);
                base[j+c]=mix(hazed,floorBase[j+c],burial);
            }
            if(burial>0){
                depth[i]=floorDepth[i];key[i]=floorKey[i];tag[i]=floorTag[i];
            }else{
                tag[i]=0;
                if(grain(x,y,102)<.84)key[i]=0;
            }
        }

        // Work in picture-height units, with positive Z towards the glass.
        // The camera looks down at the reef so we can see the tops of rocks,
        // the dark bevel beneath a coral rim, and the sand under its foot.
        const aspect=16/9, pitch=.41, forward=.912;
        function project(origin,p) {
            const [x,y,z]=p;
            return [origin[0]+x/aspect,origin[1]+pitch*z-forward*y,
                    origin[2]+2.05*(forward*z+pitch*y)];
        }
        function mesh(origin,ink,seed,coral=false) {
            return function triangle(a,b,c){
                const ab=b.map((value,i)=>value-a[i]), ac=c.map((value,i)=>value-a[i]);
                const nx=ab[1]*ac[2]-ab[2]*ac[1], ny=ab[2]*ac[0]-ab[0]*ac[2], nz=ab[0]*ac[1]-ab[1]*ac[0];
                const normal=hypot(nx,ny,nz);
                if(normal<1e-10 || pitch*ny+forward*nz<=0)return;
                const up=ny/normal;
                const sun=clamp((-.47*nx+.82*ny+.32*nz)/normal);
                const [au,av,az]=project(origin,a),[bu,bv,bz]=project(origin,b),[cu,cv,cz]=project(origin,c);
                const det=(bu-au)*(cv-av)-(cu-au)*(bv-av);
                if(abs(det)<1e-9)return;
                const l=max(0,floor(W*min(au,bu,cu))),r=min(W,ceil(W*max(au,bu,cu)));
                const t=max(0,floor(H*min(av,bv,cv))),d=min(H,ceil(H*max(av,bv,cv)));
                for(let j=t;j<d;j++)for(let i=l;i<r;i++){
                    const u=(i+.5)/W-au,v=(j+.5)/H-av;
                    const wb=(u*(cv-av)-v*(cu-au))/det,wc=((bu-au)*v-(bv-av)*u)/det,wa=1-wb-wc;
                    if(min(wa,wb,wc)<-.00006)continue;
                    const k=j*W+i, z=wa*az+wb*bz+wc*cz;
                    if(tag[k]!==3 && z<depth[k]-.00001)continue;
                    const x=wa*a[0]+wb*b[0]+wc*c[0],y=wa*a[1]+wb*b[1]+wc*c[1],p=wa*a[2]+wb*b[2]+wc*c[2];
                    const fleck=grain(i,j,seed), coarse=grain(i>>2,j>>1,seed+8);
                    const layers=sin(190*(y+.19*x-.12*p)+1.07*sin(39*x-25*p+seed));
                    const fissure=soft(.926,.992,abs(sin(55*x+29*p+9*y+1.62*sin(32*y-41*p))));
                    const seam=soft(.58,.99,layers)*(.46+.54*coarse);
                    const occlusion=soft(-.016,.047,y);
                    const porosity=soft(.56,.94,coarse)*soft(.22,.91,fleck);
                    const overhang=max(0,-up);
                    const mortar=coral?.066*seam:.21*seam*(.66+.34*(1-abs(up)));
                    const face=(coral?.22:.17)+.46*sun+.13*max(0,up)+.14*occlusion
                        +(fleck-.5)*.14-mortar-.17*fissure*(.18+.82*porosity)-.16*overhang;
                    const warm=max(0,up)*sun, shadow=(1-sun)*(.56+.44*max(0,-up));
                    const tex=porosity>.36?marks.ring:coral&&fleck>.76?marks.cross:seam>.42?
                        (fleck<.46?marks.dash:marks.low):fissure>.32?marks.down:fleck<.28?marks.dot:marks.colon;
                    for(let ch=0;ch<3;ch++){
                        const pigment=mix(ink[0][ch],ink[1][ch],clamp(face));
                        const tint=ch===0?1+.18*warm-.27*shadow:ch===1?1+.08*warm-.065*shadow:1-.14*warm+.16*shadow;
                        base[3*k+ch]=clamp(pigment*tint);
                    }
                    depth[k]=z;key[k]=tex;tag[k]=1;
                }
            };
        }

        function join(triangle,lower,upper){
            for(let i=0;i<lower.length;i++){
                const next=(i+1)%lower.length;
                triangle(lower[i],upper[i],upper[next]);
                triangle(lower[i],upper[next],lower[next]);
            }
        }

        function ring(center,radiusX,radiusZ,steps,angle,irregular){
            return Array.from({length:steps},(_,i)=>{
                const a=angle+i*2*Math.PI/steps;
                const bump=irregular(a,i);
                return [center[0]+radiusX*cos(a)*bump[0],center[1]+bump[1],center[2]+radiusZ*sin(a)*bump[0]];
            });
        }

        function shadow(u,v,w,h,weight,surface=3,z=0){
            const l=max(0,floor(W*(u-2.3*w))),r=min(W,ceil(W*(u+2.3*w)));
            const t=max(0,floor(H*(v-2.3*h))),b=min(H,ceil(H*(v+2.3*h)));
            for(let j=t;j<b;j++)for(let i=l;i<r;i++){
                const k=j*W+i;
                if(tag[k]!==surface || (surface===1 && abs(depth[k]-z)>.19))continue;
                const x=((i+.5)/W-u)/w,y=((j+.5)/H-v)/h;
                const shade=weight*exp(-x*x-y*y);
                base[3*k]*=1-shade;
                base[3*k+1]*=1-.83*shade;
                base[3*k+2]*=1-.60*shade;
            }
        }

        function boulder(origin,w,h,d,ink,seed){
            const triangle=mesh(origin,ink,seed);
            const steps=12;
            const rings=[
                [.75,-.15,.025], [.99,.12,-.04], [.94,.26,.011], [1.0,.42,.021],
                [.79,.72,-.083], [.56,.87,-.13], [.19,.99,-.23]
            ].map(([radius,y,slide],level)=>ring([w*slide*aspect,h*y,0],w*radius*aspect,d*radius,steps,seed*.71,
                (a,i)=>[.89+.22*grain(i,31,seed)+.11*grain(i,level,seed+32),h*(.15*(grain(i,level,seed+96)-.5)+.06*sin(a*3+seed))]));
            for(let i=1;i<rings.length;i++)join(triangle,rings[i-1],rings[i]);
            const crown=[-.19*w*aspect,h*1.008,0];
            const top=rings[rings.length-1];
            for(let i=0;i<steps;i++)triangle(crown,top[(i+1)%steps],top[i]);
        }

        function tube(triangle,a,b,r1,r2,twist){
            const flat=()=>[1,0];
            const cap=ring(b,r2,r2,7,twist+.16,flat);
            join(triangle,ring(a,r1,r1,7,twist,flat),cap);
            for(let i=0;i<cap.length;i++)triangle(b,cap[(i+1)%cap.length],cap[i]);
        }

        function table(origin,w,h,d,ink,seed,tilt){
            const triangle=mesh(origin,ink,seed,true);
            const trunk=mesh(origin,shade(ink,.73),seed+1,true);
            const span=w*aspect, thick=.012+.159*w;
            const [u,v,z]=origin;
            // The light comes from upper left. The canopy's broad shadow
            // and the root's tight contact shadow both fall on the reef face.
            shadow(u+w*.23,v+d*.12,w*.68,d*.41,.32,1,z);
            shadow(u+w*.055,v+d*.16,w*.30,d*.23,.40,1,z);
            const knee=[-.17*span,.38*h,.25*d], near=[-.36*span,.67*h,.36*d], far=[.24*span,.68*h,-.13*d];
            tube(trunk,[.095*span,-.019,.072*d],knee,.19*span,.137*span,seed);
            tube(trunk,knee,near,.125*span,.081*span,seed*.77);
            tube(trunk,knee,far,.109*span,.061*span,seed*.94);
            tube(trunk,near,[-.44*span,h-thick*.55,.41*d],.079*span,.059*span,seed*.7);
            tube(trunk,far,[.28*span,h-thick*.47,-.24*d],.059*span,.040*span,seed*.5);
            const steps=28, off=seed*.073;
            const rim=[
                [.42,-1.32],[.76,-.92],[.96,-.41],[1.0,.07],[.79,.42],[.39,.57],[.11,.51]
            ].map(([r,e],level)=>ring([-.12*span,h+thick*e,0],span*r,d*r,steps,off,
                (a,i)=>[.91+.100*sin(5*a+seed)+.065*sin(11*a-seed)+.035*cos(17*a+seed),
                        tilt*r*span*cos(a)+thick*(.32*sin(6*a+seed)+.31*(grain(i,level,seed)-.5))]));
            for(let i=1;i<rim.length;i++)join(triangle,rim[i-1],rim[i]);
            for(let i=0;i<steps;i++){
                const next=(i+1)%steps;
                triangle([-.08*span,h-thick*1.41,0],rim[0][i],rim[0][next]);
                triangle([-.13*span,h+thick*.58,0],rim[6][next],rim[6][i]);
            }
        }

        function branch(origin,w,h,ink,seed){
            const triangle=mesh(origin,ink,seed,true);
            const pale=mesh(origin,shade(ink,1.11),seed+13,true);
            for(let k=0;k<10;k++){
                const a=(k+.42*grain(k,7,seed))*2.4;
                const radius=w*(.34+.66*grain(k,8,seed));
                const x=radius*cos(a)*aspect,z=radius*.63*sin(a);
                const tip=h*(.61+.4*grain(k,4,seed));
                const fork=[.61*x,.53*tip,.61*z];
                const trunk=.008+.030*w+.004*grain(k,2,seed);
                tube(triangle,[x*.22,-.014,z*.22],fork,trunk,trunk*.83,a);
                for(let n=0;n<3;n++){
                    const bend=.74*k+2.1*n;
                    const mid=[x+.24*w*cos(bend),tip*(.68+.10*n),z+.22*w*sin(bend)];
                    const end=[mid[0]+.11*w*cos(2*bend),tip*(.90+.063*n),mid[2]+.21*w*sin(bend)];
                    tube(triangle,fork,mid,trunk*.75,trunk*.48,a);
                    tube(pale,mid,end,trunk*.49,trunk*.36,bend);
                }
            }
        }

        const rockBeds=[
            // x, base y, depth, radius, height, horizontal depth, ink, salt
            [.08,.804,-.61,.135,.135,.082,blueStone,183],
            [.185,.817,-.52,.105,.112,.079,limestone,61],
            [.03,.908,-.31,.161,.151,.102,blueStone,19],
            [.171,.919,-.19,.118,.138,.077,warmedStone,91],
            [.071,1.019,.094,.161,.162,.116,limestone,15],
            [.233,.991,.072,.104,.108,.086,blueStone,47],
            [.305,.951,.016,.044,.037,.036,warmedStone,98],
            [.644,.774,-.604,.071,.054,.040,blueStone,369],
            [.755,.810,-.484,.105,.106,.067,limestone,307],
            [.876,.794,-.55,.128,.122,.082,blueStone,73],
            [.972,.868,-.347,.137,.140,.095,limestone,169],
            [.837,.906,-.195,.100,.097,.079,warmedStone,59],
            [.979,.991,.030,.147,.141,.103,blueStone,47],
            [.900,1.028,.143,.119,.118,.095,limestone,139],
            [.763,.899,-.13,.036,.042,.033,warmedStone,194]
        ];
        for(const [u,v,,w,,d] of rockBeds) {
            shadow(u+.091*w,v+.16*d,w*.77,.33*d,.285);
            shadow(u+.047*w,v+.085*d,w*.56,.19*d,.34);
        }
        for(const [u,v,z,w,h,d,ink,seed] of rockBeds)boulder([u,v,z],w,h,d,ink,seed);

        function onStone(id,side,near,lift){
            const [u,v,z,w,h,d]=rockBeds[id];
            return project([u,v,z],[side*w*aspect,h*lift,near*d]);
        }
        table(onStone(0,-.47,-.18,.77),.072,.074,.035,green,34,-.07);
        branch(onStone(1,-.33,-.15,.79),.055,.111,vitreous,178);
        table(onStone(1,.21,.38,.74),.048,.083,.030,ochre,37,.15);
        table(onStone(2,.13,.42,.81),.085,.104,.047,buff,91,-.10);
        branch(onStone(3,-.21,.28,.83),.060,.096,green,154);
        table(onStone(3,.37,.48,.78),.069,.102,.045,vitreous,22,.14);
        table(onStone(4,-.16,.27,.76),.104,.115,.067,clay,49,-.20);
        table(onStone(4,.26,.40,.80),.039,.093,.028,ochre,53,.12);
        branch(onStone(5,-.03,.04,.86),.071,.110,ochre,56);
        table(onStone(5,.23,.63,.73),.064,.093,.037,green,57,.16);

        table(onStone(7,-.13,.43,.76),.039,.052,.022,buff,32,.09);
        table(onStone(8,.22,.35,.82),.078,.095,.046,green,62,-.15);
        branch(onStone(9,.39,.28,.86),.068,.128,vitreous,86);
        table(onStone(10,.07,.42,.78),.089,.107,.056,vitreous,79,.16);
        table(onStone(11,-.18,.49,.78),.083,.121,.055,buff,73,-.105);
        branch(onStone(11,.46,-.13,.80),.051,.085,green,64);
        table(onStone(12,.34,.42,.77),.063,.091,.047,ochre,15,.12);
        table(onStone(13,.30,.45,.68),.091,.105,.057,clay,29,-.14);
        table(onStone(13,-.42,.38,.72),.061,.078,.035,ochre,51,.085);
        branch(onStone(13,.45,.68,.58),.070,.117,vitreous,82);

        // Living crusts and broken chips belong to the rock faces and the
        // loose sand respectively. Keep the brightest flecks close to shore.
        for(const [id,side,near,lift,w,h,ink,salt] of [
            [1,-.42,.49,.57,.032,.023,clay,148],[3,-.37,.64,.39,.033,.029,lilac,44],
            [4,.47,.58,.57,.038,.026,green,38],[5,-.45,.50,.48,.028,.023,buff,274],
            [8,-.22,.57,.44,.028,.022,lilac,45],[10,-.54,.52,.54,.038,.024,green,39],
            [12,-.38,.63,.49,.042,.029,lilac,9],[13,-.44,.36,.78,.040,.032,vitreous,126]
        ]){
            const [u,v,z]=onStone(id,side,near,lift);
            colony(u,v,w,h,z+.017,ink,salt,true);
        }
        for(let n=0;n<82;n++){
            const side=n%2?-1:1, progress=grain(n,31,183),v=.729+progress*.30;
            const w=.0014+.0085*grain(n,8,186)**3;
            const edge=side<0?.275+.092*progress:.651+.273*progress;
            const u=edge+side*(.144*grain(n,11,73)-.084);
            const ink=n%4===0?buff:n%3===0?blueStone:warmedStone;
            const z=-.44+.59*progress;
            if(w>.005){
                shadow(u+.17*w,v,w,.42*w,.22);
                boulder([u,v,z],w,.78*w,.75*w,ink,n+20);
            }else{
                pebble(u,v,w,w*(.48+.47*grain(n,6,59)),z,ink,n+20);
            }
        }
    });
}
