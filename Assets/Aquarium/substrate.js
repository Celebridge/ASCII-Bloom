// The river bed, leaf litter and coral rubble are geometry, not a screen
// grain effect. This pass runs at build time and leaves the six-byte Site
// format unchanged. Every mark is chosen on the final character grid.
function laySubstrate(W,H,layout,field) {
    const {base,depth,tag,key}=field, N=W*H;
    const {max,min,floor,ceil,abs,cos,sin,sqrt,pow,hypot,imul,exp}=Math;
    const A=16/9, TAU=Math.PI*2, ix=1/W, iy=1/H;
    const forest=layout===8, garden=layout===2, amber=layout===0||layout===3;
    const marine=layout>=9, slope=layout===10, bay=layout===11, close=layout===3;
    const clip=(x,a=0,b=1)=>min(b,max(a,x)),mix=(a,b,t)=>a+(b-a)*t;
    function fade(a,b,x){const d=clip((x-a)/(b-a));return d*d*(3-2*d);}
    const bell=t=>exp(-t*t);
    const code=c=>c.charCodeAt(0)-32;
    const mark=(s,t)=>code(s[clip(floor(t*s.length),0,s.length-1)]);
    let rng=1473035+layout*1999;
    const rand=()=>((rng=(imul(rng,1664525)+1013904223)>>>0)/4294967296);
    const pattern=Float32Array.from({length:65536},()=>rand()*2-1);
    function noise(x,y) {
        const j=floor(x),k=floor(y);
        x-=j;y-=k;x*=x*(3-2*x);y*=y*(3-2*y);
        const a=(k&255)<<8,b=((k+1)&255)<<8,c=j&255,d=(j+1)&255;
        return mix(mix(pattern[a+c],pattern[a+d],x),mix(pattern[b+c],pattern[b+d],x),y);
    }
    const colour=hex=>[(hex>>16)/255,((hex>>8)&255)/255,(hex&255)/255];
    const palettes=amber?[0x4b231a,0x6c3529,0x89442d,0xbe6e38,0xca9558,0xe6ac6a,0x8c6650,0x445054]:
        garden?[0x303333,0x494638,0x66553b,0x8c7653,0xb5a982,0xeae0b9,0x736e5d,0x434e3d]:
        forest?[0x28191a,0x55331f,0x76442a,0x785439,0xb17a40,0xce9d68,0x656152,0x39383a]:
        slope?[0x111834,0x242342,0x232b59,0x345882,0x417298,0x6597a9,0x806a99,0x35416c]:
        [0x163942,0x364452,0x47777c,0x859988,0xbbac80,0xe4dbba,0xb68774,0xdbbe8f];
    const gravel=palettes.map(colour);
    const sand=colour(amber?0xf38c41:garden?0xd4b887:forest?0xce9151:bay?0xd3d9be:slope?0x52819a:0xf6dab1);
    const water=colour(amber?0x4a2924:garden?0x0f3230:forest?0x371e1c:slope?0x071731:0x114352);
    const horizon=close?.234:amber?.717:forest?.734:garden?.601:slope?.790:bay?.699:.685;
    function coat(k,ink,amount,alpha=1) {
        const p=k*3;
        for(let j=0;j<3;j++)base[p+j]=mix(base[p+j],clip(ink[j]*amount),alpha);
    }
    function darken(k,factor) {
        const p=3*k; base[p]*=factor; base[p+1]*=factor; base[p+2]*=factor;
    }
    const grit='  .,:;-~+txo0XMW';
    const rock=' .,:;i+/~rvxo0XW';
    const value=k=>.29*base[k*3]+.60*base[k*3+1]+.11*base[k*3+2];

    // Approximate the contact area of roots, banks and reef overhangs.
    // We want grains to collect along their edges, with still, open sand
    // in the middle of the path. Ignore the open-water silhouette.
    const contacts=new Float32Array(N);
    function contact(k,i,j,range) {
        let a=0;
        const d=max(1,Math.round(range*W)), b=max(1,Math.round(range*H));
        for(let t=1;t<5;t++){
            const u=d*t,v=W*b*t;
            const solid=p=>tag[p]!==0&&tag[p]!==3&&depth[p]>-.88;
            if(j>b*t&&solid(k-v))a+=.27/t;
            if(i>=u&&solid(k-u))a+=.34/t;
            if(i+u<W&&solid(k+u))a+=.24/t;
            if(i+u<W&&j>b*t&&solid(k+u-v))a+=.22/t;
        }
        return clip(a);
    }

    // A tilted sand plane. The view scale grows along the ray to the front
    // glass. Ripples and bands are sampled in that plane, never in screen
    // rows. The far end should read as silt, not as equally sized dots.
    function bed() {
        const start=floor(H*max(0,horizon-.096));
        const dark=forest?.22:slope?.42:.37;
        for(let j=start;j<H;j++){
            const y=(j+.5)*iy;
            const row=clip((y-horizon)/(1-horizon));
            const scale=.225+.775*row;
            const z=(1-scale)/scale;
            const air=fade(.045,.44,row);
            for(let i=0;i<W;i++) {
                const k=j*W+i;
                if(tag[k]!==3)continue;
                const x=(i+.5)*ix,u=(x-.51)*A/scale;
                const tex=noise(5*u,7*z);
                const fleck=noise(19*u+4*tex,37*z);
                const broad=.53*tex+.34*fleck+.13*noise(51*u,57*z);
                const d=contact(k,i,j,.005+.007*row)*fade(.035,.46,row);contacts[k]=d;
                const crest=sin(29*z+2*cos(u*8)+2.1*tex+3*u);
                const gritline=fade(.36,.98,crest);
                const deep=bell((row-.22)/.20);
                const local=.5+.5*noise(32*u+3,72*z);
                const particles=rand(),salt=rand();
                let signal=(particles-.5)*(.09+.22*row)+.165*broad+.10*gritline-.043;
                // Warm mica and charcoal under the same directional light.
                const shadow=1-d*(.36+.11*local);
                const mica=(.31+.65*row)*fade(.865,.996,salt)*(.32+.75*local);
                const glint=.22*mica;
                const bias=amber?.17:garden?.24:marine?.26:.32;
                const sandLight=dark+.26*fade(.06,.55,row)+.14*broad+.105*crest;
                const body=value(k);
                let f=(.76+bias+signal+(amber?-.035:0.))*(.94-.13*deep)+.033*local;
                if(close)f*=1.04;
                const chroma=rand();
                const amount=air*(amber?.22:garden?.17:forest?.14:.20);
                const weight=clip(1.58*body+.085,.11,1);
                for(let c=0;c<3;c++){
                    const v=base[3*k+c];
                    const grainColour=chroma<.36?water[c]:sand[c];
                    let t=mix(v*f,sand[c]*sandLight,amount*weight);
                    t+=weight*(glint*(.60*grainColour+.45)+.065*(chroma-.5)*grainColour)*air;
                    base[3*k+c]=clip(t*shadow*(1-.16*fade(.88,1,row)));
                }
                const density=clip(.105+.40*particles+.22*broad+.09*gritline+.145*row);
                if(air>.05 && salt<air*(.51+.31*row)){
                    key[k]=mark(grit,clip(density*.85-.18+.08*d));
                }
                if(salt>.845 && mica>.2 && air>.2)
                    key[k]=mark('.*o+vsxO',mica);
                if(particles<.013*row){
                    darken(k,.61);key[k]=code('.');
                }
                if(!close && (garden||amber)) {
                    // A sand lane in the distance lies behind the fish.
                    depth[k]=min(depth[k],-.18+.605*fade(.08,.74,row));
                }
            }
        }
    }
    // Each chip has a distinct cross-section, a buried edge, a cast shadow
    // and a mineral face. Work in picture heights so it never becomes a
    // horizontal dash on an unusually dense grid.
    function pebble(cx,cy,width,height,angle,tint,seed,amount,kind) {
        const r=max(width,height)*1.43,ca=cos(angle),sa=sin(angle);
        const x0=max(0,floor((cx-1.33*r/A)*W)),x1=min(W,ceil((cx+r/A)*W));
        const y0=max(0,floor((cy-r)*H)),y1=min(H,ceil((cy+1.06*r)*H));
        const flare=.46+.41*rand(),band=rand()>.72&&width>.0055;
        const slip=(rand()-.5)*.49,veinTilt=(rand()-.5)*1.65;
        const edge=.78+.20*rand();
        for(let j=y0;j<y1;j++)for(let i=x0;i<x1;i++){
            const k=j*W+i;
            if(tag[k]!==3)continue;
            const a=((i+.5)*ix-cx)*A,b=(j+.5)*iy-cy;
            const x=(a*ca+b*sa)/width,y=(b*ca-a*sa)/height;
            const step=(a+.23*width)/width, rise=(b-.39*height)/height;
            const cast=clip(1.-.69*step*step-1.77*rise*rise);
            const weight=clip(1.1*width*W/A);
            if(cast>0)darken(k,1.-weight*cast*(.58+.13*flare));
            if(abs(x)>1.22||abs(y)>1.2)continue;
            const q=noise(x*2.4+seed,2*y-seed), n=noise(seed-11*x,10*y);
            const s=x+slip*y;
            const d=mix(s*s+y*y,(s*s*s*s+y*y*y*y)**.5,.25)+.22*q+.075*n;
            if(d>1.10||b>height*(edge+.071*n))continue;
            const z=sqrt(max(0,1-d));
            const top=clip(.56*z-.72*y+.36*x);
            const lip=fade(.73,1.08,d)*fade(.12,.74,-y);
            const grain=.47+.48*noise(27*x+seed,28*y);
            const vein=band?bell((y+veinTilt*x+.11*q+.042*n)*16):0;
            const stone=clip(.066+.78*top+.15*lip+.19*q+.117*n+.05*grain+.32*vein);
            const near=clip((cy-horizon)/(1-horizon));
            const ratio=clip(1.32-d*1.18)*weight*fade(.04,.47,near);
            const dry=stone*(.63+.51*near)*amount;
            coat(k,tint,dry,ratio);
            if(kind===1||vein>.10)coat(k,sand,1.12*stone,ratio*(.53*vein+.34*lip));
            if(ratio>.45){
                key[k]=vein>.30?code(veinTilt>0?'\\':'/'):mark(rock,.06+.63*stone+.24*grain);
            }
        }
    }
    function wash() {
        const objects=[];
        function deposit(x,y,size,force,kind=0){
            if(x<0||x>=1||y<0||y>=1)return;
            const k=floor(y*H)*W+floor(x*W);if(tag[k]!==3)return;
            const shiny=rand();
            const choice=shiny<.11?0:shiny<.32?1:shiny<.41?2:shiny<.64?3:shiny<.76?4:shiny<.86?5:shiny<.94?6:7;
            const radius=size*(close?2.35:1);
            let shade=force*(.90+.43*rand())*(.63+.37*clip(value(k)*2.1));
            objects.push([x,y,radius,radius*(.36+.60*rand()),(rand()-.50)*1.3,
                gravel[choice],131*rand(),shade,kind]);
        }
        // A fan of mixed grit on either side of submerged branches forms
        // an irregular border. Leave the middle of the shoal mostly bare.
        for(let n=0;n<2500;n++) {
            const x=rand(),t=rand(),y=mix(horizon,.999,t);
            const k=floor(y*H)*W+floor(x*W);
            if(tag[k]!==3)continue;
            const contact=contacts[k];
            const tuft=fade(-.15,.84,noise(x*14,y*26)+.21*noise(87*x,81*y));
            const p=.020+.32*contact+.095*tuft;
            if(rand()>p)continue;
            const size=(.0028+.010*pow(rand(),3))*(.19+1.05*t)*(.64+.70*contact);
            deposit(x,y,size,1.18);
            if(size<.0049)continue;
            for(let i=0;i<5;i++)
                deposit(x+(rand()-.5)*size*3.9,y+(rand()-.5)*size*2.4,size*(.16+.43*rand()),1.04);
        }
        // Larger stones sit in small drifts, with smaller chips rolling out
        // to the sand. Locations are selected separately for each bed.
        const leads=amber?[[.097,.957,.040],[.806,.938,.023],[.972,.901,.032],[.337,.988,.016]]:
            forest?[[.185,.916,.032],[.54,.978,.030],[.803,.956,.019]]:
            garden?[[.285,.959,.032],[.644,.922,.022],[.479,.846,.012],[.653,.986,.022]]:
            slope?[[.51,.97,.022],[.639,.94,.016]]:
            bay?[[.133,.968,.021],[.47,.946,.017],[.579,.882,.014],[.321,.881,.007]]:
            [[.191,.989,.031],[.36,.909,.013],[.544,.957,.019],[.787,.964,.016]];
        if(!close)for(const [x,y,size] of leads){
            deposit(x,y,size,1.03,1);
            for(let i=0;i<78;i++){
                const t=rand(),side=rand()<.28?-1:1;
                deposit(x+size*(t*2.8+.34)*side,y+size*(rand()-.51)*1.73,
                    size*(1.06-.47*t)*(.07+.42*pow(rand(),3)),1.16);
            }
        }
        objects.sort((a,b)=>a[1]-b[1]);
        for(const p of objects)pebble(...p);
    }


    // Occlusion from a nearby ledge. Sample only the upper hemisphere:
    // a branch in front may shade a leaf, a distant reef can't shade the one
    // in front. Do this on the untouched bed so the pass is order-independent.
    function relief(){
        if(close)return;
        const reef=layout===9||slope;
        const colourFog=colour(forest?0x50341d:amber?0x271923:garden?0x18382c:
                               slope?0x0e2950:bay?0x0b453e:0x0f525d);
        for(let j=1;j<H;j++)for(let i=0;i<W;i++) {
            const k=j*W+i,material=tag[k];
            if(!material||material===3)continue;
            const x=(i+.5)*ix,y=(j+.5)*iy,z=depth[k];
            const far=fade(-.40,-1.18,z);
            const closeup=fade(-.54,.22,z);
            const nearBed=fade(.48,1,y);
            const rn=noise(x*32,y*23),grain=noise(157*x,101*y);
            const width=max(1,floor(W*(.0027+.004*closeup)));
            let under=0,expose=0;
            for(let s=1;s<=4;s++){
                const l=width*s;
                const row=max(0,j-ceil(l*.46))*W;
                for(let tilt=-1;tilt<=1;tilt++){
                    const probe=row+clip(i+tilt*l,0,W-1);
                    const diff=depth[probe]-z;
                    if(!tag[probe]||tag[probe]===3||diff<-.08) {
                        expose+=.058/s;
                    }else if(diff>.012){
                        under+=.061*fade(.012,.105,diff)/sqrt(s);
                    }
                }
            }
            const ridge=clip(expose*2.6);
            const foot=1.-.20*fade(.76,1,y);
            const variance=(reef?.24:bay?.28:.17)*rn+.13*grain;
            const light=clip((1.0+variance)*foot+.29*ridge-.86*under,.44,1.54);
            const amount=material===2?.25:reef?.91:.76;
            darken(k,mix(1,light,amount));
            // Distant structure is cooler and less distinct. Recover the
            // edges of a ledge sparingly with short, broken salt-white marks.
            const fog=fade(-.34,-1.17,z)*(reef?.58:forest?.14:bay?.75:.21);
            if(fog>.005)coat(k,colourFog,.88+.16*rn,fog*(.89+.11*nearBed));
            if(far>.5 && grain>(bay?-.74:-.22))key[k]=0;
            if(material!==1 || z<-.8) continue;
            const c=3*k;
            const d=max(base[c],base[c+1],base[c+2])-min(base[c],base[c+1],base[c+2]);
            if(ridge>.21&&grain>.08&&d<.235&&rn>-.19) {
                const line=foldGlyph(x,y,rn);
                const sheen=.16*(.58+.42*closeup)*ridge;
                coat(k,marine?[.57,.80,.86]:[.87,.69,.39],.82,sheen);
                key[k]=line;
            }
        }
    }
    function foldGlyph(x,y,n){
        const bias=.88*sin(x*95+6*y+3*n);
        return code(abs(bias)<.4?'~':bias<0?'/':'\\');
    }

    // An exposed spur of reef limestone. Its silhouette, height and
    // fractured facets come from the same local surface. The profile is
    // eroded at three scales, and its base disappears into the sand.
    function outcrop(x,y,width,height,z,id,brightness=1){
        const bank=colour(slope?0x151734:bay?0x112e2e:0x15253a);
        const light=colour(slope?0x738cb5:bay?0x829a70:0xb09ab0);
        const lichen=colour(slope?0x573e87:bay?0x236c4a:0x863c64);
        const lime=colour(slope?0x5b99bb:bay?0x7caf72:0xe3d5bb);
        const left=max(0,floor((x-1.21*width)*W)),right=min(W,ceil((x+1.21*width)*W));
        const top=max(0,floor((y-1.18*height)*H)),bottom=min(H,ceil((y+.17*height)*H));
        const recede=fade(-.31,-1.16,z);
        function heightAt(u,v) {
            const n=noise(u*2.77+id,4.4*v+id),p=noise(10*u+id,8*v-4*u),r=noise(26*u+id,14*v);
            const edge=.87+.32*n+.17*p+.084*r;
            const d=u+.13*v;
            return edge-d*d-(v+.17)*(v+.17)*1.14;
        }
        for(let j=top;j<bottom;j++)for(let i=left;i<right;i++){
            const k=W*j+i;
            if(tag[k]!==3&&depth[k]>=z)continue;
            const u=((i+.5)*ix-x)/width,v=((j+.5)*iy-y)/height;
            const grain=pattern[((j&255)<<8)+(i&255)];
            if(v>.072+.048*noise(14*u,id)+.028*grain)continue;
            const f=heightAt(u,v);
            if(f<.006)continue;
            const normalX=-(heightAt(u+.03,v)-f)/.09;
            const normalY=-(heightAt(u,v+.045)-f)/.125;
            const r=sqrt(f);
            const face=clip((.33*normalX-.86*normalY+.64*r)/hypot(normalX,normalY,r));
            const side=noise(7*u,13*v-2*u+id);
            const crust=noise(15*u+id,18*v-7*u)+.37*noise(48*u,27*v+id);
            const red=fade(.15,.85,noise(4.7*u+157.2,3*v+id)+.26*crust);
            const pore=fade(-.7,-1.08,crust);
            const crest=fade(.11,.9,-v+.23*side);
            const tone=clip(.082+.24*crest+.52*face+.14*side+.12*crust+.051*grain-.27*pore);
            const power=brightness*fade(.26,-.31,v)*(.62+.43*crest);
            const salt=fade(.79,1.39,crust)*.53;
            const idx=k*3;
            for(let c=0;c<3;c++){
                let ch=mix(bank[c],light[c],tone*tone*.86);
                ch=mix(ch,lichen[c]*(.54+tone),red*.82);
                ch=mix(ch,lime[c],salt);
                base[idx+c]=mix(ch*power+bank[c]*.22,water[c]*1.10,recede*.7);
            }
            key[k]=recede>.53&&grain<.86?0:pore>.61?code('o'):
                mark(rock,.13+tone*.54+.21*grain+.15*salt);
            tag[k]=1;depth[k]=z+.074*r;
        }
    }

    // A half-buried valve has radial fluting and a thin chipped lip. Let
    // its shadow attach it to the same shore instead of outlining it.
    function shell(cx,cy,size,rotation,hue){
        const ca=cos(rotation),sa=sin(rotation),tint=colour(hue);
        for(let j=max(0,floor((cy-size)*H));j<min(H,ceil((cy+size*.6)*H));j++)
        for(let i=max(0,floor((cx-size/A)*W));i<min(W,ceil((cx+size/A)*W));i++){
            const k=j*W+i;if(tag[k]!==3)continue;
            const a=((i+.5)*ix-cx)*A/size,b=((j+.5)*iy-cy)/size;
            const u=a*ca+b*sa,v=(b*ca-a*sa)*1.22-.17;
            const t=Math.atan2(u,-v),r=hypot(u,v);
            const flute=cos(26*t),lip=.93+.036*flute+.081*cos(3*t+.2)+.022*noise(17*u,9*v);
            const spread=1.17+.08*sin(8*r);
            if(r<1.02 && b>.05)darken(k,1-.39*fade(.47,.06,b)*(1-r*.65));
            if(r>lip || abs(t)>spread || b>.21+.05*sin(u*22))continue;
            const f=.39+.21*r+.15*flute+.10*sin(r*37)+.22*fade(.08,.012,lip-r)-.10*u;
            coat(k,tint,f,.93);
            key[k]=code(flute<-.56?':':abs(t)<.31?'|':t>0?'/':'\\');
        }
    }
    if(bay){
        outcrop(.17,.798,.196,.112,-1.13,145,.67);
        outcrop(.04,.818,.125,.191,-.94,842,.81);
        outcrop(.977,.704,.187,.238,-.92,825,.85);
        outcrop(.746,.802,.17,.226,-.47,182,.97);
        outcrop(.636,.858,.09,.115,-.333,51,.83);
        outcrop(.550,.867,.036,.046,-.246,47);
        outcrop(.054,.943,.115,.136,-.17,22,.77);
        outcrop(.151,.964,.058,.065,-.019,67,.74);
        outcrop(.912,1.05,.175,.156,.096,99,.733);
    }else if(slope){
        outcrop(.978,.826,.188,.223,-.325,33,.77);
        outcrop(.069,.779,.16,.167,-.376,19,.55);
        outcrop(.111,.978,.156,.238,-.16,223,.65);
        outcrop(.486,.962,.053,.078,-.097,216,.69);
        outcrop(.399,1.07,.134,.177,-.06,87,.85);
        outcrop(.775,.996,.124,.108,-.087,661,.57);
        outcrop(.722,.950,.049,.089,-.15,994,.68);
    }else if(marine){
        outcrop(.786,.822,.176,.232,-.495,22,.68);
        outcrop(.928,.818,.18,.257,-.43,18,.85);
        outcrop(.406,.859,.066,.080,-.27,312,.88);
        outcrop(.681,.864,.093,.116,-.201,51,.69);
        outcrop(.723,.878,.084,.067,-.153,52,.87);
        outcrop(.35,.887,.062,.049,-.116,108,.80);
        outcrop(.16,.968,.062,.062,-.108,116,.74);
        outcrop(.966,.962,.091,.099,.013,35,.83);
        outcrop(.870,.940,.052,.048,.012,219,.8);
    }
    bed();
    wash();
    if(bay){
        shell(.395,.966,.040,-.31,0xffdcba);
        shell(.444,.941,.013,.55,0xd6aa8a);
        shell(.213,.901,.010,-.26,0xecc899);
        shell(.619,.988,.018,.67,0xecdcc1);
    }else if(layout===9){
        shell(.288,.948,.033,.70,0xffc2a1);
        shell(.243,.973,.015,-.18,0xf5d2b5);
        shell(.711,.968,.023,-.32,0xf4a880);
    }
    relief();
}
