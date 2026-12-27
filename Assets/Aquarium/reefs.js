function reefTerrain(W, H, style = 0) {
    const count = W * H;
    const base = new Float32Array(3 * count);
    const depth = new Float32Array(count).fill(-1.27);
    const key = new Uint8Array(count);
    const tag = new Uint8Array(count);
    const aspect = 16 / 9;
    const { abs, cos, exp, floor, hypot, imul, max, min, sin, sqrt } = Math;
    const clamp = value => max(0, min(1, value));
    const mix = (a, b, t) => a + (b - a) * t;
    const ease = (a, b, value) => {
        const t = clamp((value - a) / (b - a));
        return t * t * (3 - 2 * t);
    };
    const bell = value => exp(-value * value);
    const glyph = char => char.charCodeAt(0) - 32;
    const marks = {
        dot: glyph('.'), comma: glyph(','), low: glyph('_'), dash: glyph('-'),
        wave: glyph('~'), up: glyph('/'), down: glyph('\\'),
        vertical: glyph('|'), tick: glyph("'"), colon: glyph(':'),
        cross: glyph('+'), ring: glyph('o'),
    };

    function grain(x, y, salt) {
        let value = imul(x + salt, 0x85ebca6b) ^ imul(y - salt, 0xc2b2ae35);
        value = imul(value ^ (value >>> 15), 0x27d4eb2d);
        return ((value ^ (value >>> 13)) >>> 0) / 4294967296;
    }

    // The two reefs deliberately have different horizons. The first reef
    // stands alone on the sand. The wall of the second one leaves the frame.
    const slope = style === 1;
    const sculpt = typeof style !== 'function';
    const lightX = slope ? .59 : -.48;
    const lightY = -.72;
    const colour = v => [(v >>> 16) / 255, ((v >>> 8) & 255) / 255, (v & 255) / 255];
    const pair = (a,b) => [colour(a),colour(b)];
    const shade = (a,s) => a.map(rgb => rgb.map(c => clamp(c*s)));
    const ocean = slope ? pair(0x03102b,0x187bce) : pair(0x062535,0x149baa);
    const shore = slope ? pair(0x03172c,0x3e7ea4) : pair(0x256073,0xffe5b8);
    const rockInk = slope ? pair(0x05081e,0x394778) : pair(0x0d0b23,0x634673);
    const edgeInk = slope ? pair(0x06102d,0x3a7894) : pair(0x081421,0x38716e);
    const jade = pair(0x066168,0x92f9c9), periwinkle = pair(0x2b1a65,0xb1a9ff);
    const rose = pair(0x6c1c4f,0xffa69e), raspberry = pair(0x471246,0xf85c8d);
    const frost = pair(0x31376a,0xffe8e3), ruby = pair(0x551031,0xf74a44);
    const blue = pair(0x110868,0x619bff), peacock = pair(0x052451,0x15cee8);
    const violet = pair(0x512773,0xed99fa), gold = pair(0x895427,0xffeea0);
    const flame = pair(0x8e1726,0xffac52), lime = pair(0x0a3c49,0xbddf60);
    const glow = pair(0x16254b,0x44ecaa);
    const horizon = slope ? .91 : .758;
    function paint(x, y, z, material, mark, ink, tone, opacity = 1) {
        const i = y * W + x;
        if (tag[i] !== 3 && depth[i] > z + .00001) return;
        const j = 3 * i;
        const light = clamp(tone);
        for (let channel = 0; channel < 3; channel++) {
            base[j + channel] = mix(base[j + channel], mix(ink[0][channel], ink[1][channel], light), opacity);
        }
        depth[i] = z;
        key[i] = mark;
        tag[i] = material;
    }

    function bounds(left, top, right, bottom) {
        return [max(0, floor(left * W)), max(0, floor(top * H)),
            min(W, Math.ceil(right * W)), min(H, Math.ceil(bottom * H))];
    }

    function rock(points, z, ink, salt, material = 1) {
        const xs = points.map(point => point[0]);
        const ys = points.map(point => point[1]);
        const [left, top, right, bottom] = bounds(min(...xs), min(...ys), max(...xs), max(...ys));
        const highest = min(...ys), span = max(...ys) - highest;
        const solid = sculpt && z > -.94;
        const bevel = max(.005, min(.054, .34 * span, .34 * aspect * (max(...xs) - min(...xs))));
        for (let y = top; y < bottom; y++) {
            const v = (y + .5) / H;
            for (let x = left; x < right; x++) {
                const u = (x + .5) / W;
                let inside = false, distance = 2;
                let edgeX = 0, edgeY = 0;
                for (let n = 0, p = points.length - 1; n < points.length; p = n++) {
                    const a = points[p], b = points[n];
                    if ((a[1] > v) !== (b[1] > v) && u < (b[0] - a[0]) * (v - a[1]) / (b[1] - a[1]) + a[0]) {
                        inside = !inside;
                    }
                    const dx = (b[0] - a[0]) * aspect, dy = b[1] - a[1];
                    const ux = (u - a[0]) * aspect, uy = v - a[1];
                    const t = clamp((ux * dx + uy * dy) / (dx * dx + dy * dy));
                    const offsetX = ux - t * dx, offsetY = uy - t * dy;
                    const edge = hypot(offsetX, offsetY);
                    if (solid && edge < distance) {edgeX = offsetX; edgeY = offsetY;}
                    distance = min(distance, edge);
                }
                if (!inside) continue;
                const n = grain(x, y, salt);
                const speck = grain(x >> 1, y >> 1, salt + 71);
                const along = v + .097 * u + .007 * sin(u * 44 + salt);
                const bedding = .55 * sin(211 * along + salt) + .45 * sin(83 * along - 5 * u);
                const face = max(-.22, min(.21, .15 * sin(u * 27 + 3 * v + salt)
                    + .12 * cos(u * 51 - v * 28 - salt)));
                const high = 1 - clamp((v - highest) / span);
                const rim = (1 - ease(.001, .018, distance)) * ease(.49, .95, high);
                let height = z;
                let tone = .24 + .25 * high + .19 * rim + face + bedding * .067 + (speck - .5) * .21;
                if (solid) {
                    // The rounded face and its nearer depth share the same
                    // height field. Beds cut through the face diagonally.
                    const side = exp(-distance / bevel);
                    const turn = 41 * v + salt;
                    const joint = 27 * u - 21 * v + .52 * sin(turn);
                    const stratum = 94 * along + .7 * sin(joint) + salt;
                    const fold = 32 * u + 19 * v - salt;
                    const faceDepth = min(.088, bevel * 1.7);
                    const edgeSlope = faceDepth * side / (bevel * max(.0003, distance));
                    const folds = .29 * bevel, joints = .17 * bevel, layers = .065 * bevel;
                    const jointX = 27 / aspect, jointY = -21 + .52 * 41 * cos(turn);
                    const layerX = 94 * (.097 + .308 * cos(u * 44 + salt)) / aspect + .7 * cos(joint) * jointX;
                    const layerY = 94 + .7 * cos(joint) * jointY;
                    const dx = -edgeSlope * edgeX + folds * sin(fold) * 32 / aspect
                        + joints * sin(joint) * jointX + layers * sin(stratum) * layerX;
                    const dy = -edgeSlope * edgeY + folds * sin(fold) * 19
                        + joints * sin(joint) * jointY + layers * sin(stratum) * layerY;
                    const lit = max(0, (lightX * dx + lightY * dy + .54) / hypot(dx, dy, 1));
                    const seam = ease(.76, .99, cos(stratum)) * (.37 + .63 * ease(-.8, .74, sin(joint)));
                    const crust = sin(joint) * .035 + .055 * bedding + .13 * (speck - .5);
                    height += faceDepth * (1 - side) + folds * cos(fold) + joints * cos(joint) + layers * cos(stratum);
                    tone = .12 + .57 * lit + .17 * high + crust - .16 * seam;
                }
                const mark = bedding > .41 ? (n < .58 ? marks.dash : marks.low)
                    : speck > .75 ? (n < .46 ? marks.colon : marks.cross)
                    : n < .3 ? marks.dot : n < .56 ? marks.comma : 0;
                paint(x, y, height, material, mark, ink, tone, .82 + .18 * ease(0, .011, distance));
            }
        }
    }

    function pebble(cx, cy, rx, ry, z, ink, salt, material = 1) {
        const profile = [[-1, .48], [-.88, -.11], [-.63, -.65], [-.17, -.88], [.31, -.84],
            [.70, -.57], [.96, -.20], [1, .47], [.48, .62], [-.52, .57]];
        const points = profile.map(([x, y], k) => [
            cx + rx * (x + .22 * (grain(k, 8, salt) - .5)),
            cy + ry * (y + .36 * (grain(k, 6, salt) - .5)),
        ]);
        rock(points, z, ink, salt, material);
    }

    function gritStrip(items, ink) {
        for (const [x, y, span, spread, total, seed, z] of items) {
            for (let k = 0; k < total; k++) {
                const size = grain(k, 8, seed) ** 2;
                const u = x + (grain(k, 7, seed) - .5) * span;
                const v = y + (grain(k, 6, seed) - .5) * spread;
                const width = mix(.0018, .012, size);
                pebble(u, v, width, width * (.55 + .68 * grain(k, 5, seed)), z + .004 * k / total, ink, seed + k);
            }
        }
    }

    function lineMark(dx, dy) {
        if (abs(dx) > 2.15 * abs(dy)) return marks.dash;
        if (abs(dy) > 2.30 * abs(dx)) return marks.vertical;
        return dx * dy > 0 ? marks.down : marks.up;
    }

    // Strokes use screen-space widths in units of the picture height.
    function stroke(a, b, radiusA, radiusB, z, material, ink, salt, warmth = 0, lattice = false) {
        const radius = max(radiusA, radiusB) + .002;
        const [left, top, right, bottom] = bounds(min(a[0], b[0]) - radius / aspect, min(a[1], b[1]) - radius,
            max(a[0], b[0]) + radius / aspect, max(a[1], b[1]) + radius);
        const dx = (b[0] - a[0]) * aspect, dy = b[1] - a[1];
        const lengthSquared = dx * dx + dy * dy;
        if (!lengthSquared) return;
        const direction = lineMark(dx, dy);
        const inverseLength = 1 / sqrt(lengthSquared);
        for (let y = top; y < bottom; y++) {
            for (let x = left; x < right; x++) {
                const ux = ((x + .5) / W - a[0]) * aspect;
                const uy = (y + .5) / H - a[1];
                const t = clamp((ux * dx + uy * dy) / lengthSquared);
                const localRadius = mix(radiusA, radiusB, t);
                const score = hypot(ux - t * dx, uy - t * dy) / localRadius;
                const n = grain(x, y, salt);
                if (score > 1.02 || (score > .82 && n > .78)) continue;
                const side = (ux * dy - uy * dx) * inverseLength / localRadius;
                let height = z;
                let tone = .48 + warmth + .14 * min(1, -side) - .17 * score + .22 * (n - .5);
                if (sculpt && z > -.94) {
                    const round = sqrt(clamp(1 - score * score));
                    const facing = side * (lightX * dy - lightY * dx) * inverseLength + .58 * round;
                    const light = max(0, facing);
                    const inner = .15 * ease(.67, 1, score);
                    tone = .27 + .91 * warmth + .38 * light - inner + .15 * (n - .5);
                    height += .009 * round;
                }
                const mark = lattice ? (n < .28 ? marks.dot : direction)
                    : n < .22 ? marks.dot : n < .66 ? direction : marks.colon;
                const opacity = (lattice ? .80 : .92) * (1 - .26 * ease(.71, 1.02, score));
                paint(x, y, height, material, mark, ink, tone, opacity);
            }
        }
    }

    function curve(x, y, lean, height, bend, rootWidth, tipWidth, z, material, ink, salt, warmth, segments = 8) {
        let from = [x, y];
        let width = rootWidth;
        for (let i = 1; i <= segments; i++) {
            const t = i / segments;
            const to = [x + lean * t + bend * t * t, y - height * t];
            const next = mix(rootWidth, tipWidth, t ** 1.25);
            stroke(from, to, width, next, z, material, ink, salt + i, warmth + .17 * t);
            from = to;
            width = next;
        }
        return from;
    }

    function anemone(x, y, width, lift, z, salt) {
        pebble(x, y + .021, width * .89, .046, z - .019, violet, salt);
        // The curled tips spread across a low cup with a lavender outer fringe.
        for (let row = 0; row < 3; row++) {
            for (let k = 0; k < 18; k++) {
                const u = 2 * k / 17 - 1;
                const n = grain(k, row + 49, salt);
                const root = x + u * width * (.42 + .14 * row);
                const baseY = y + .013 * row + .018 * u * u;
                const height = lift * (.48 + .41 * n) * (1 - .17 * row) + .022 * abs(u);
                const splay = u * width * .40 + (n - .5) * .018;
                const ink = row === 1 && k % 4 ? gold : violet;
                const level = z + .010 * row;
                let from = [root, baseY];
                for (let s = 1; s <= 9; s++) {
                    const t = s / 9;
                    const curl = .009 * sin(4.1 * t + k) * t;
                    const to = [root + splay * t + curl, baseY - height * sin(t * 1.77)];
                    stroke(from, to, .0044 - .0015 * t, .0040 - .0012 * t,
                        level, 2, ink, salt + k + row, .14 + .31 * t);
                    from = to;
                }
                const bulb = .0048 + .0017 * n;
                const [left, top, right, bottom] = bounds(from[0] - bulb / aspect, from[1] - bulb,
                    from[0] + bulb / aspect, from[1] + bulb);
                for (let py = top; py < bottom; py++) {
                    for (let px = left; px < right; px++) {
                        const d = hypot(((px + .5) / W - from[0]) * aspect, (py + .5) / H - from[1]);
                        if (d >= bulb) continue;
                        paint(px, py, level + .001, 2, d < bulb * .51 ? marks.ring : marks.dot,
                            ink, .90 - .30 * d / bulb);
                    }
                }
            }
        }
    }


    // Receding silhouettes under the reef and a shelf of fine carbonate sand.
    // Each comb in the sediment bends around the foot of the bommie.
    function sea() {
        for (let j = 0; j < H; j++) for (let i = 0; i < W; i++) {
            const x = (i+.5)/W, y = (j+.5)/H;
            const r = grain(i,j,33), k = grain(i>>1,j,93);
            const skylight = bell((x-(slope?.70:.35)+y*.17)/.45);
            const edge = .43+.57*skylight;
            const c = (.11 + .89*(1-y)**1.95)*edge+.14*skylight*bell((y-.23)/.38);
            const stripe = sin(30*x+9*y+2*sin(x*38+y*8));
            const ink = c + .017*skylight*stripe + .049*sin(18*x+3*y)*skylight*(1-y);
            const s = y + .003*cos(26*x+.4*sin(66*x)) + .013*sin(14*x-2*y);
            const shimmer = ease(.113,.009,y)*ease(.3,.91,sin(197*s+.85*sin(x*28+y*31))+ .62*cos(381*s+x*45));
            let letter = r<.007 && k>.26 ? marks.dot : 0;
            if (shimmer>.20) letter = k>.84 ? marks.wave : (r>.64 ? marks.low : marks.dash);
            paint(i,j,-1.27,0,letter,ocean,ink+shimmer*.21);
            const hw = horizon-.064*bell((x-.66)/.23)+.013*sin(x*10)+.004*cos(x*31);
            const d = (y-hw)/(1-hw);
            if (d <= 0) continue;
            const shadow = .68*bell((x-.733)/.24)*bell((y-.878)/.079)
                         + .64*bell((x-.019)/.132)*bell((y-.930)/.087);
            const ripple = sin(151*Math.log(.46+d*.48)+8*x-1.67*sin(11*x-4*y)+1.6*sin(x*22+y*6));
            const crest = ease(.55,.99,ripple);
            const light = .09+.51*ease(0,.48,d)+.23*skylight-.21*d-shadow;
            const tint = light+crest*.12+.087*(r-.45);
            letter = crest>.47 && k<.52 ? marks.low : r<.21 ? marks.dot : r<.31 ? marks.comma : 0;
            paint(i,j,-.40+.84*d,3,letter,shore,tint,ease(.0,.29,d));
        }
    }

    function shelf(x,y,width,h,z,ink,salt) {
        const p = [[-1,-.32],[-.96,-.72],[-.72,-.80],[-.50,-.65],[-.26,-1],[.04,-.84],
            [.34,-.89],[.54,-.65],[.85,-.55],[1,-.24],[.86,.063],[.5,.14],[.32,.51],
            [.14,.88],[-.19,1],[-.27,.69],[-.25,.33],[-.5,.18],[-.86,.01]];
        rock(p.map(([u,v],n)=>[x+width*(u+.12*(grain(n,7,salt)-.5)),
            y+h*(v+.23*(grain(n,3,salt)-.5))]),z,ink,salt);
    }

    // Low polyp mats. Small arcs follow the lit sides of each colony.
    function colony(x,y,rx,ry,z,ink,salt,fine = false) {
        const [l,t,r,b] = bounds(x-rx*1.15, y-ry*1.13,x+rx*1.15,y+ry*1.1);
        const m = fine?.0057:.0108;
        const arc=value=>Math.asin(max(-1,min(1,value)));
        for(let j=t;j<b;j++) for(let i=l;i<r;i++) {
            const u=(i+.5)/W-x, v=(j+.5)/H-y;
            const q=(u/rx)**2+(v/ry)**2;
            const h=grain(i,j,salt);
            const skin=1+.21*sin(u*153+v*79+salt)+.17*cos(v*203+u*53)+.14*(h-.5);
            if(q>skin)continue;
            const nx=u/rx,ny=v/ry;
            const crown=sqrt(clamp(sculpt ? 1-q/skin : 1.-q));
            // The rows of polyps wrap away from the camera with the dome.
            // Keep the depth change and the normal tied to its curvature.
            const meridian=nx/max(.36,sqrt(clamp(1-ny*ny)));
            const skinX=sculpt ? rx*arc(meridian)*(.65+.35*crown) : u;
            const skinY=sculpt ? ry*arc(ny) : v;
            const fx=(skinX*aspect+.003*cos(123*v+43*u)+.001*h)/m;
            const fy=(skinY+.008*sin(60*u)+.002*sin(119*u+12*v)+.001*grain(i,j,salt+5))/m;
            const row=floor(fy), col=floor(fx+.45*(row&1));
            const e=grain(row,col,salt+5);
            const a=fx+.45*(row&1)-col-.5, c=fy-row-.5;
            const d=hypot(a+.13*(e-.4),c);
            const rim=bell((d-.32)/.105);
            const sideLight=sculpt
                ? clamp((lightX*nx+lightY*ny+.54*crown)/hypot(nx,ny,max(.18,crown)))
                : clamp(.53*crown-.61*v/ry-.21*u/rx);
            const f=sculpt
                ? .086+.39*sideLight+.069*e+(.11+.28*e)*rim*(.47+.53*sideLight)+.072*h+
                    .054*sin(v*164+u*52)-.13*ease(.19,.94,ny)
                : .085+.37*sideLight+.09*e+(.11+.48*e)*rim+.10*h+
                    .054*sin(v*164+u*52)-.21*ease(.24,.94,v/ry);
            const g=rim>.59 ? (h>.6 ? glyph('o') : glyph('c')) : d<.23 ? marks.dot : marks.colon;
            const surface=z+(sculpt ? min(.056,.76*ry)*crown+.012*ny : .012*crown);
            paint(i,j,surface,4,g,ink,f);
            if(d<.24 && e>.69 && depth[j*W+i]<=(sculpt ? surface+.001 : z+.013)){
                const p=3*(j*W+i),core=ease(.25,.05,d)*sideLight*(sculpt?.45:.66);
                for(let a=0;a<3;a++)base[p+a]=mix(base[p+a],a===2?.64:1.,core);
                key[j*W+i]=marks.dot;
            }
        }
    }

    // Foliose coral. Warp a shallow bowl in polar coordinates, carrying
    // the scalloped lip through all of its bands of growth.
    function folio(x,y,rx,ry,angle,z,ink,salt) {
        const reach=ry*1.6+2.1*abs(sin(angle))*rx;
        const [l,t,r,b]=bounds(x-1.22*rx,y-reach,x+1.22*rx,y+reach);
        const ca=cos(angle), sa=sin(angle);
        for(let j=t;j<b;j++)for(let i=l;i<r;i++) {
            const dx=(i+.5)/W-x, dy=(j+.5)/H-y;
            const u=(dx*ca+dy*sa/aspect)/rx,v=(dy*ca-dx*sa*aspect)/ry+.34*u*u;
            const a=Math.atan2(v,u);
            const lip=1+.069*sin(9*a+salt)+.063*cos(5*a-salt)+.044*cos(17*a+salt);
            const d=hypot(u,v)/lip;
            const n=grain(i,j,salt);
            if(d>1) {
                // The near lip has a short, shaded wall below the growing
                // rim. Its thickness follows the same scalloped profile.
                const wall=.15*ease(.11,.85,v)*(1+.16*sin(9*a+salt));
                if (sculpt && d<1+wall) {
                    const seam=(d-1)/wall;
                    const side=max(0,lightX*u+.28*v);
                    const tone=.11+.18*side+.12*n-.11*seam;
                    paint(i,j,z+.012+.003*v,1,n>.7?marks.dot:marks.dash,ink,tone);
                }
                continue;
            }
            const tip=ease(.87,1,d);
            const path=.07*sin(25*d-2*cos(6*a))+.077*sin(17*a+3*d);
            const surface=sculpt ? z+.013*d*d+.005*v : z+.003*(1+d*sin(a));
            const light=sculpt ? clamp(.49+lightX*u*.38+lightY*v*.74+.08*cos(18*d+3*a)) : 1;
            const core=sculpt ? .075+.47*light+path+.09*(n-.5)+.12*tip-.12*ease(.43,1,v)
                              : .073+.395*d-.173*v-.23*u+path+.09*(n-.5)+.24*tip;
            const ch=d>.90 ? (n<.35?glyph('='):marks.wave) : n>.64?marks.dot:n>.38?marks.colon:marks.low;
            paint(i,j,surface,1,ch,ink,core);
            if(tip>.27 && depth[j*W+i]<=(sculpt ? surface+.0001 : z+.0061)) {
                const k=3*(j*W+i);
                const shine=sculpt ? .23*tip*light : .31*tip;
                for(let a=0;a<3;a++)base[k+a]=mix(base[k+a],.98,shine);
            }
        }
    }
    function scroll(x,y,size,z,ink,salt,lean=1) {
        const turns=[[-.24,-.55,.54,-.25],[.30,-.52,.57,.18],[-.23,-.27,.81,-.17],
            [.29,.038,.61,.28],[-.08,.21,.72,-.06],[-.32,.42,.46,.24]];
        for(let k=0;k<turns.length;k++){
            const [dx,dy,s,a]=turns[k];
            folio(x+lean*dx*size,y+dy*size,size*s,s*size*.37,a*lean,z+.003*k,
                k===3 ? shade(ink,.74) : ink,salt+2*k);
        }
    }

    // A colony is a succession of forks, ending on a shared contour.
    // Tips turn towards open water rather than growing in a perfect fan.
    function stag(x,y,w,h,z,ink,salt,total=10) {
        const size=min(1.3,max(.53,sqrt(h/.16)));
        const pale=[ink[1],ink[1].map(v=>mix(v,1,.67))];
        const r=(k,b)=>grain(k,b,salt);
        function limb(ax,ay,bx,by,za,wide,n,level,tip,light) {
            const m=mix(ax,bx,.58)+(r(n,6)-.5)*.024*size;
            const y1=mix(ay,by,.50);
            const th=level===0?wide*.79:wide*.70;
            stroke([ax,ay],[m,y1],wide,th,za,1,ink,n,light-.17);
            stroke([m,y1],[bx,by],th,th*.86,za,1,ink,n+10,light+.03);
            if(level===0) {
                stroke([bx,by],[bx+(bx-m)*.14,by-.004*size],th*.84,th*.64,
                    za+.00002,1,pale,n+3,light+.08);
                return;
            }
            const turn=(r(n,2)-.5);
            for(let k=0;k<3;k++) {
                const side=k===0?-1:k===1?1:0;
                const u=(side===0 ? .95 : .18+.59*r(n,k+7));
                const tx=mix(m,bx,u),ty=mix(y1,by,u);
                const length=(.14+.07*r(n,k+14))*h*(level===1?.54:1);
                const vx=side*w*(.04+.11*r(n,k+9))*(level===1?.59:1);
                const ex=tx+vx+turn*length*.50+.12*(bx-ax);
                const ey=min(ty-.39*length,max(tip,ty-length*(1+.47*r(n,k+24))));
                limb(tx,ty,ex,ey,za+.00013*(k+1),th*.89,n*7+k+1,level-1,tip,light+.12);
            }
        }
        for(let k=0;k<total;k++){
            const a=2*((k%2 ? total-(k+1)/2 : k/2)+.24+.53*r(k,47))/total-1;
            const cap=y-h*(.93-.32*a*a+.14*r(k,7));
            const front=k/total;
            const height=(y-cap)*(.53+.24*r(k,14)-.30*front);
            const root=x+w*a*.37, top=x+w*(a*.82+.09*(r(k,4)-.5));
            limb(root,y+.023*abs(a),top,y-height,z+.0012*k,
                size*(.0072+.0047*r(k,5)),salt+k,2,cap,.065-.155*front);
        }
    }

    // A gorgonian has a branching skeleton and an irregular mesh. Each
    // generation leans a little further into the current.
    function gorgonian(x,y,w,h,bend,z,ink,salt) {
        const sparkle = pair(0xc24835,0xffdf83);
        const rods=79, rows=48, previous=[];
        const limit=col => {
            const u=col/rods*2-1;
            return (.88-.35*u*u+.047*sin(27*u+salt)+.101*cos(11*u+salt)+.14*(grain(col,4,salt)-.5));
        };
        function joint(f,j) {
            const u=f*2-1;
            const t=j/rows;
            const h0=max(0,(t-.046)/.954);
            const flutter=.044*sin(13*f+salt+4*t)+.018*sin(t*24+f*37);
            const shake=grain(floor(f*rods),j,salt+14);
            const dx=bend*t**1.2+w*(u*(2.10*h0-1.10*h0*h0)+h0*flutter+.041*(shake-.5)+.109*sin(13*f+9*t)*h0+.027*cos(7*f+t*12)*t);
            const dy=h*t*(1-.10*u*u+.015*sin(u*14+salt))+.009*(shake-.5);
            if (!sculpt) return [x+dx,y-dy];
            // The fan bows towards the viewer. Folds turn both the mesh
            // and its rods into and away from the same side light.
            const fold=2.7*u+.65*t+salt*.11, frill=5.1*u-1.44*t;
            const shell=.043*(1-u*u)+.028*sin(fold)+.013*cos(frill);
            const reach=t*shell;
            const nx=-t*(-.086*u+.0756*cos(fold)-.0663*sin(frill))/(w*aspect);
            const ny=(shell+t*(.0182*cos(fold)+.01872*sin(frill)))/h;
            const light=clamp((lightX*nx+lightY*ny+.54)/hypot(nx,ny,1));
            return [x+dx+.23*reach*u,y-dy+.09*reach,z+reach,light];
        }
        for(let i=0;i<=rods;i++){
            const line=[];
            const stop=limit(i);
            const main=i%6===1;
            const f=i/rods;
            const start=main ? 0 : 4+floor(8*grain(i,11,salt));
            for(let j=start;j<rows*stop;j++) {
                const t=j/rows,b=joint(f,j);
                line[j]=b;
                const n=grain(i,j,salt);
                const width=(main?.0048*(1-t)+.0018:.00146);
                const layer=sculpt ? b[2] : z;
                const side=sculpt ? .46*(b[3]-.53) : 0;
                if(j>start && (main||n<.88)){
                    const warmth=main?.17+.46*t:-.051+.3*t;
                    stroke(line[j-1],b,width,width*.91,layer,2,ink,i+j,warmth+side,true);
                }
                if(i && previous[j] && n>.46 && j>10) {
                    const last=(j+i)%2 ? previous[j] : previous[j-1] || previous[j];
                    stroke(last,b,.00094,.00096,layer,2,ink,i+j,.14*t-.14+side,true);
                }
                if(j>12 && (n>.91||j+1>=rows*stop)){
                    const dot=.0018+.0015*grain(i,j,salt+2);
                    stroke(b,[b[0]+.0017,b[1]-.0022],dot,dot*.7,layer+.008,2,sparkle,i,.34+side);
                }
            }
            previous.length=0;
            for(let k=0;k<line.length;k++)previous[k]=line[k];
        }
        stroke([x,y+.013],joint(.5,8),.009,.004,z+.009,2,ink,33,.04);
    }
    function ridge(x,y,w,h,z,ink,salt) {
        const points=[];
        for(let k=0;k<=62;k++) {
            const u=k/31-1;
            const v=.70+.15*sin(9*u+salt)+.04*cos(28*u-3*salt)+.19*(grain(k,16,salt)-.5);
            points.push([x+w*u,y-h*v*sqrt(max(0,1-u*u))]);
        }
        points.push([x+w,y+.015],[x-w,y+.015]);
        rock(points,z,ink,salt);
    }
    function distance() {
        // Distant bommies dissolve into the water before they reach the
        // sand shelf. Keep their water-facing edges broken into low tables.
        const far = slope ? pair(0x051434,0x0e3761) : pair(0x062431,0x0c4a57);
        const near = slope ? pair(0x030f2c,0x0a2245) : pair(0x04202d,0x083e4d);
        const groups = slope ?
            [[.14,.36,.57,43],[.44,.18,.205,11],[.96,.24,.39,47],[.839,.111,.255,8]] :
            [[.006,.212,.228,42],[.196,.121,.132,21],[.484,.17,.203,22],[.927,.21,.324,30]];
        for (const [x,w,h,s] of groups) {
            const y=horizon-.028;
            for(let i=0;i<9;i++){
                const q=i*.25-1, u=x+w*q*.86;
                const scale=.43+.57*grain(i,53,s);
                const lift=h*(.35+.52*sqrt(1-q*q))*scale;
                const a=w*(.17+.15*grain(i,50,s));
                const z=-1.25+.016*i;
                pebble(u,y-lift*.43,a*.54,lift*.69,z,far,i+64);
                shelf(u,y-lift*.84,a,lift*.25,z+.003,far,i+18);
                if(scale>.54)stag(u,y-lift*.95,a*.86,h*.21,z+.006,far,i+42,8);
            }
            ridge(x,y,w,.48*h,-1.05,near,s);
        }
        for(let j=0;j<H;j++)for(let i=0;i<W;i++){
            const p=j*W+i;
            if(tag[p]!==1)continue;
            const x=(i+.5)/W,y=(j+.5)/H;
            const edge=y+.02*sin(11*x)+.007*sin(33*x);
            const room = slope ? .55 : .37;
            const plume = .044*bell((x-room)/.32);
            const veil = (slope?.69:.52)*ease(horizon-.21,horizon+.033,edge);
            for(let c=0;c<3;c++){
                const haze=mix(ocean[0][c],ocean[1][c],.18+plume);
                base[3*p+c]=mix(base[3*p+c],haze,.5+.43*veil);
            }
            if(grain(i,j,12)<.95)key[p]=0;
        }
    }
    function tide() {
        // Sand overtakes the distant rocks along a curved, irregular edge.
        const start = W*floor((horizon-.109)*H);
        const tint = base.slice(3*start), oldKey = key.slice(start);
        const oldDepth = depth.slice(start), oldTag = tag.slice(start);
        distance();
        for(let p=start;p<count;p++) {
            if(!tag[p]||depth[p]>-.84)continue;
            const q=p-start;
            const u=(p%W)/W, v=floor(p/W)/H;
            // A shelf can end in blue water as well as in sand. Dissolve
            // both edges before the straight lower limit of the backdrop.
            const h=v+.007*sin(32*u+.1)+.003*cos(u*154)+.014*sin(u*13);
            const a=ease(horizon-.105,horizon-.032,h);
            for(let j=0;j<3;j++)base[3*p+j]=mix(base[3*p+j],tint[3*q+j],a);
            if(grain(p%W,floor(p/W),382)<a){key[p]=oldKey[q];depth[p]=oldDepth[q];tag[p]=oldTag[q];}
        }
    }
    // A handful of colonial sponges rooted in a pocket of living rock.
    // Curved, hollow tubes get a darker opening on the side facing away.
    function sponge(x,y,w,h,z,seed,ink) {
        for(let k=0;k<7;k++){
            const d=(k%2 ? -1 : 1)*(.18+.68*grain(k,24,seed));
            const size=h*(.42+.61*grain(k,13,seed));
            const stem=.11*h*(.47+.77*grain(k,21,seed));
            const baseX=x+d*w*.46;
            const q=z+k*.009;
            const tip=curve(baseX,y+.047*d*size,d*w*.51,size,d*w*.11,
                            stem*.62,stem,q,1,ink,seed+k,.062);
            const [l,t,r,b]=bounds(tip[0]-stem/aspect,tip[1]-.5*stem,tip[0]+stem/aspect,tip[1]+.68*stem);
            for(let j=t;j<b;j++)for(let i=l;i<r;i++){
                const a=((i+.5)/W-tip[0])*aspect/stem;
                const v=((j+.5)/H-tip[1])/stem-d*a*.36;
                const f=hypot(a,v*2.34);
                if(f>1.04)continue;
                paint(i,j,q+.001,1,f>.56?marks.ring:marks.dot,ink,ease(.39,.79,f)*.88);
            }
        }
    }

    // A broken limestone face continues down from the upper shelf. Use
    // the rock surface for both the exposed front and its shallow shoulder.
    function buttress(x,y,w,h,z,body,shoulder,salt) {
        const outline=[[-1,.12],[-.78,-.32],[-.53,-.43],[-.37,-.76],[-.12,-.94],
            [.22,-.79],[.38,-.59],[.70,-.51],[.89,-.22],[1,.15],[.56,.67],
            [.16,.97],[-.32,.92],[-.72,.62]];
        const cap=[[-.81,-.16],[-.58,-.39],[-.40,-.76],[-.14,-.93],[.21,-.79],
            [.38,-.57],[.66,-.48],[.46,-.23],[.08,-.16],[-.25,-.05],[-.55,-.14]];
        const project=profile=>profile.map(([u,v],n)=>[
            x+w*(u+.08*(grain(n,17,salt)-.5)),
            y+h*(v+.10*(grain(n,23,salt)-.5))
        ]);
        rock(project(outline),z,body,salt);
        rock(project(cap),z+.044,shoulder,salt+47);
    }

    function lagoon() {
        // Cantilevered stack. A swim-through below the mid shelf frames
        // the turquoise water and joins the coral head to its sandy apron.
        const far=pair(0x0e1d35,0x275761);
        const limestone=pair(0x111c2d,0x688691), crown=pair(0x203047,0x93a29d);
        ridge(.94,.824,.232,.365,-.90,far,79);
        shelf(.76,.588,.143,.247,-.78,rockInk,55);
        shelf(.626,.611,.173,.133,-.71,edgeInk,67);
        shelf(.797,.457,.149,.109,-.66,edgeInk,111);
        shelf(.706,.406,.112,.082,-.62,rockInk,4);
        shelf(.528,.657,.131,.083,-.58,rockInk,71);
        pebble(.73,.782,.084,.144,-.56,rockInk,43);
        pebble(.67,.827,.135,.079,-.52,edgeInk,54);
        pebble(.82,.811,.122,.139,-.51,rockInk,70);
        shelf(.92,.683,.14,.094,-.50,rockInk,22);
        pebble(.94,.789,.140,.112,-.47,edgeInk,44);
        pebble(.452,.79,.053,.137,-.46,edgeInk,79);
        pebble(.446,.84,.116,.053,-.44,rockInk,71);
        shelf(.573,.539,.118,.071,-.44,rockInk,15);
        shelf(.694,.597,.128,.167,-.43,rockInk,63);
        buttress(.777,.709,.133,.147,-.344,limestone,crown,828);
        buttress(.582,.772,.102,.124,-.292,limestone,crown,262);
        buttress(.897,.768,.106,.106,-.230,limestone,crown,635);
        // Upper terraces in cool ink, interrupted by a rose-pink crest.
        stag(.969,.548,.098,.205,-.64,shade(blue,.65),99,14);
        stag(.864,.414,.115,.214,-.57,shade(periwinkle,.73),119,13);
        stag(.580,.463,.109,.170,-.56,shade(jade,.82),33,16);
        stag(.731,.359,.123,.217,-.49,rose,75,17);
        stag(.811,.404,.092,.159,-.40,raspberry,348,15);
        colony(.659,.395,.049,.041,-.38,shade(periwinkle,.83),18);
        stag(.548,.549,.085,.145,-.36,frost,10,15);
        scroll(.811,.483,.108,-.35,jade,43);
        stag(.681,.478,.064,.137,-.34,periwinkle,95,12);
        colony(.749,.473,.044,.049,-.32,shade(blue,.68),44);
        colony(.586,.508,.047,.055,-.31,shade(lime,.77),20);
        colony(.539,.564,.067,.044,-.30,peacock,67,true);
        stag(.454,.655,.069,.113,-.29,shade(periwinkle,.87),26,9);
        scroll(.469,.628,.076,-.286,rose,13,-1);
        colony(.640,.562,.048,.062,-.272,raspberry,4,true);
        colony(.747,.609,.075,.065,-.268,shade(glow,.79),51,true);
        scroll(.595,.646,.094,-.255,ruby,48,-1);
        colony(.514,.651,.045,.051,-.236,blue,52);
        colony(.803,.591,.078,.041,-.230,peacock,56,true);
        stag(.942,.656,.135,.206,-.22,shade(jade,.93),36,18);
        stag(.871,.668,.048,.085,-.19,rose,81,8);
        colony(.425,.728,.036,.041,-.174,glow,57);
        colony(.453,.769,.064,.051,-.169,violet,82,true);
        colony(.399,.812,.038,.033,-.144,flame,43);
        colony(.480,.808,.037,.046,-.137,peacock,48);
        colony(.713,.749,.043,.053,-.132,blue,125);
        colony(.737,.778,.039,.043,-.12,lime,169);
        colony(.663,.832,.065,.048,-.11,raspberry,27);
        scroll(.992,.740,.081,-.107,peacock,75);
        colony(.936,.808,.072,.06,-.082,shade(periwinkle,.78),61);
        sponge(.558,.659,.032,.083,-.13,593,flame);
        sponge(.915,.787,.038,.079,-.055,5,shade(rose,.82));
        anemone(.838,.832,.078,.168,.116,38);
        colony(.754,.866,.057,.035,-.017,peacock,11,true);
        colony(.878,.889,.057,.031,-.012,rose,85);
        // A low reef tongue in the lower left leads into open water.
        pebble(.026,.96,.159,.162,-.13,edgeInk,17);
        stag(.07,.88,.079,.139,-.08,shade(jade,.84),24,16);
        colony(.137,.95,.047,.054,-.019,blue,52);
        scroll(.041,.912,.094,.031,raspberry,59,-1);
        colony(.007,.997,.080,.052,.064,periwinkle,8,true);
        sponge(.094,.919,.052,.103,.065,74,shade(gold,.88));
        gritStrip([[.151,.977,.22,.057,20,49,.125],[.417,.874,.21,.043,26,113,.102],
            [.828,.918,.45,.046,50,217,.07]],edgeInk);
    }

    function dropOff() {
        // Two buttresses on different planes open onto a dark blue channel.
        const abyss=pair(0x010418,0x12255c), cobalt=pair(0x080a26,0x25418f);
        const shale=pair(0x0b1935,0x44678d), shoulder=pair(0x192743,0x6a91a7);
        rock([[-.02,.09],[.072,.122],[.142,.244],[.209,.288],[.259,.410],[.328,.472],
            [.347,.53],[.293,.604],[.186,.617],[.150,.719],[.316,.859],[.421,.898],
            [.446,.934],[.247,1.01],[-.02,1.01]],-.68,cobalt,64);
        shelf(.184,.469,.173,.147,-.6,abyss,14);
        shelf(.268,.543,.154,.081,-.53,edgeInk,27);
        rock([[-.01,.390],[.115,.371],[.186,.489],[.241,.537],[.30,.54],[.288,.558],
            [.167,.610],[.140,.674],[.228,.757],[.476,.90],[.469,1.03],[-.01,1.03]],-.51,abyss,70);
        shelf(.064,.618,.106,.316,-.5,rockInk,41);
        pebble(.319,.897,.120,.099,-.48,edgeInk,61);
        pebble(.450,.927,.085,.067,-.46,rockInk,43);
        shelf(.979,.787,.193,.24,-.41,cobalt,68);
        shelf(.858,.881,.103,.122,-.40,edgeInk,73);
        ridge(.829,.991,.199,.116,-.37,abyss,138);
        shelf(.984,.654,.118,.064,-.34,edgeInk,83);
        buttress(.123,.639,.159,.176,-.391,shale,shoulder,853);
        buttress(.218,.877,.146,.121,-.254,shale,shoulder,287);
        buttress(.903,.799,.120,.154,-.294,shale,shoulder,612);
        stag(.964,.638,.107,.160,-.29,shade(blue,.69),908,14);
        colony(.939,.680,.070,.066,-.25,peacock,34,true);
        stag(.868,.806,.083,.131,-.24,shade(violet,.81),102,15);
        scroll(.977,.809,.124,-.17,blue,87,-1);
        colony(.828,.91,.076,.053,-.139,peacock,71,true);
        colony(.959,.969,.081,.100,-.10,shade(periwinkle,.75),45);
        stag(.076,.243,.100,.167,-.44,shade(blue,.86),14,11);
        colony(.137,.326,.083,.071,-.41,peacock,23);
        scroll(.06,.353,.132,-.403,periwinkle,13,-1);
        stag(.218,.456,.108,.145,-.37,shade(blue,.77),123,14);
        gorgonian( .279,.493,.179,.378,.080,-.324,flame,33);
        colony(.277,.502,.075,.042,-.275,peacock,67);
        scroll(.182,.513,.101,-.228,blue,44);
        scroll(.349,.553,.077,-.217,shade(periwinkle,.79),37);
        colony(.115,.669,.061,.056,-.179,shade(violet,.75),72);
        colony(.058,.678,.064,.081,-.17,peacock,57,true);
        shelf(.131,.857,.152,.118,-.15,abyss,129);
        shelf(.21,.974,.185,.097,-.13,rockInk,328);
        stag(.25,.864,.093,.117,-.128,blue,662,13);
        gorgonian(.325,.910,.104,.228,.072,-.12,ruby,17);
        colony(.347,.954,.085,.043,-.082,periwinkle,43,true);
        scroll(.209,.931,.105,-.07,peacock,55);
        stag(.017,.958,.118,.232,-.045,shade(periwinkle,.74),43,16);
        colony(.091,.986,.076,.072,.01,blue,42);
        sponge(.162,.914,.042,.095,.024,83,shade(flame,.77));
        sponge(.865,.885,.045,.137,-.06,56,pair(0x712864,0xfd8b74));
        gritStrip([[.440,.945,.23,.065,24,118,.02],[.818,.962,.30,.076,27,73,.025]],edgeInk);
    }
    function contactShadows() {
        // Work from resolved front depths. An open gap cannot cast a
        // shadow, and a lower coral cannot dim the one in front.
        const reaches = [.004, .010, .019, .032, .050, .072];
        const rays = reaches.map((d,k) => [
            Math.round(lightX*d*W/aspect), max(1,Math.round(-lightY*d*H)),
            max(1, Math.round((.002+.18*d)*W/aspect)), .88**k, d
        ]);
        for(let j=1;j<H;j++) for(let i=0;i<W;i++) {
            const k=j*W+i, kind=tag[k], z=depth[k];
            if (!kind || z<-.94) continue;
            const sand=kind===3;
            let shadow=0;
            for(const [dx,dy,spread,fall,d] of rays) {
                const row=j-dy;
                if(row<0)break;
                // The bottom is an inclined receiver. A higher object
                // intersects the light path farther back along that plane.
                const reach=sand ? z-.68+2.3*d : z+.011+.22*d;
                let cover=0;
                for(let side=-1;side<=1;side++) {
                    const x=i+dx+side*spread;
                    if(x<0||x>=W)continue;
                    const p=row*W+x, material=tag[p];
                    if(!material || material===3)continue;
                    const occlusion=ease(reach,reach+(sand?.18:.075),depth[p]);
                    cover+=occlusion*(side===0?.42:.29)*(material===2?.64:1);
                }
                shadow=max(shadow,cover*fall);
            }
            const amount=(sand?.45:.38)*shadow;
            if(amount<.006)continue;
            const p=k*3;
            base[p]*=1-amount;
            base[p+1]*=1-.95*amount;
            base[p+2]*=1-.84*amount;
        }
    }

    // Additional seascapes use the same depth-aware reef brushes.
    if (typeof style === 'function') {
        style({base,depth,key,tag,paint,rock,pebble,gritStrip,stroke,shelf,colony,
               folio,stag,shade,pair,grain,marks,gorgonian,curve,ridge,scroll,sponge});
        return {base,depth,key,tag};
    }
    sea();
    tide();
    if (slope) dropOff(); else lagoon();
    contactShadows();
    return {base,depth,key,tag};
}
