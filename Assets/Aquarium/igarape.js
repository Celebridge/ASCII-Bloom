function igarapeTerrain(W, H) {
  const N = W * H;
  const base = new Float32Array(3 * N);
  const depth = new Float32Array(N).fill(-1.27);
  const key = new Uint8Array(N);
  const tag = new Uint8Array(N);
  const aspect = 16 / 9;
  const { abs, ceil, cos, exp, hypot, imul, max, min, sin, sqrt } = Math;
  const mix = (a, b, t) => a + (b - a) * t;
  const clamp = t => min(1, max(0, t));
  const bell = v => exp(-v * v);
  const glyph = c => c.charCodeAt(0) - 32;
  const stroke = (dx, dy) => abs(dx) > 2.0 * abs(dy) ? '-' :
    abs(dx) < .34 * abs(dy) ? '|' : dx * dy > 0 ? '\\' : '/';
  const smooth = (a, b, x) => {
    const t = clamp((x - a) / (b - a));
    return t * t * (3 - 2 * t);
  };

  function noise(x, y) {
    let n = imul(x + 117, 0x9e3779b1) ^ imul(y + 201, 0x85ebca77);
    n = imul(n ^ (n >>> 15), 0xc2b2ae3d);
    return ((n ^ (n >>> 16)) >>> 0) / 4294967296;
  }

  function colour(k, z, material, mark, r, g, b) {
    depth[k] = z;
    tag[k] = material;
    key[k] = mark;
    base[3 * k] = clamp(r);
    base[3 * k + 1] = clamp(g);
    base[3 * k + 2] = clamp(b);
  }

  function tint(k, z, material, mark, colours, light, opacity = 1) {
    if (depth[k] > z + .0001) return;
    const [lo, hi] = colours;
    const p = 3 * k;
    const t = clamp(light);
    colour(k, z, material, mark,
      mix(base[p], mix(lo[0], hi[0], t), opacity),
      mix(base[p + 1], mix(lo[1], hi[1], t), opacity),
      mix(base[p + 2], mix(lo[2], hi[2], t), opacity));
  }

  function bank(x) {
    return .855 - .123 * bell((x - .155) / .238) - .061 * bell((x - .928) / .125) +
      .009 * sin(26 * x + .6) + .004 * sin(61 * x);
  }

  function channel(x, y) {
    const d = clamp((y - .78) / .23);
    const center = .578 + .131 * d - .023 * sin(4.2 * d);
    return bell((x - center) / (.088 + .10 * d));
  }

  // A bright opening above the water leads into a dark green and tea-coloured basin.
  for (let j = 0; j < H; j++) {
    const y = (j + .5) / H;
    const falloff = smooth(.97, .045, y);
    for (let i = 0; i < W; i++) {
      const x = (i + .5) / W, k = j * W + i;
      const n = noise(i, j);
      const opening = bell((x - .57 - .057 * y) / (.241 - .034 * y));
      const amber = opening * (.36 + .64 * falloff);
      const smoke = bell((x - .25 - .20 * y) / .29) * bell((y - .58) / .42);
      const umberHaze = bell((x - .91) / .18) * bell((y - .68) / .35);
      const puddle = channel(x, y);
      const veil = bell((y - .72) / .27) * puddle;
      const hollow = bell((x - .312) / .215) * bell((y - .774 + .031 * x) / .042);
      const surface = smooth(.135, .002, y) * (.24 + .76 * opening);
      const rings = sin(164 * y + 1.45 * sin(16.4 * x) + .93 * sin(35 * x + 13 * y));
      const wave = smooth(.37, .99, rings) * surface;
      const dust = .014 + .019 * amber + .014 * veil;
      const waterMark = rings > .68 && n < .27 * surface ? glyph('~') : n < dust ? glyph('.') : 0;
      const r = (.042 + .324 * amber + .053 * smoke + .044 * veil + .090 * wave + .032 * umberHaze) *
        (1 - .31 * hollow);
      const g = (.054 + .155 * amber + .091 * smoke + .027 * veil + .063 * wave + .023 * umberHaze) *
        (1 - .39 * hollow);
      const b = (.055 + .045 * amber + .101 * smoke + .013 * veil + .030 * wave + .028 * umberHaze) *
        (1 - .35 * hollow);
      const rim = bank(x);
      if (y < rim) {
        colour(k, -1.27, 0, waterMark, r, g, b);
        continue;
      }

      const d = clamp((y - rim) / (1 - rim));
      const edge = smooth(0, .177, d);
      const patch = sin(91 * y + 10.6 * x + .8 * sin(23 * x)) * sin(14 * x - 12 * y);
      const streak = sin(217 * y + 15 * x + 1.8 * sin(15 * x));
      const silt = .105 + .35 * puddle + .09 * d + .106 * patch + .044 * (n - .5);
      const mark = n < .09 ? '.' : n < .17 ? ',' : streak > .67 && n < .50 ? '-' : ' ';
      colour(k, mix(.18, .385, d), 3, glyph(mark),
        mix(r * .80, .100 + .85 * silt, edge),
        mix(g * .77, .075 + .63 * silt, edge),
        mix(b * .72, .046 + .37 * silt, edge));
    }
  }

  function fill(vertices, visit) {
    const rows = vertices.map(v => v[1]);
    const first = max(0, ceil(min(...rows) * H - .5));
    const last = min(H, ceil(max(...rows) * H - .5));
    for (let j = first; j < last; j++) {
      const y = (j + .5) / H;
      const crossings = [];
      for (let a = 0, b = vertices.length - 1; a < vertices.length; b = a++) {
        const [x0, y0] = vertices[a], [x1, y1] = vertices[b];
        if ((y < y0) !== (y < y1)) crossings.push(mix(x0, x1, (y - y0) / (y1 - y0)));
      }
      crossings.sort((a, b) => a - b);
      for (let a = 0; a + 1 < crossings.length; a += 2) {
        const start = max(0, ceil(crossings[a] * W - .5));
        const end = min(W, ceil(crossings[a + 1] * W - .5));
        for (let i = start; i < end; i++) visit(j * W + i, (i + .5) / W, y, i, j);
      }
    }
  }

  function curve(a, b, c, d, t) {
    return b + .5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - d +
      t * (3 * b - a - 3 * c + d)));
  }

  const hit = new Uint16Array(N);
  const distance = new Float32Array(N);
  const under = new Float32Array(3 * N);
  let brush = 0;

  // Each knot gives a position, half width and the amount of exposed wood.
  // The bright plane follows the grain on one side of the silhouette.
  function wood(knots, z, colours, facing, haze = 0, material = 1, bedDepth = z) {
    const spine = [];
    let length = 0;
    for (let n = 0; n + 1 < knots.length; n++) {
      const a = knots[max(0, n - 1)];
      const b = knots[n];
      const c = knots[n + 1];
      const d = knots[min(n + 2, knots.length - 1)];
      const steps = max(3, ceil(86 * hypot(aspect * (c[0] - b[0]), c[1] - b[1])));
      for (let i = 0; i <= steps; i++) {
        if (!i && n) continue;
        const t = i / steps;
        const x = aspect * curve(a[0], b[0], c[0], d[0], t);
        const y = curve(a[1], b[1], c[1], d[1], t);
        if (spine.length) {
          const [prevX, prevY] = spine[spine.length - 1];
          length += hypot(x - prevX, y - prevY);
        }
        const radius = max(.00065, curve(a[2], b[2], c[2], d[2], t));
        const chipped = .957 + .056 * sin(49 * length + n * .6) + .036 * sin(153 * length + b[0]);
        spine.push([x, y, radius * chipped, mix(b[3], c[3], t), length]);
      }
    }
    brush++;
    for (let n = 1; n < spine.length; n++) {
      const [x0, y0, r0, shade0, t0] = spine[n - 1];
      const [x1, y1, r1, shade1, t1] = spine[n];
      const dx = x1 - x0, dy = y1 - y0;
      const sq = dx * dx + dy * dy;
      if (!sq) continue;
      const inv = 1 / sqrt(sq), radius = max(r0, r1);
      const fromX = max(0, ceil((min(x0, x1) - radius) * W / aspect - .5));
      const toX = min(W, ceil((max(x0, x1) + radius) * W / aspect - .5));
      const fromY = max(0, ceil((min(y0, y1) - radius) * H - .5));
      const toY = min(H, ceil((max(y0, y1) + radius) * H - .5));
      const along = stroke(dx, dy);
      for (let j = fromY; j < toY; j++) {
        const worldY = (j + .5) / H;
        const y = worldY - y0;
        const level = mix(z, bedDepth, smooth(.64, .81, worldY));
        for (let i = fromX; i < toX; i++) {
          const k = j * W + i;
          const x = aspect * (i + .5) / W - x0;
          const u = clamp((x * dx + y * dy) / sq);
          const w = mix(r0, r1, u);
          const rx = x - u * dx, ry = y - u * dy;
          const q = (rx * rx + ry * ry) / (w * w);
          const touched = hit[k] === brush;
          if (q > 1 || (touched && distance[k] <= q)) continue;
          if (depth[k] > level + .0001) continue;
          const side = facing * (dx * ry - dy * rx) * inv / w;
          const t = mix(t0, t1, u), grain = noise(i, j);
          const fray = side + .125 * sin(t * 24.1) + .067 * sin(t * 73.1);
          const plane = smooth(-.30, -.08, fray) * smooth(1.18, .68, fray);
          const grainline=fray*14+1.25*sin(14*t+fray*5)+.43*sin(43*t-2.8*fray);
          const seam=smooth(.36,.96,sin(grainline));
          const flake=sin(grainline*2.82+.65*cos(t*65+side))*.087+
              .15*(grain-.5)+.09*sin(56*t+4*side);
          const scar=bell(8*(fray+.33*sin(t*12.3)-.06))*smooth(-.37,.88,cos(t*27));
          const bark=smooth(.005,.022,w)*smooth(-.7,-.1,z);
          const ridge=bark*(.21+.56*plane)*(flake+.10*cos(t*22+4*side)-.53*scar);
          const light = (mix(shade0, shade1, u) * (.24 + .61 * plane) + .14 * seam * plane) *
            (1 - .25 * smooth(.72, 1, q))+ridge;
          const mark = grain < .095 ? '.' : grain < .14 ? ',' :
            grain < .32 + .27 * plane ? along : bark>.1&&seam>.46?'=':bark>.3&&grain>.83?':':' ';
          if (haze) {
            for (let c = k * 3; c < k * 3 + 3; c++) {
              if (touched) base[c] = under[c];
              else under[c] = base[c];
            }
          }
          const density = haze ? haze * smooth(1, .10, q) : 1;
          tint(k, level, material, glyph(mark), colours, light, density);
          hit[k] = brush;
          distance[k] = q;
        }
      }
    }
  }

  const greenShadow = [[.027, .065, .064], [.144, .201, .180]];
  const teaShadow = [[.059, .047, .045], [.238, .177, .122]];
  const drowned = [[.051, .046, .039], [.456, .330, .190]];
  const heartwood = [[.060, .042, .033], [.716, .461, .239]];
  const ochreWood = [[.082, .060, .043], [.772, .550, .293]];
  const rootlets = [[.100, .073, .050], [.587, .393, .185]];

  // Remote verticals lose their edges in the water. Their forks break up the grove.
  wood([[.293,-.04,.023,.32],[.291,.21,.019,.27],[.310,.39,.013,.18],[.305,.58,.015,.17],
    [.266,.78,.022,.16]], -.91, greenShadow, -1, .56);
  wood([[.300,.31,.011,.27],[.342,.396,.009,.24],[.401,.445,.005,.20],[.456,.50,.001,.13]], -.90, greenShadow, -1, .56);
  wood([[.414,-.04,.013,.37],[.381,.25,.010,.32],[.364,.49,.006,.27],[.327,.81,.012,.14]], -.88, teaShadow, -1, .47);
  wood([[.378,.281,.007,.36],[.420,.307,.006,.31],[.453,.270,.004,.26],[.497,.263,.001,.17]], -.87, teaShadow, 1, .58);
  wood([[.423,.307,.005,.35],[.454,.366,.003,.26],[.49,.381,.001,.17]], -.865, teaShadow, 1, .53);
  wood([[.176,-.02,.014,.2],[.209,.24,.011,.28],[.191,.48,.013,.20],[.220,.77,.018,.16]], -.85, greenShadow, 1, .66);
  wood([[.748,-.04,.021,.34],[.787,.173,.014,.32],[.799,.317,.010,.28],[.780,.498,.014,.21],
    [.825,.796,.020,.19]], -.84, teaShadow, 1, .61);
  wood([[.799,.310,.008,.36],[.841,.356,.006,.29],[.887,.399,.004,.23],[.932,.50,.001,.15]], -.83, teaShadow, -1, .69);
  wood([[.938,-.04,.017,.28],[.924,.21,.013,.24],[.941,.42,.017,.20],[.907,.81,.023,.22]], -.82, greenShadow, -1, .48);
  wood([[1.025,.139,.023,.33],[.941,.194,.014,.42],[.886,.272,.010,.44],
    [.877,.387,.006,.28],[.835,.468,.001,.20]], -.81, teaShadow, 1, .75);
  wood([[.891,.261,.006,.36],[.848,.239,.004,.37],[.799,.252,.001,.18]], -.80, teaShadow, -1, .62);
  wood([[.665,-.03,.010,.33],[.643,.12,.007,.29],[.652,.28,.006,.22],[.692,.42,.001,.10]], -.79, teaShadow, 1, .31);
  wood([[.009,-.02,.012,.24],[.026,.28,.012,.24],[.011,.54,.015,.17],[.031,.75,.009,.10]], -.77, greenShadow, -1, .68);

  // Submerged deadfall at the back of the bend.
  wood([[.874,.817,.033,.43],[.830,.757,.022,.44],[.831,.712,.013,.32],[.857,.638,.001,.24]], -.65, drowned, 1, .68);
  wood([[.837,.754,.011,.43],[.783,.727,.008,.43],[.754,.681,.003,.30],[.728,.661,.001,.23]], -.64, drowned, -1, .67);
  wood([[.886,.790,.019,.33],[.799,.797,.012,.31],[.711,.815,.008,.40],[.641,.811,.001,.25]], -.62, drowned, 1, .65);
  wood([[.865,.800,.014,.53],[.904,.752,.010,.43],[.943,.736,.007,.40],[.994,.691,.001,.29]], -.615, drowned, -1, .64);
  wood([[.020,.674,.028,.46],[.145,.623,.021,.51],[.264,.583,.012,.58],[.352,.479,.008,.46],[.386,.412,.001,.30]], -.61, drowned, 1, .78);
  wood([[.231,.600,.012,.42],[.291,.619,.007,.33],[.342,.604,.003,.32],[.393,.623,.001,.31]], -.60, drowned, -1, .72);

  // The flared trunk and its roots make a single diagonal gesture across the tank.
  wood([[-.070,.232,.106,.33],[.022,.329,.070,.43],[.093,.485,.050,.53],
    [.113,.594,.052,.57],[.176,.699,.073,.63],[.213,.777,.056,.54],
    [.242,.813,.038,.46],[.290,.831,.016,.37],[.340,.858,.001,.29]], -.16, heartwood, -1, 0, 1, .435);
  wood([[.032,.365,.043,.56],[.066,.260,.042,.62],[.104,.194,.027,.57],
    [.127,.099,.019,.60],[.188,.043,.008,.62],[.233,.006,.001,.50]], -.18, heartwood, 1);
  wood([[.090,.230,.016,.49],[.142,.215,.012,.66],[.185,.178,.009,.61],
    [.205,.160,.005,.57],[.257,.170,.001,.42]], -.183, heartwood, -1);
  wood([[.149,.212,.006,.53],[.177,.271,.005,.50],[.205,.287,.001,.44]], -.184, drowned, 1);
  wood([[.160,.741,.044,.57],[.229,.701,.038,.71],[.292,.674,.025,.77],
    [.336,.593,.017,.82],[.398,.555,.013,.76],[.454,.527,.009,.69],
    [.502,.480,.006,.59],[.559,.461,.001,.43]], -.175, heartwood, -1);
  wood([[.323,.627,.013,.58],[.345,.514,.011,.62],[.363,.461,.006,.60],
    [.367,.392,.001,.38]], -.182, heartwood, -1);
  wood([[.351,.570,.006,.65],[.388,.579,.005,.60],[.433,.570,.003,.55],
    [.474,.594,.001,.39]], -.185, ochreWood, -1);
  wood([[.332,.599,.006,.64],[.348,.660,.004,.58],[.375,.689,.001,.48]], -.186, heartwood, 1);
  wood([[.493,.490,.006,.60],[.532,.504,.004,.51],[.559,.490,.002,.47],
    [.590,.496,.0008,.38]], -.187, drowned, -1);
  wood([[.102,.518,.022,.52],[.143,.509,.017,.54],[.171,.472,.011,.59],[.213,.439,.006,.52],
    [.243,.457,.001,.41]], -.19, heartwood, -1);
  wood([[.180,.465,.005,.42],[.198,.394,.005,.49],[.221,.359,.003,.48],[.220,.322,.001,.21]], -.193, drowned, 1);

  // A shallow arch leaves a pocket of dark water over the leaf bank.
  wood([[.196,.778,.024,.39],[.251,.755,.029,.55],[.309,.713,.020,.66],[.367,.721,.015,.66],
    [.438,.693,.012,.70],[.490,.702,.008,.64],[.537,.673,.005,.57],[.601,.674,.001,.39]],
    -.21, drowned, -1, 0, 1, .429);
  wood([[.354,.719,.008,.57],[.383,.754,.007,.51],[.424,.760,.005,.46],
    [.471,.805,.001,.34]], -.225, drowned, -1, 0, 1, .408);
  wood([[.477,.700,.005,.60],[.502,.731,.004,.54],[.534,.739,.002,.44],
    [.564,.726,.001,.36]], -.23, drowned, 1, 0, 1, .36);

  // Roots that reach the bottom sit in front of the sand instead of masking the water.
  wood([[.187,.735,.021,.47],[.168,.779,.041,.64],[.133,.820,.031,.58],
    [.061,.860,.019,.51],[-.003,.871,.008,.40],[-.037,.903,.001,.32]], .42, heartwood, 1);
  wood([[.181,.752,.016,.43],[.212,.798,.026,.64],[.256,.843,.023,.62],
    [.319,.852,.013,.63],[.373,.876,.008,.55],[.443,.915,.001,.45]], .45, ochreWood, -1);
  wood([[.202,.794,.015,.49],[.214,.855,.024,.62],[.203,.897,.014,.55],
    [.228,.941,.010,.48],[.285,.982,.001,.35]], .46, heartwood, 1);
  wood([[.261,.846,.019,.66],[.302,.828,.013,.59],[.375,.818,.008,.63],
    [.424,.811,.004,.56],[.461,.770,.001,.49]], .47, heartwood, -1);
  wood([[.055,.858,.008,.53],[.077,.903,.006,.49],[.118,.932,.004,.41],
    [.149,.978,.001,.34]], .48, heartwood, -1);

  // The downstream bank is seen through several staggered roots. Keep
  // a window into the amber clearing between the two flooded banks.
  wood([[1.02,.245,.056,.27],[.967,.334,.041,.39],[.928,.484,.036,.58],
    [.917,.609,.031,.51],[.948,.748,.049,.43],[.972,.859,.061,.22]],-.37,drowned,1,.17,1,.38);
  wood([[1.038,.470,.073,.24],[.981,.594,.041,.37],[.950,.656,.039,.48],
    [.866,.747,.025,.52],[.759,.791,.012,.58],[.723,.814,.005,.4],[.681,.868,.0013,.26]],
    -.16,heartwood,1,0,1,.41);
  wood([[.927,.694,.015,.39],[.898,.741,.013,.46],[.872,.805,.009,.58],[.818,.825,.006,.51],
    [.745,.839,.0015,.35]],-.09,ochreWood,-1,0,1,.42);
  wood([[.857,.753,.011,.53],[.823,.728,.007,.54],[.780,.729,.004,.54],
    [.759,.685,.001,.28]],-.046,heartwood,1);
  wood([[.787,.731,.0028,.42],[.747,.735,.002,.36],[.716,.703,.0008,.25]],-.034,drowned,1);
  wood([[1.045,.523,.054,.49],[.980,.688,.044,.69],[.979,.769,.024,.58],[.94,.824,.020,.54],
    [.909,.85,.014,.53],[.871,.919,.002,.47]],.069,heartwood,1,0,1,.455);
  wood([[.966,.782,.012,.53],[.937,.871,.009,.43],[.945,.918,.003,.39],[.938,.953,.0013,.32]],.467,drowned,1);
  wood([[.037,.787,.014,.6],[.139,.736,.014,.37],[.26,.719,.011,.42],[.325,.654,.007,.50],
    [.35,.572,.008,.42],[.403,.451,.0044,.33],[.44,.441,.0016,.34]],-.118,drowned,-1);
  wood([[.352,.566,.0052,.42],[.381,.531,.0038,.47],[.434,.530,.003,.53],
    [.505,.492,.0008,.21]],-.087,rootlets,1);
  const rust = [[.111, .051, .033], [.699, .360, .144]];
  const copper = [[.140, .079, .038], [.728, .479, .196]];
  const umber = [[.066, .043, .031], [.486, .317, .161]];
  const gold = [[.158, .103, .051], [.836, .607, .278]];
  const olive = [[.062, .071, .050], [.557, .548, .216]];
  const floating = [[.044, .108, .039], [.587, .815, .260]];
  const litter = [rust, copper, umber, umber, gold, olive];
  const tau = 2 * Math.PI;

  function leaf(cx, cy, length, width, azimuth, z, colours, seed, light, material = 1) {
    const cs = cos(azimuth), sn = sin(azimuth);
    const corners = [];
    const bend = noise(seed, 17) - .5;
    for (const side of [1, -1]) {
      for (let n = 0; n <= 11; n++) {
        const t = (side === 1 ? n : 11 - n) / 11;
        const u = length * (t - .5);
        const v = width * sin(Math.PI * t) * (bend + side * (1.22 - .43 * t) *
          (.72 + .32 * noise(seed + n, 14 + side)));
        corners.push([cx + (cs * u - sn * v) / aspect, cy + sn * u + cs * v]);
      }
    }
    const line = stroke(cs, sn);
    fill(corners, (k, x, y, i, j) => {
      const px = (x - cx) * aspect, py = y - cy;
      const u = (px * cs + py * sn) / length + .5;
      const v = (py * cs - px * sn) / width - bend * sin(Math.PI * u);
      const rib = abs(v) < .094;
      const folded = v < 0 ? .24 : -.12;
      const veins = sin(31.5 * u + 3.36 * abs(v)) > .83;
      const n = noise(i, j);
      const shade = light + folded + (rib ? .20 : veins ? .06 : 0) +
        .082 * (n - .5) - .28 * abs(v) - .17 * (u - .47) * (u - .47);
      tint(k, z, material, glyph(rib ? line : veins ? ':' : n < .32 ? ',' : ' '), colours, shade);
    });
  }

  // Receding drifts sit in the lee of each bank. The meandering sand stays open.
  for (let n = 0; n < 164; n++) {
    const x = noise(n, 41);
    const d = .088 + .90 * noise(n, 45);
    const y = mix(bank(x), 1.014, d);
    if (noise(n, 43) < .87 * channel(x, y)) continue;
    const length = (.021 + .088 * noise(n, 47)) * (.46 + .79 * d);
    const width = length * (.11 + .15 * noise(n, 49));
    const z = .235 + .286 * d;
    const pigment = litter[noise(n, 55) * litter.length | 0];
    leaf(x, y, length, width, (noise(n, 51) - .5) * tau, z,
      pigment, n + 180, .35 + .20 * noise(n, 53) + .10 * channel(x, y));
  }

  // Larger curled blades stopped by the roots right at the front pane.
  leaf(.048,.944,.232,.044,.16,.570,olive,472,.52);
  leaf(.079,.928,.171,.047,-.86,.559,umber,473,.60);
  leaf(.148,.984,.274,.056,.19,.578,rust,478,.60);
  leaf(.239,.927,.127,.025,-.67,.544,olive,477,.62);
  leaf(.769,.977,.228,.057,-.36,.574,copper,474,.50);
  leaf(.997,.934,.275,.056,.38,.573,umber,469,.55);
  leaf(.915,.927,.213,.048,-.59,.579,olive,468,.52);
  leaf(.333,.908,.154,.034,.19,.536,copper,481,.60);
  leaf(.373,.902,.100,.020,-.62,.542,rust,491,.50);
  leaf(.310,.945,.147,.029,-.43,.551,gold,504,.59);
  leaf(.402,.959,.132,.029,.52,.556,umber,510,.57);
  leaf(.480,.914,.105,.021,-.22,.552,copper,521,.51);
  leaf(.621,.951,.082,.015,-.08,.540,ochreWood,525,.45);
  leaf(.826,.889,.136,.023,-.56,.529,olive,541,.63);
  leaf(.873,.924,.150,.031,.25,.538,copper,545,.60);
  leaf(.925,.964,.158,.034,-.25,.552,rust,549,.55);

  wood([[.323,.894,.006,.42],[.404,.916,.005,.53],[.440,.892,.003,.58],
    [.481,.894,.001,.54]], .554, drowned, -1);
  wood([[.482,.984,.004,.42],[.544,.976,.004,.51],[.589,.962,.002,.55],
    [.616,.963,.001,.43]], .555, drowned, 1);
  wood([[.809,.941,.007,.53],[.871,.926,.006,.57],[.897,.893,.003,.67],
    [.944,.894,.001,.46]], .556, drowned, -1);
  wood([[.885,.910,.004,.51],[.923,.934,.003,.41],[.961,.931,.001,.31]], .557, drowned, 1);

  // Rafts of floaters leave strands behind as they spread into the opening.
  wood([[.073,.031,.0028,.62],[.066,.083,.0019,.49],[.076,.133,.0012,.36],
    [.065,.180,.0007,.19]], -.106, rootlets, -1, 0, 2);
  wood([[.091,.031,.0025,.65],[.099,.090,.0021,.58],[.097,.142,.0015,.33],
    [.110,.211,.0006,.25]], -.105, rootlets, -1, 0, 2);
  wood([[.265,.029,.0033,.70],[.254,.077,.0026,.56],[.262,.130,.0017,.45],
    [.243,.228,.0007,.19]], -.104, rootlets, 1, 0, 2);
  wood([[.257,.107,.0018,.48],[.242,.130,.0011,.35],[.231,.162,.0007,.21]], -.103, rootlets, 1, 0, 2);
  wood([[.299,.046,.0035,.73],[.304,.097,.0026,.53],[.291,.171,.0018,.37],
    [.301,.252,.0007,.19]], -.102, rootlets, -1, 0, 2);
  wood([[.304,.095,.0016,.51],[.324,.129,.0014,.39],[.325,.192,.0007,.22]], -.101, rootlets, -1, 0, 2);
  wood([[.337,.024,.0029,.65],[.349,.075,.0021,.46],[.345,.141,.001,.25]], -.10, rootlets, 1, 0, 2);
  wood([[.421,.035,.0035,.73],[.419,.093,.0026,.60],[.425,.137,.0017,.37],
    [.409,.208,.0008,.19]], -.09, rootlets, 1, 0, 2);
  wood([[.419,.090,.0018,.44],[.403,.119,.0012,.33],[.393,.157,.00065,.16]], -.088, rootlets, -1, 0, 2);
  wood([[.450,.027,.0032,.74],[.456,.073,.0023,.61],[.445,.127,.0014,.38],
    [.451,.173,.0006,.25]], -.084, rootlets, -1, 0, 2);
  wood([[.467,.024,.0024,.65],[.466,.063,.0017,.47],[.473,.124,.0007,.27]], -.083, rootlets, 1, 0, 2);
  wood([[.393,.021,.0026,.61],[.388,.063,.0014,.45],[.382,.101,.0007,.29]], -.082, rootlets, 1, 0, 2);
  leaf(.021,.012,.036,.009,-.38,.007,floating,602,.31,2);
  leaf(.048,.016,.048,.012,.21,.008,floating,604,.39,2);
  leaf(.071,.028,.050,.014,.23,.009,floating,607,.57,2);
  leaf(.095,.029,.046,.011,-.42,.010,floating,609,.50,2);
  leaf(.119,.011,.044,.010,-.42,.011,floating,614,.43,2);
  leaf(.223,.023,.046,.009,.24,.012,floating,618,.46,2);
  leaf(.246,.027,.033,.008,.30,.013,floating,623,.52,2);
  leaf(.266,.029,.061,.014,-.34,.014,floating,625,.65,2);
  leaf(.282,.013,.044,.010,-.08,.015,floating,627,.49,2);
  leaf(.299,.044,.059,.014,.35,.016,floating,631,.64,2);
  leaf(.325,.053,.033,.008,-.22,.017,floating,635,.57,2);
  leaf(.335,.026,.062,.013,-.39,.018,floating,640,.72,2);
  leaf(.354,.021,.040,.008,.32,.019,floating,644,.56,2);
  leaf(.383,.022,.045,.009,-.23,.024,floating,560,.46,2);
  leaf(.416,.032,.055,.012,.15,.025,floating,563,.66,2);
  leaf(.436,.017,.047,.011,-.44,.026,floating,571,.65,2);
  leaf(.462,.026,.053,.013,-.24,.027,floating,574,.72,2);
  leaf(.491,.017,.042,.008,.39,.028,floating,581,.54,2);
  leaf(.732,.027,.032,.008,-.26,-.48,olive,585,.42,2);
  leaf(.750,.032,.022,.006,.18,-.47,olive,588,.43,2);
  return { base, depth, key, tag };
}
