// Blue Cape. An eroded headland, a submerged window and a long drop
// into the blue. Negative space above the shelf belongs to the school.
function capeTerrain(W,H) {
    return reefTerrain(W,H,tools => {
        const {pair,paint,grain,marks}=tools;
        const {floor,max,min,sin,cos,exp}=Math;
        const clamp=x=>min(1,max(0,x));
        const smooth=(a,b,t)=>{const q=clamp((t-a)/(b-a));return q*q*(3-2*q);};
        const bell=x=>exp(-x*x);
        const mix=(a,b,t)=>a+(b-a)*t;
        const glyph=(s,t)=>s.charCodeAt(min(s.length-1,floor(clamp(t)*s.length)))-32;
        function noise(x,y,n) {
            const col=floor(x),row=floor(y);
            const a=smooth(0,1,x-col),b=smooth(0,1,y-row);
            return mix(mix(grain(col,row,n),grain(col+1,row,n),a),
                       mix(grain(col,row+1,n),grain(col+1,row+1,n),a),b)-.5;
        }
        const sea=pair(0x04102c,0x348bae),far=pair(0x091e38,0x164961);
        const plankton=pair(0x0c4265,0x79d5de);
        // Four eroded spurs lose contrast successively in the distance.
        // The streaks of light and their reflection are animated by RiverLight.
        for(let i=0;i<W;i++){
            const x=(i+.5)/W;
            const ridge=(a,b,r)=>a+.052*noise(17*x,b,r)+.024*noise(49*x,b,r)+.012*noise(147*x,b,r);
            const spur=.031*noise(39*x,3,16)+.012*noise(123*x,2,124);
            const h1=ridge(.724-.198*bell((x-.088)/.159)-.142*bell((x-.854)/.27),1,12)+spur;
            const h2=ridge(.801-.16*bell((x-.084)/.125)-.097*bell((x-.768)/.16),2,42);
            const h3=ridge(.932-.232*bell((x+.003)/.224)-.079*bell((x-.673)/.14),3,30);
            const h4=ridge(.983-.183*bell((x-.027)/.216),5,72);
            const s=.002*sin(28*x)+.002*sin(48*x+.81*cos(66*x));
            for(let j=0;j<H;j++){
                const y=(j+.5)/H;
                const k=j*W+i,g=grain(i,j,16);
                const gap=.53+.47*bell((x-.632+.19*y)/.481);
                const light=gap*(.073+.64*(1-y)**2.4+.141*bell((y-.44)/.36));
                const ripples=(sin(262*(y+s)+.75*sin(34*x+31*y))+.64*cos(112*x+505*y+2.1*sin(x*15)));
                const glint=smooth(.091,.003,y)*smooth(.24,1.24,ripples)*gap;
                let mark=glint>.29?glyph("_--=~",g):g>.967?marks.dot:0;
                paint(i,j,-1.27,0,mark,sea,light+glint*.29);
                if(y<h1)continue;
                const range=y<h2?0:y<h3?1:y<h4?2:3;
                const e=[h1,h2,h3,h4][range],level=(y-e);
                const fog=(.46+.42*gap-.112*range)*(.81+.19*bell(level/.052));
                const fractured=noise(52*x+8*y,39*y,657)+.75*noise(164*x+27*y,115*y,421);
                const cool=.46*fog+(.085+.036*range)*fractured+.041*g;
                mark=level<.005&&g<.24?glyph("~^=-",g):g>.74?glyph(" .:;~+r",cool):0;
                paint(i,j,-1.19+.16*range,0,mark,far,cool,.21+.186*range);
                if(g>.998)paint(i,j,-.68,0,marks.dot,plankton,g*.32);
            }
        }
        // The foreground is ray cast into this buffer by Cape/Headland.hpp.
    });
}
