function iwagumiTerrain(W, H) {
  const N = W * H;
  const base = new Float32Array(3 * N);
  const depth = new Float32Array(N).fill(-1.27);
  const key = new Uint8Array(N);
  const tag = new Uint8Array(N);
  const { abs, ceil, cos, exp, floor, hypot, imul, max, min, sin, sqrt } = Math;
  const clamp = t => min(1, max(0, t));
  const mix = (a, b, t) => a + (b - a) * t;
  const smooth = t => t * t * (3 - 2 * t);
  const ease = (a, b, t) => smooth(clamp((t - a) / (b - a)));
  const bell = t => exp(-t * t);
  const ink = mark => mark.charCodeAt(0) - 32;

  function grain(x, y, z = 0) {
    let n = imul(x + 73, 0x9e3779b1) ^ imul(y + 43, 0x85ebca77) ^ imul(z, 0x27d4eb2d);
    n = imul(n ^ (n >>> 15), 0xc2b2ae3d);
    return ((n ^ (n >>> 16)) >>> 0) / 4294967296;
  }

  function mottling(x, y) {
    const i = floor(x), j = floor(y);
    const u = smooth(x - i), v = smooth(y - j);
    return mix(mix(grain(i, j), grain(i + 1, j), u), mix(grain(i, j + 1), grain(i + 1, j + 1), u), v);
  }

  function mineral(x, y, z) {
    const i = floor(x), j = floor(y), k = floor(z);
    const u = smooth(x - i), v = smooth(y - j), w = smooth(z - k);
    const a = mix(mix(grain(i, j, k), grain(i + 1, j, k), u),
      mix(grain(i, j + 1, k), grain(i + 1, j + 1, k), u), v);
    const b = mix(mix(grain(i, j, k + 1), grain(i + 1, j, k + 1), u),
      mix(grain(i, j + 1, k + 1), grain(i + 1, j + 1, k + 1), u), v);
    return mix(a, b, w);
  }

  function paint(k, z, material, mark, r, g, b) {
    if (depth[k] > z + .0001) return;
    depth[k] = z;
    tag[k] = material;
    key[k] = ink(mark);
    base[3 * k] = clamp(r);
    base[3 * k + 1] = clamp(g);
    base[3 * k + 2] = clamp(b);
  }

  // World Y is up. The camera is just high enough to see the sand bend
  // beyond the nearer rocks. All three surfaces (stone, soil and roots)
  // project through this same lens and use the same playback depth.
  const focal = .755, vertical = focal * (16 / 9);
  const horizon = .417, eye = .784;
  const front = 1.43, back = 5.70;
  const far = 1 / back, range = 1 / front - far;
  const atDepth = t => 1 / (far + range * t);
  const near = z => (1 / z - far) / range;
  const waterDepth = z => -.67 + 1.03 * near(z);
  const screenX = (x, z) => .5 + focal * x / z;
  const screenY = (y, z) => horizon + vertical * (eye - y) / z;
  const worldX = (x, z) => (x - .5) * z / focal;
  const hitZ = new Float32Array(N).fill(Infinity);

  for (let j = 0; j < H; j++) {
    const y = (j + .5) / H;
    const surface = ease(.145, .0, y);
    for (let i = 0; i < W; i++) {
      const x = (i + .5) / W, k = j * W + i;
      const lamp = bell((x - .41 - .10 * y) / (.37 + .015 * y));
      const scatter = bell((x - .520 + .055 * (y - .58)) / (.171 + .168 * (1 - y))) * bell((y - .596) / .192);
      const n = grain(i, j);
      const ripples = sin(112 * y + 2.0 * sin(13 * x) + .65 * cos(31 * x - 106 * y));
      const glint = .028 * max(0, ripples) * surface * lamp;
      const mark = ripples > .56 && n < surface * lamp * .22 ? (n < .035 ? '=' : '~') :
        n < .008 * lamp ? '.' : ' ';
      paint(k, -1.27, 0, mark,
        .019 + .053 * lamp + .128 * scatter + .64 * glint,
        .047 + .109 * lamp + .168 * scatter + .90 * glint,
        .054 + .144 * lamp + .171 * scatter + glint);
    }
  }

  function channel(x, t) {
    const center = .523 + .057 * bell((t - .255) / .137) - .099 * bell((t - .647) / .199) +
      .006 * ease(.72, .94, t);
    const breadth = .015 + .129 * max(0, t) ** 1.64 + .008 * sin(7.1 * max(0, t));
    return (x - center) / breadth;
  }

  function hill(x, t, cx, ct, w, spread, shear) {
    return bell((t - ct) / spread) * bell((x - cx + shear * (t - ct)) / w);
  }

  function grade(x, t) {
    const sides = .21 * hill(x, t, .117, .053, .246, .22, -.32) +
      .12 * hill(x, t, .043, .029, .064, .112, .33) +
      .047 * hill(x, t, .004, .002, .038, .083, -.39) -
      .041 * hill(x, t, .019, .013, .026, .076, .42) +
      .051 * hill(x, t, .265, .015, .061, .091, -.42) -
      .065 * hill(x, t, .179, .032, .082, .111, -.16) +
      .23 * hill(x, t, .932, .04, .250, .28, .20) +
      .24 * hill(x, t, .226, .297, .173, .168, -.41) +
      .28 * hill(x, t, .780, .362, .166, .185, .55) +
      .112 * hill(x, t, .133, .628, .181, .162, -.17) +
      .137 * hill(x, t, .845, .700, .191, .145, .19);
    const folds = .015 * sin(23 * x + 16 * t) + .009 * sin(13 * x - 35 * t);
    const grains = .014 * (mottling(27 * x, 29 * t) - .5);
    const crowns = .038 * ease(.25, .0, t) * (mottling(54 * x + 2, 10 * t - 1) - .36);
    const hollow = channel(x, t);
    return .034 + sides + (folds + grains + crowns) * ease(.6, 1.7, abs(hollow)) - .048 * bell(hollow * .64);
  }

  // The stone volumes are irregular polyhedra displaced in three dimensions.
  // Bedding distorts both the profile and the surface normals. Tall sections
  // protrude from the rock at different depths instead of sharing a silhouette.
  const planes = [
    [-.93, .20, -.25, .82], [.89, -.06, -.37, .81], [-.34, .17, -.90, .75],
    [.52, .09, -.83, .72], [-.62, -.36, -.71, .73], [.69, -.48, -.49, .79],
    [-.65, .61, -.45, .79], [.47, .64, -.62, .81], [.37, .53, .76, .80],
    [-.34, .33, .88, .84], [.83, -.16, .42, .78], [-.77, -.34, .52, .81],
    [-.25, .95, .19, .81], [.68, .73, .09, .82], [.03, -.98, -.12, .81],
  ];
  const rocks = [];

  function stone(x, t, rx, ry, rz, angle, lean, seed, burial = .35, dressing = true) {
    const z = atDepth(t);
    const cx = worldX(x, z), cy = grade(x, t) + ry * burial;
    const cosA = cos(angle), sinA = sin(angle);
    const size = min(rx, ry, rz);
    const span = hypot(rx * (1.32 + abs(lean)), rz * 1.45);
    const dx = min(span, (1.37 + abs(lean)) * rx * abs(cosA) + 1.43 * rz * abs(sinA));
    const dz = min(span, (1.37 + abs(lean)) * rx * abs(sinA) + 1.43 * rz * abs(cosA));
    const faces = planes.map(([a, b, c, limit], i) => [a, b, c, limit + .25 * (grain(seed, i) - .5)]);
    const seam = .41 + .15 * grain(seed, 380);
    const retreat = .12 + .30 * grain(seed, 263);
    rocks.push({ cx, cy, cz: z, rx, ry, rz, cosA, sinA, lean, seed, size, seam, retreat, faces, dx, dz,
      y0: cy - 1.24 * ry, y1: cy + 1.24 * ry, dressing });
  }

  // Place separate groups from the back glass to the foreground. The two
  // peaks of the tall right-hand group sit on different depth planes.
  // Each row specifies x and depth, radii, yaw, lean, and a geology seed.
  stone(.086, .042, .258, .184, .25, -.32, .34, 82);
  stone(.164, .049, .246, .172, .27, .42, .41, 53);
  stone(.024, .150, .127, .106, .17, .25, .49, 46);
  stone(.515, .023, .12, .10, .19, -.32, .35, 42);
  stone(.569, .052, .132, .109, .16, .15, .38, 44);
  stone(.541, .011, .062, .058, .098, -.27, .34, 38);
  stone(.463, .090, .16, .16, .21, -.07, .59, 61);
  stone(.683, .082, .27, .19, .25, .33, .37, 64);
  stone(.899, .103, .36, .29, .29, -.32, .54, 80);
  stone(.313, .138, .31, .23, .32, .48, .43, 76);
  stone(.382, .241, .19, .20, .24, .36, .35, 71);
  stone(.478, .241, .14, .11, .19, -.35, .47, 35);
  stone(.874, .304, .43, .33, .43, -.21, .34, 74);
  stone(.232, .338, .39, .29, .37, -.42, .31, 17);
  stone(.112, .345, .154, .16, .213, .36, .39, 47);
  stone(.356, .342, .169, .128, .24, -.36, .31, 50);
  stone(.281, .423, .285, .299, .34, .36, .40, 32);
  stone(.737, .461, .384, .555, .362, -.38, .41, 78);
  stone(.781, .410, .201, .439, .223, .16, .49, 97, .325);
  stone(.686, .534, .270, .338, .300, .432, .59, 20, .147);
  stone(.820, .538, .252, .298, .299, .61, .29, 77, .14);
  stone(.594, .562, .121, .167, .195, -.51, .31, 67);
  stone(.187, .560, .287, .17, .293, -.61, .39, 37);
  stone(.322, .652, .111, .104, .138, .44, .32, 52);
  stone(.751, .699, .221, .163, .251, -.59, .39, 35);
  stone(.800, .712, .113, .108, .159, .16, .65, 58, .23);
  stone(.958, .767, .217, .170, .213, .41, .51, 16);
  stone(.104, .816, .248, .183, .217, .12, .58, 66);
  stone(.227, .829, .132, .087, .156, -.36, -.14, 94);
  stone(.647, .850, .068, .086, .092, .40, .53, 26);
  stone(.026, .983, .212, .155, .198, .50, .42, 21, .44);
  stone(.936, .971, .232, .169, .241, -.35, .38, 27, .26);
  const banks = rocks.slice();

  for (let n = 0; n < 185; n++) {
    const t = .015 + .97 * grain(n, 75);
    const x = grain(n, 998), edge = abs(channel(x, t));
    const patch = mottling(21 * x + 11, 14 * t - 6);
    if (edge > 1.55 && patch < .54) continue;
    if (edge < .53 && grain(n, 814) < .73) continue;
    const size = .009 + .042 * grain(n, 63) ** 2.1;
    stone(x, t, size * (1.1 + .6 * grain(n, 818)), size * (.37 + .63 * grain(n, 23)),
      size * (1.10 + .48 * grain(n, 30)), 2.4 * grain(n, 793), .38, 610 + n, .02, false);
  }

  function bedding(r, u, v, w, coarse) {
    return r.seam * u - .65 * v + .22 * w + .082 * sin(4.2 * v + 3.7 * w + .4 * u) +
      .127 * (coarse - .5);
  }

  function rockField(r, X, Y, Z) {
    const x = X - r.cx, z = Z - r.cz, v = (Y - r.cy) / r.ry;
    const u = (r.cosA * x + r.sinA * z) / r.rx - r.lean * v;
    const w = (r.cosA * z - r.sinA * x) / r.rz - r.retreat * v;
    return rockLocalField(r, u, v, w);
  }

  function rockLocalField(r, u, v, w) {
    const s = r.seed;
    const coarse = mineral(2.14 * u + s, 2.55 * v, 2.4 * w - .07 * s);
    const layer = bedding(r, u, v, w, coarse);
    const chipped = mineral(5.2 * u + s * .29, 5.4 * v, 4.6 * w - 3.5);
    const ledge = layer * (3.3 + .7 * sin(s)) + .21 * sin(6 * w - 4 * v + .03 * s) +
      .16 * sin(6.3 * u - 2.0 * w) + .24 * layer * layer * (u + w);
    const step = ledge - floor(ledge + .5);
    const recess = max(0, 1 - abs(step + .04) * (step < -.04 ? 9 : 4)) * (.031 + .135 * chipped);
    const joint = abs(.76 * u + .23 * v - .43 * w + .26 * (chipped - .5) + .16 * sin(3.0 * v + s));
    const cleft = .15 * max(0, 1 - joint * 8.6) * ease(.15, .64, coarse);
    const rough = r.dressing ? mineral(13.0 * u + .8 * s, 16 * v + 2.4 * w, 13 * w) : .5;
    // Faults cut across the bedding. Near the fault the exposed edge has
    // a steeper face on one side and a broken apron of chips on the other.
    const fault = .72 * u + .48 * w - .37 * v + .16 * sin(4.2 * v + .71 * s) + .11 * (chipped - .5);
    const apron = ease(-.12, -.018, fault) * ease(.29, .14, fault) * ease(.16, .62, coarse);
    const weather = .31 * (coarse - .5) + .116 * (chipped - .5) + .070 * (rough - .5) +
      recess + cleft + .136 * apron;
    const a = u + .062 * sin(3.7 * v + 4.3 * w + s) + .082 * (coarse - .5);
    const b = v + .054 * sin(6.6 * u - 4.1 * w - s);
    const c = w + .062 * sin(4.7 * u + 4.8 * v + .25 * s);
    let edge = -2;
    for (let n = 0; n < r.faces.length; n++) {
      const p = r.faces[n];
      edge = max(edge, p[0] * a + p[1] * b + p[2] * c - p[3]);
    }
    return edge + weather;
  }

  const light = [-.494, .814, -.304];
  function contact(X, Z) {
    let shadow = 0;
    for (const r of banks) {
      const x = (X - r.cx) / r.dx;
      const z = (Z - r.cz) / r.dz;
      if (abs(x) > 1.55 || abs(z) > 1.60) continue;
      const ring = bell(1.6 * (x - .23)) * bell(1.75 * (z - .22));
      shadow = max(shadow, ring);
    }
    return shadow;
  }

  // Trace through the local relief before the broad pool of daylight reaches
  // the stone. An adjacent overhang casts the same shadow as its own ledge.
  function rockLight(r, X, Y, Z) {
    let lightness = 1;
    for (const neighbor of banks) {
      const dx = X - neighbor.cx, dz = Z - neighbor.cz;
      if (dx < -neighbor.dx - .03 || dx > neighbor.dx + .48 ||
          dz < -neighbor.dz - .03 || dz > neighbor.dz + .31 || Y > neighbor.y1) continue;
      const first = neighbor === r ? .018 + .05 * r.size : .024;
      const last = min(.79, (neighbor.y1 - Y) / light[1]);
      const stride = max(.020, neighbor.size * .22);
      for (let s = first; s < last; s += stride) {
        const x = X + light[0] * s, z = Z + light[2] * s;
        if (abs(x - neighbor.cx) > neighbor.dx || abs(z - neighbor.cz) > neighbor.dz) continue;
        const value = rockField(neighbor, x, Y + light[1] * s, z);
        lightness = min(lightness, .24 + 1.8 * ease(-.035, .16, value));
        if (lightness <= .25) return .24;
      }
    }
    return lightness;
  }

  // Sample direct light on the bed at a lower rate than the glyphs. The
  // penumbra can be soft while grains and plant roots stay on the grid.
  const shadeW = 136, shadeH = 108;
  const floorLight = new Float32Array(shadeW * shadeH);
  for (let j = 0; j < shadeH; j++) {
    const t = 1.12 * j / (shadeH - 1), z = atDepth(t);
    for (let i = 0; i < shadeW; i++) {
      const x = i / (shadeW - 1);
      floorLight[j * shadeW + i] = rockLight(null, worldX(x, z), grade(x, t), z);
    }
  }

  function bedLight(x, t) {
    const sx = x * (shadeW - 1), st = t / 1.12 * (shadeH - 1);
    const i = min(shadeW - 2, floor(sx)), j = min(shadeH - 2, floor(st));
    const k = j * shadeW + i;
    return mix(mix(floorLight[k], floorLight[k + 1], sx - i),
      mix(floorLight[k + shadeW], floorLight[k + shadeW + 1], sx - i), st - j);
  }

  function gravel(x, z) {
    const i = floor(x), j = floor(z);
    let relief = 0;
    for (let a = -1; a <= 1; a++) {
      for (let b = -1; b <= 1; b++) {
        const cx = i + a, cz = j + b;
        const s = grain(cx, cz, 21);
        if (s < .32) continue;
        const dx = x - (cx + .11 + .78 * grain(cx, cz, 8));
        const dz = 1.43 * (z - (cz + .11 + .78 * grain(cx, cz, 35)));
        const d = sqrt(dx * dx + dz * dz) / (.15 + .15 * s);
        if (d > 1.24) continue;
        const bump = d < 1 ? .13 - .51 * dx - .34 * dz + .17 * (s - .7) : -.07 * (1.24 - d);
        if (abs(bump) > abs(relief)) relief = bump;
      }
    }
    return relief;
  }

  function groundInk(i, j, x, z, t) {
    const X = worldX(x, z);
    const shade = .67 * contact(X, z) + .33 * (1 - bedLight(x, t));
    const distant = ease(.77, .002, t) * .67;
    const mottled = mottling(5.1 * X + 4.3, 5.7 * z);
    const pocket = mottling(13 * X, 12 * z - 13);
    const n = grain(i, j);
    const ripples = sin(166 * z + 9 * X + 4.3 * sin(11.8 * X + 5.1 * z));
    const groundSlope = 22 * (grade(x + .009, t) - grade(x - .009, t));
    const channelEdge = abs(channel(x, t));
    const roughEdge = .72 * (pocket - .5) + .60 * (mottled - .5);
    const sand = ease(1.24, .71, channelEdge + roughEdge);
    const island = hill(x, t, .37, .73, .17, .11, -.45) + .73 * hill(x, t, .76, .73, .16, .21, .62);
    const daylight = bell((X + .55 - .22 * z) / .83) * bell((z - 2.45) / 1.60);
    const reach = .33 + .25 * daylight + .22 * bell((X - .10 - .09 * z) / .88) + .13 * island;
    const patch = ease(.24, .72, .64 * mottled + .36 * pocket + .11 * island);
    const glade = clamp(reach + .28 * groundSlope - .48 * shade + .29 * patch);
    const fine = mottling(74 * X, 67 * z);
    const scattered = ease(.58, .90, fine) * (.17 + .83 * t);
    const gravelLight = sand * ease(.23, .74, t) * (gravel(43 * X, 38 * z) +
      .38 * gravel(98 * X, 89 * z));
    const wash = bell((X + .21 - .12 * z) / .79) * (.20 + .19 * bell((z - 2.97) / 1.49));
    const silt = mottling(37 * X + 7 * z, 22 * z - 3 * X);
    const sandLight = clamp(.33 + wash + .39 * (mottled - .5) + .083 * ripples + .23 * scattered +
      .19 * (silt - .5) + .24 * (n - .5) + gravelLight - .34 * shade);
    const char = sand > .56 ? (gravelLight > .12 ? (n < .39 ? 'o' : ':') :
      n < .20 ? '.' : n < .35 ? ',' : n < .51 && ripples > .34 ? '-' : ' ') :
      patch > .51 ? (n < .26 ? ',' : n < .49 ? ':' : n < .64 ? "'" : ' ') : (n < .35 ? '.' : ' ');
    const r = mix(.054 + (.352 + .052 * daylight) * glade * glade + .095 * scattered, .135 + .694 * sandLight, sand);
    const g = mix(.086 + (.376 + .056 * daylight) * glade + .090 * scattered, .141 + .615 * sandLight, sand);
    const b = mix(.056 + .118 * glade + .036 * scattered, .137 + .453 * sandLight, sand);
    const k = j * W + i;
    hitZ[k] = z;
    paint(k, waterDepth(z), 3, char, mix(r, .244, distant), mix(g, .383, distant), mix(b, .370, distant));
  }

  // March the projected floor back from the front glass. A closer ridge
  // occludes the soil behind it. Interpolate the crossing between samples
  // so characters on a slope can use the correct sand grain and depth.
  const layers = max(160, 2 * H);
  for (let i = 0; i < W; i++) {
    const x = (i + .5) / W;
    let j = H - 1, lastY = 1.45, lastT = 1.12;
    for (let n = 0; n <= layers && j >= 0; n++) {
      const t = 1.12 * (1 - n / layers), z = atDepth(t);
      const y = screenY(grade(x, t), z);
      while (j >= 0 && (j + .5) / H >= y) {
        const sy = (j + .5) / H;
        const soil = mix(t, lastT, clamp((sy - y) / max(.0001, lastY - y)));
        groundInk(i, j, x, atDepth(soil), soil);
        j--;
      }
      lastY = y;
      lastT = t;
    }
  }

  function rockInk(r, i, j, X, Y, Z) {
    const x = X - r.cx, z = Z - r.cz, v = (Y - r.cy) / r.ry;
    const u = (r.cosA * x + r.sinA * z) / r.rx - r.lean * v;
    const w = (r.cosA * z - r.sinA * x) / r.rz - r.retreat * v;
    const s = r.seed, k = j * W + i;
    const d = max(.0013, .0085 * r.size);
    const nx = rockField(r, X + d, Y, Z) - rockField(r, X - d, Y, Z);
    const ny = rockField(r, X, Y + d, Z) - rockField(r, X, Y - d, Z);
    const nz = rockField(r, X, Y, Z + d) - rockField(r, X, Y, Z - d);
    const norm = max(.000001, sqrt(nx * nx + ny * ny + nz * nz));
    const up = ny / norm;
    const top = clamp((nx * light[0] + ny * light[1] + nz * light[2]) / norm);
    const split = rockLight(r, X, Y, Z);
    const diffuse = .14 + .79 * top * split + .145 * max(0, -nz / norm);
    const coarse = mineral(2.14 * u + s, 2.55 * v, 2.4 * w - .07 * s);
    const layer = bedding(r, u, v, w, coarse);
    const fragment = mineral(u * 10 + s, v * 8, w * 9 - 7.3);
    const chip = mineral(20 * u + 3.2 * v, 23 * v + 19, 21 * w - s);
    const fleck = grain(i, j);
    const vein = .73 * layer + .33 * w - .26 * v + .058 * sin(7 * v + 5 * w) + .057 * (fragment - .5);
    const primary = abs(vein + .15 + .10 * sin(s));
    const thin = abs(vein - .31 - .16 * sin(3.8 * w + 2.5 * v));
    const edge = abs(.58 * u + .58 * v + .92 * w + .068 * sin(8.6 * u + 7 * w) + .064 * (fragment - .5));
    const calcite = ease(.054, .013, primary) * ease(.18, .62, coarse + .20 * fragment) +
      .81 * ease(.034, .009, thin) * ease(.18, .67, fragment + .30 * coarse) +
      .75 * ease(.029, .006, edge) * ease(.15, .53, coarse);
    const branch = .69 * ease(.025, .006, abs(.77 * vein - .49 * w + .152)) *
      ease(.12, .74, fragment) * ease(.52, .02, primary);
    const faultVein = abs(.57 * u + .36 * v - .58 * w - .16 + .065 * sin(7.6 * w + 7 * v) +
      .040 * (chip - .5));
    const fissure = 1.07 * ease(.042, .006, faultVein) * ease(.21, .58, coarse + .13 * fragment) *
      ease(.83, .14, abs(v - .16));
    const seam = max(calcite, branch, fissure) * (r.dressing ? 1 : .31);
    const below = Y - grade(screenX(X, Z), near(Z));
    const foot = ease(.28, -.02, below);
    const mossNoise = .69 * mineral(12.0 * X, 13.2 * Y + 3.3, 14.8 * Z) + .31 * coarse;
    const moss = r.dressing ? ease(.46, .80, mossNoise + .20 * foot + .17 * up - .046 * v) *
      (.15 + .85 * max(foot, ease(.15, .83, up))) : 0;
    const wet = .019 + .725 * diffuse * (.51 + .32 * coarse + .22 * fragment + .19 * chip) +
      .052 * (fleck - .5) - .086 * foot;
    const pearl = (seam * (.12 + .35 * diffuse) +
      (.16 + .18 * top * split) * ease(.37, .79, seam)) * (1 - .73 * moss);
    const algae = moss * (.33 + .67 * diffuse) * (.55 + .45 * chip);
    const upLight = ease(.02, .69, up) * top * split;
    const haze = .69 * ease(.74, .01, near(Z));
    const r0 = mix(wet * (.86 + .29 * upLight) + pearl, .133 + .42 * diffuse, algae);
    const g0 = mix(.021 + wet * (.99 + .07 * upLight) + .95 * pearl, .211 + .53 * diffuse, algae);
    const b0 = mix(.047 + wet * (1.14 - .23 * upLight) + .85 * pearl, .056 + .14 * diffuse, algae);
    const mineralMark = fissure > .53 ? "\\" : seam > .67 ? '/' : '-';
    const mark = seam > .49 && fleck < .76 ? mineralMark :
      moss > .49 && fleck < .49 ? (fleck > .30 ? ':' : "'") :
      fleck < .16 ? '.' : fleck < .30 ? ',' : fleck < .41 ? ':' :
      fleck < .55 && up > .48 ? '-' : fleck < .62 && fragment > .58 ? '/' : ' ';
    paint(k, waterDepth(Z), 1, mark, mix(r0, .251, haze), mix(g0, .362, haze), mix(b0, .384, haze));
  }

  function drawStone(r) {
    // Its box restricts both the grid rectangle and the interval marched
    // along each ray. Each rock competes with the bed and the earlier stones.
    const z0 = r.cz - r.dz, z1 = r.cz + r.dz;
    const lowX = min(screenX(r.cx - r.dx, z0), screenX(r.cx - r.dx, z1));
    const highX = max(screenX(r.cx + r.dx, z0), screenX(r.cx + r.dx, z1));
    const lowY = min(screenY(r.y1, z0), screenY(r.y1, z1));
    const highY = max(screenY(r.y0, z0), screenY(r.y0, z1));
    const firstX = max(0, ceil(lowX * W - .5)), lastX = min(W, ceil(highX * W - .5));
    const firstY = max(0, ceil(lowY * H - .5)), lastY = min(H, ceil(highY * H - .5));
    const v0 = (eye - r.cy) / r.ry;
    const u0 = (-r.cosA * r.cx - r.sinA * r.cz) / r.rx - r.lean * v0;
    const w0 = (-r.cosA * r.cz + r.sinA * r.cx) / r.rz - r.retreat * v0;
    const entryPlanes = r.faces.map(p => {
      // The maximum inward displacement is .248. Allow the independent
      // offsets to the three coordinates as well before rejecting a ray.
      const start = p[0] * u0 + p[1] * v0 + p[2] * w0 - p[3] - .249 -
        .103 * abs(p[0]) - .054 * abs(p[1]) - .062 * abs(p[2]);
      return [p[0], p[1], p[2], start];
    });
    for (let j = firstY; j < lastY; j++) {
      const dy = (horizon - (j + .5) / H) / vertical;
      for (let i = firstX; i < lastX; i++) {
        const dx = ((i + .5) / W - .5) / focal;
        const k = j * W + i;
        let z = z0, end = min(z1, hitZ[k]);
        if (abs(dx) > .00001) {
          const a = (r.cx - r.dx) / dx, b = (r.cx + r.dx) / dx;
          z = max(z, min(a, b));
          end = min(end, max(a, b));
        }
        if (abs(dy) > .00001) {
          const a = (r.y0 - eye) / dy, b = (r.y1 - eye) / dy;
          z = max(z, min(a, b));
          end = min(end, max(a, b));
        }
        const dv = dy / r.ry;
        const du = (r.cosA * dx + r.sinA) / r.rx - r.lean * dv;
        const dw = (r.cosA - r.sinA * dx) / r.rz - r.retreat * dv;
        for (const p of entryPlanes) {
          const slope = p[0] * du + p[1] * dv + p[2] * dw;
          if (slope < -.000001) z = max(z, -p[3] / slope);
          else if (slope > .000001) end = min(end, -p[3] / slope);
          else if (p[3] > 0) end = -1;
          if (z > end) break;
        }
        let outside = z;
        while (z <= end) {
          const field = rockLocalField(r, u0 + du * z, v0 + dv * z, w0 + dw * z);
          if (field <= 0) {
            let a = outside, b = z;
            for (let step = 0; step < 5; step++) {
              const m = (a + b) / 2;
              if (rockLocalField(r, u0 + du * m, v0 + dv * m, w0 + dw * m) > 0) a = m;
              else b = m;
            }
            hitZ[k] = b;
            rockInk(r, i, j, dx * b, eye + dy * b, b);
            break;
          }
          outside = z;
          z += max(.011 * r.size, min(.32 * r.size, .58 * r.size * field));
        }
      }
    }
  }

  rocks.sort((a, b) => a.cz - b.cz);
  for (const r of rocks) drawStone(r);

  const plants = { roots: [], strokes: [] };
  function blades(x, y, z, size, seed, tone, onStone = false) {
    if (x < 0 || x >= 1 || y < 0 || y >= 1) return;
    const root = plants.roots.push([x, y, size, .128 + .083 * grain(seed, 34)]) - 1;
    const depth = waterDepth(z) + .019;
    const rootInk = [.048, .123, .075];
    const haze = .43 * ease(.54, .04, near(z));
    const tipInk = [mix(.300 + .231 * tone, .344, haze), mix(.479 + .257 * tone, .557, haze),
      mix(.170 + .075 * tone, .376, haze)];
    const shoots = (onStone ? 2 : 3) + floor(3 * grain(seed, 91));
    for (let leaf = 0; leaf < shoots; leaf++) {
      const length = size * (.40 + .71 * grain(leaf, seed));
      const splay = 2 * leaf / (shoots - 1) - 1;
      const foot = x + size * .18 * splay;
      const lean = size * (.31 * splay + .69 * (grain(seed, leaf) - .46));
      const bend = -lean * (.18 + .18 * grain(seed, leaf + 15));
      const width = size * (.035 + .050 * grain(leaf + 28, seed));
      plants.strokes.push([foot, y, lean, -length, width, bend, 0,
        depth + .0003 * leaf, root, ...rootInk, ...tipInk, tone + .069 * grain(seed, leaf + 89), 5]);
    }
  }

  for (let n = 0; n < 1250; n++) {
    const x = grain(n, 53), t = grain(n, 71);
    const edge = abs(channel(x, t));
    const patch = mottling(19 * x + 92, 15 * t) + .17 * sin(11 * x - 31 * t);
    if (edge < .97 || patch < .45) continue;
    const glade = hill(x, t, .28, .72, .21, .154, -.40) + hill(x, t, .69, .82, .17, .174, .40) +
      .60 * hill(x, t, .366, .30, .097, .114, -.39);
    const tuft = grain(n, 82);
    const size = (.007 + .027 * t + .041 * glade) * (.32 + .67 * tuft);
    const z = atDepth(t), X = worldX(x, z), Y = grade(x, t);
    if (banks.some(r => abs(X - r.cx) < r.dx && abs(z - r.cz) < r.dz && rockField(r, X, Y, z) < .065)) {
      continue;
    }
    const shade = .60 * contact(X, z) + .40 * (1 - bedLight(x, t));
    blades(x, screenY(Y, z), z, size, n, (.24 + .41 * patch + .14 * glade) * (1 - .65 * shade));
  }

  const farGlades = [[.076, .064, .081, .091], [.182, .055, .063, .065],
    [.321, .098, .08, .058], [.551, .084, .056, .062], [.915, .127, .095, .115]];
  for (let n = 0; n < 255; n++) {
    const [cx, ct, wx, wt] = farGlades[n % farGlades.length];
    const x = cx + wx * (2 * grain(n, 625) - 1), t = ct + wt * (2 * grain(n, 632) - 1);
    if (t < 0 || abs(channel(x, t)) < .87) continue;
    const z = atDepth(t), X = worldX(x, z), Y = grade(x, t);
    if (banks.some(r => abs(X - r.cx) < r.dx && abs(z - r.cz) < r.dz && rockField(r, X, Y, z) < .06)) {
      continue;
    }
    const patch = mottling(34 * x, 41 * t + 2);
    const size = .005 + .025 * patch * grain(n, 814);
    blades(x, screenY(Y, z), z, size, 1800 + n, .47 + .27 * patch);
  }

  // Sparse growth rooted directly on the ledges. Find the rock's upper
  // surface in world space so the grass bends in front of the same crevice
  // that holds it, at every density.
  const grown = new Set([17, 32, 20, 35, 58, 66, 94, 27, 71]);
  for (const r of banks) {
    if (!grown.has(r.seed)) continue;
    for (let n = 0; n < 33; n++) {
      const X = r.cx + r.dx * (.90 * grain(n, r.seed) - .47);
      const Z = r.cz + r.dz * (1.35 * grain(r.seed, n) - .83);
      const x = screenX(X, Z), t = near(Z);
      const ground = grade(x, t);
      const step = r.ry * .042;
      for (let y = r.y1; y > ground + step; y -= step) {
        if (rockField(r, X, y, Z) >= 0) continue;
        const Y = y + step * .56;
        const side = .025 * r.size;
        const up = rockField(r, X, Y + side, Z) - rockField(r, X, Y - side, Z);
        const patch = mineral(12 * X, 13.2 * Y + 3.3, 14.8 * Z);
        if (up > .018 && patch > .46) {
          const size = (.007 + .012 * clamp(t)) * (.47 + .51 * grain(n, r.seed + 79));
          const tone = .30 + .39 * rockLight(r, X, Y, Z);
          blades(x, screenY(Y, Z), Z, size, 2200 + r.seed * 33 + n, tone, true);
        }
        break;
      }
    }
  }

  return { base, depth, key, tag, plants };
}
