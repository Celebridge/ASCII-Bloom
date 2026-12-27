function creekTerrain(W, H) {
  const base = new Float32Array(3 * W * H);
  const depth = new Float32Array(W * H).fill(-4);
  const key = new Uint8Array(W * H);
  const tag = new Uint8Array(W * H);

  const { abs, atan2, cos, exp, floor, hypot, max, min, sin, sqrt } = Math;
  const mix = (a, b, u) => a + (b - a) * u;
  const clamp = v => max(0, min(1, v));
  const fade = (a, b, v) => {
    const u = clamp((v - a) / (b - a));
    return u * u * (3 - 2 * u);
  };
  const bell = v => exp(-v * v);
  const ink = c => c.charCodeAt(0) - 32;

  function grain(i, j, seed = 0) {
    let n = Math.imul(i + seed, 0x45d9f3b) ^ Math.imul(j - seed, 0x27d4eb2d);
    n = Math.imul(n ^ (n >>> 15), 0x2c1b3c6d);
    return ((n ^ (n >>> 12)) >>> 0) / 4294967296;
  }

  function noise(x, y, seed) {
    const i = floor(x), j = floor(y);
    const u = fade(0, 1, x - i), v = fade(0, 1, y - j);
    return mix(mix(grain(i, j, seed), grain(i + 1, j, seed), u),
      mix(grain(i, j + 1, seed), grain(i + 1, j + 1, seed), u), v);
  }

  function paint(k, r, g, b, mark, z, material) {
    base[3 * k] = r;
    base[3 * k + 1] = g;
    base[3 * k + 2] = b;
    depth[k] = z;
    key[k] = ink(mark);
    tag[k] = material;
  }

  const bedRim = x => 0.679 - 0.154 * bell((x - 0.63) / 0.2) +
    0.018 * sin(15 * x + 0.8) + 0.012 * sin(31 * x + 1.2);

  // Low sightline looking upstream through an S-bend in the pale sand.
  // Only the shallows carry sharp texture. Deep water keeps the shoal readable.
  for (let j = 0; j < H; j++) {
    const y = (j + 0.5) / H;
    const front = fade(0.54, 1.0, y);
    const channel = 0.62 - 0.28 * front + 0.079 * sin(front * 4.8);
    const reach = mix(0.039, 0.226, front);
    for (let i = 0; i < W; i++) {
      const x = (i + 0.5) / W, k = j * W + i;
      const seed = grain(i, j, 61);
      const sheet = x - 0.59 + 0.33 * y;
      const window = bell(sheet / 0.42);
      const ray = bell((sheet - 0.014) / (0.17 + 0.11 * y)) * bell((y - 0.13) / 0.76);
      const surface = bell(y / 0.124) * bell((x - 0.53) / 0.34);
      const glade = window * bell((y - 0.39) / 0.57);
      const shafts = fade(0.78, 0.0, y) * (
        0.36 * bell((sheet + 0.13) / (0.028 + y * 0.025)) +
        0.34 * bell((sheet - 0.04) / (0.065 + y * 0.017)) +
        0.30 * bell((sheet - 0.18) / (0.037 + y * 0.030)));
      const light = 0.30 * surface + 0.48 * ray + 0.39 * glade + 0.37 * shafts;
      const skirt = bell((x - 0.53 + 0.06 * y) / 0.61) * bell((y - 0.45) / 0.61);
      const water = [0.026 + 0.148 * light + 0.023 * skirt, 0.050 + 0.271 * light + 0.039 * skirt,
        0.060 + 0.271 * light + 0.044 * skirt];
      const rim = bedRim(x);
      const visible = fade(rim - 0.036, rim + 0.14 - 0.051 * front, y);
      if (visible === 0) {
        paint(k, ...water, seed < 0.027 * shafts + 0.009 * glade ? '.' : ' ', -4, 0);
        continue;
      }
      const twist = x - channel + 0.027 * (noise(x * 19, y * 13, 33) - 0.5);
      const silt = bell(twist / reach);
      const eddy = y - 0.054 * x + 0.071 * sin(4.5 * x + 0.3);
      const ripple = sin(165 * eddy / (0.68 + front) + 3.2 * noise(x * 13, y * 15, 24));
      const ridge = fade(0.47, 0.97, ripple) * (0.15 + 0.85 * noise(x * 24, y * 22, 85));
      const scale = mix(1.9, 0.63, front);
      const gravel = noise(140 * x * scale, 157 * y * scale, 14);
      const drift = noise(32 * x + 19 * y, 62 * eddy, 90);
      const lode = 0.52 * drift + 0.32 * gravel + 0.16 * noise(61 * x, 71 * y, 3);
      const mineral = fade(0.33, 0.72, lode);
      const sunlit = 0.59 * silt + 0.32 * bell((x - 0.42 - 0.14 * (1 - front)) / 0.28);
      const sand = 0.73 + 0.25 * mineral + 0.16 * ridge + 0.63 * sunlit + 0.09 * front;
      const grit = (seed - 0.5) * mix(0.012, 0.044, front);
      const ash = 0.25 + 0.28 * mineral + 0.19 * sunlit;
      const packed = seed < ash;
      const grainSize = mineral + 0.50 * gravel;
      let mark = ' ';
      if (visible >= 0.19 && packed) {
        if (ridge > 0.51 && seed > 0.12) mark = '_';
        else if (grainSize > 0.80 && front > 0.47) mark = seed < 0.15 ? ':' : ',';
        else mark = seed > 0.09 ? '.' : "'";
      }
      const ground = mix(-0.89, 0.42, front);
      paint(k,
        mix(water[0], (0.127 + 0.110 * front) * sand + 0.080 * sunlit + grit, visible),
        mix(water[1], (0.151 + 0.077 * front) * sand + 0.057 * sunlit + grit, visible),
        mix(water[2], (0.159 + 0.031 * front) * sand + 0.030 * sunlit + 0.75 * grit, visible),
        mark, mix(-4, ground, fade(0.16, 0.57, visible)), visible > 0.37 ? 3 : 0);
    }
  }

  // Mineral, water-shadow, and the pale outer surface of each stone.
  const slate = [[0.035, 0.063, 0.072], [0.146, 0.204, 0.217], [0.338, 0.405, 0.405]];
  const quartzite = [[0.068, 0.087, 0.082], [0.260, 0.288, 0.251], [0.523, 0.542, 0.452]];
  const sandstone = [[0.076, 0.074, 0.066], [0.247, 0.228, 0.174], [0.504, 0.461, 0.347]];
  const basalt = [[0.032, 0.048, 0.046], [0.108, 0.173, 0.153], [0.235, 0.325, 0.270]];
  const mica = [[0.054, 0.069, 0.087], [0.212, 0.248, 0.274], [0.443, 0.478, 0.471]];
  const granite = [[0.069, 0.084, 0.086], [0.236, 0.269, 0.270], [0.481, 0.541, 0.523]];
  const moss = [0.260, 0.327, 0.155];

  function contact(x, y, rx, ry, weight) {
    for (let j = max(0, floor((y - 2 * ry) * H)); j < min(H, (y + 2 * ry) * H); j++) {
      const v = ((j + 0.5) / H - y) / ry;
      for (let i = max(0, floor((x - 1.6 * rx) * W)); i < min(W, (x + 1.6 * rx) * W); i++) {
        const k = j * W + i;
        if (!tag[k] || tag[k] === 2) continue;
        const u = ((i + 0.5) / W - x) / rx;
        const d = u * u + v * v;
        if (d > 2.8) continue;
        const shadow = 1 - weight * exp(-d * 1.8) * fade(2.8, 1.48, d);
        base[3 * k] *= shadow;
        base[3 * k + 1] *= 0.17 + 0.83 * shadow;
        base[3 * k + 2] *= 0.25 + 0.75 * shadow;
      }
    }
  }

  function stone(x, y, rx, ry, tilt, palette, z, seed, growth = 0, buried = 0) {
    const phase = 6.28 * grain(seed, 4);
    const skew = 0.46 * (grain(seed, 9) - 0.5);
    const angle = 0.51 * (grain(seed, 23) - 0.5);
    const lean = 0.28 + 0.48 * grain(seed, 25);
    const distant = fade(0.05, -0.91, z);
    const reach = ry + abs(tilt);
    const [shade, body, crest] = palette;
    contact(x + 0.15 * rx, y + mix(0.78, 0.40, buried) * ry + tilt * 0.15,
      rx * 1.04, ry * mix(0.76, 1.06, buried), 0.56 - 0.31 * distant);
    for (let j = max(0, floor(H * (y - 1.35 * reach))); j < min(H, H * (y + 1.35 * reach)); j++) {
      const py = (j + 0.5) / H;
      for (let i = max(0, floor(W * (x - 1.51 * rx))); i < min(W, W * (x + 1.51 * rx)); i++) {
        const k = j * W + i;
        if (tag[k] !== 3 && depth[k] > z) continue;
        const px = (i + 0.5) / W;
        const dx = (px - x) / rx;
        const v = (py - y - tilt * dx) / ry;
        const u = dx - skew * v;
        if (abs(u) > 1.40 || abs(v) > 1.35) continue;
        const a = atan2(v, u);
        const edge = 1 + 0.12 * sin(3 * a + phase) + 0.073 * sin(5 * a - phase) +
          0.036 * cos(8 * a + 2 * phase) + 0.027 * sin(13 * a + phase);
        const radial = hypot(u, v) / edge;
        const buriedEdge = mix(1.07, 0.32, buried) + 0.086 * sin(u * 8 + phase);
        if (radial >= 1 || v > buriedEdge) continue;

        const broad = noise(u * 2.7 - 0.43 * v, v * 2.4, seed);
        const chip = noise(u * 12.6, v * 11.2, seed + 76);
        const coarse = noise(u * 5.1, v * 5.4 + 1.1 * broad, seed - 22);
        const pores = noise(px * 225, py * 244, seed);
        const weather = noise(61 * px + 11 * py, 72 * py - 8 * px, seed + 31);
        const s = grain(i, j, seed);
        const ridge = -0.15 + angle * u + 0.148 * sin(3.35 * u + phase) + 0.16 * (broad - 0.51);
        const dome = sqrt(1 - radial * radial);
        const frontFace = fade(-0.10, 0.23, v - ridge);
        const facet = fade(-0.21, 0.50, -lean * u - 0.24 * v + broad * 0.34) * dome;
        const crown = fade(0.30, -0.53, v - ridge + 0.28 * u + 0.19 * coarse) * (0.39 + 0.61 * facet);
        const plinth = fade(0.26, 0.84, v + 0.35 * u) * frontFace;
        const rough = (coarse - 0.5) * 0.31 + (chip - 0.5) * 0.19 + (pores - 0.5) * 0.15 +
          (weather - 0.5) * 0.19;
        const lamina = v + angle * u + 0.038 * sin(u * 8 + phase) + 0.12 * (coarse - 0.5);
        const fleck = fade(0.33, 0.86, coarse * 0.68 + s * 0.32);
        const fault = lamina + 0.13 * sin(5 * u - 0.5 * phase) + 0.036 * noise(u * 28.1, v * 19, seed);
        const exposed = fade(0.21, 0.63, weather + 0.36 * broad) * fade(0.99, 0.63, radial);
        const crack = fade(0.069, 0.015, abs(fault + 0.13 + 0.18 * sin(3.6 * u + phase))) * exposed;
        const quartz = fade(0.93, 0.999, cos(28 * fault + phase) - 0.05 * chip) * exposed *
          fade(0.19, 0.87, broad + 0.26 * chip);
        const gloss = fade(0.23, 0.71, facet + 0.7 * crown) * (0.44 + 0.58 * (1 - frontFace));
        const high = clamp(gloss + rough + quartz * 0.61);
        const brown = fade(0.88, 0.07, v) * fade(0.23, 0.73, broad) * fade(0.24, 0.65, chip);
        const biofilm = growth * clamp(brown * 2.8);
        const shadeRim = fade(0.74, 0.98, radial) * fade(-0.38, 0.57, v + 0.38 * u);
        const embedded = fade(buriedEdge - 0.24, buriedEdge, v) * buried;
        const darkness = clamp(0.73 * plinth + 0.42 * shadeRim + 0.65 * crack + 0.16 * frontFace + 0.15 * embedded);
        const speck = 0.028 * (s - 0.5) + 0.027 * (pores - 0.5);
        let mark = s < 0.53 + 0.12 * darkness ? ' ' : s < 0.87 ? '.' : ',';
        if (fleck > 0.39 && s > 0.21 && darkness < 0.76) mark = s > 0.74 ? ':' : '.';
        if (quartz > 0.29 && s > 0.32) mark = s > 0.52 ? '/' : '_';
        if (crack > 0.49) mark = angle > 0.035 ? '/' : '_';
        if (biofilm > 0.27 && s > 0.31) mark = s > 0.68 ? ':' : s > 0.42 ? ',' : "'";
        const rgb = [0, 1, 2].map(c => {
          const color = mix(mix(body[c], crest[c], high), shade[c], darkness);
          const wet = mix(color + speck, moss[c] * (0.58 + 0.56 * crown + 0.29 * fleck), biofilm * 0.77);
          const haze = c === 0 ? 0.087 : c === 1 ? 0.177 : 0.185;
          return mix(wet, haze, distant * 0.73);
        });
        paint(k, ...rgb, mark, z + 0.052 * dome, biofilm > 0.29 ? 4 : 1);
      }
    }
  }

  const minerals = [slate, sandstone, basalt, quartzite, mica];
  function gravel(left, right, back, front, count, seed) {
    const grains = [];
    for (let n = 0; n < count; n++) {
      const y = mix(back, front, grain(seed, n, 13));
      const x = mix(left, right, grain(seed, n, 35));
      if (x < 0 || x > 1 || y < bedRim(x)) continue;
      const pool = noise(12 * x, 15 * y, seed);
      if (pool < 0.30) continue;
      grains.push([x, y, n]);
    }
    grains.sort((a, b) => a[1] - b[1]);
    for (const [x, y, n] of grains) {
      const near = fade(0.58, 1.01, y);
      const width = mix(0.002, 0.017, near) * mix(0.22, 1.31, grain(seed, n, 71) ** 1.46);
      const height = width * mix(0.56, 1.28, grain(seed, n, 9));
      const tilt = width * mix(-0.39, 0.31, grain(seed, n, 7));
      const material = minerals[floor(grain(seed, n, 53) * minerals.length)];
      stone(x, y, width, height, tilt, material, mix(-0.81, 0.48, near), seed + n, 0,
        mix(0.35, 0.96, grain(seed, n, 11)));
    }
  }

  // Small overlapping shapes turn into a single cool shelf in the distance.
  stone(0.310, 0.682, 0.168, 0.074, 0.018, slate, -0.85, 64);
  stone(0.460, 0.673, 0.097, 0.061, -0.019, basalt, -0.78, 56);
  stone(0.697, 0.599, 0.137, 0.069, -0.030, mica, -0.84, 36);
  stone(0.555, 0.601, 0.067, 0.039, 0.006, slate, -0.77, 49);
  stone(0.043, 0.654, 0.139, 0.112, 0.028, basalt, -0.73, 23);
  stone(0.197, 0.671, 0.078, 0.063, 0.019, mica, -0.69, 41);
  stone(0.808, 0.609, 0.135, 0.096, -0.048, slate, -0.72, 83);
  stone(0.949, 0.608, 0.190, 0.144, -0.070, basalt, -0.73, 94);
  stone(0.733, 0.659, 0.104, 0.050, -0.026, basalt, -0.55, 84);
  stone(0.606, 0.664, 0.057, 0.032, -0.006, granite, -0.69, 720, 0, 0.27);
  stone(0.295, 0.707, 0.068, 0.048, 0.013, mica, -0.65, 449, 0.18, 0.29);
  stone(0.896, 0.565, 0.078, 0.081, -0.031, granite, -0.61, 316, 0.25, 0.38);
  gravel(0.01, 0.96, 0.601, 0.76, 148, 501);

  // Low, weathered banks on either side of the run. The smaller middle
  // cobbles lead into the shadow under the larger stones.
  stone(0.037, 0.754, 0.146, 0.105, 0.028, slate, -0.29, 7, 0.43);
  stone(0.161, 0.736, 0.111, 0.087, -0.015, basalt, -0.31, 22, 0.65);
  stone(0.198, 0.790, 0.128, 0.088, 0.014, mica, -0.11, 124, 0.28);
  stone(0.328, 0.793, 0.069, 0.043, -0.019, quartzite, -0.07, 33, 0.26, 0.19);
  stone(0.789, 0.717, 0.121, 0.097, -0.034, slate, -0.22, 53, 0.59);
  stone(0.959, 0.718, 0.145, 0.145, -0.055, mica, -0.17, 113, 0.53);
  stone(0.659, 0.754, 0.057, 0.035, -0.014, sandstone, -0.19, 42, 0, 0.24);
  stone(0.747, 0.805, 0.105, 0.071, -0.032, basalt, 0.02, 118, 0.45);
  stone(0.978, 0.808, 0.149, 0.087, -0.021, quartzite, 0.075, 201, 0.27);
  stone(0.411, 0.807, 0.038, 0.022, -0.009, slate, -0.069, 97, 0, 0.47);
  gravel(0.05, 0.98, 0.729, 0.94, 116, 740);

  function branch(points, shade, sun, z, material, seed) {
    for (let n = 1; n < points.length; n++) {
      const [ax, ay, ar] = points[n - 1];
      const [bx, by, br] = points[n];
      const dx = (bx - ax) * 16 / 9, dy = by - ay;
      const length = dx * dx + dy * dy;
      const span = max(ar, br);
      const stroke = abs(dy) > 1.63 * abs(dx) ? '|' : dx * dy < 0 ? '/' : '\\';
      for (let j = max(0, floor(H * (min(ay, by) - span))); j < min(H, H * (max(ay, by) + span)); j++) {
        for (let i = max(0, floor(W * (min(ax, bx) - span))); i < min(W, W * (max(ax, bx) + span)); i++) {
          const k = j * W + i;
          if (tag[k] !== 3 && depth[k] > z) continue;
          const ux = ((i + 0.5) / W - ax) * 16 / 9, uy = (j + 0.5) / H - ay;
          const t = clamp((ux * dx + uy * dy) / length);
          const pointX = ux - t * dx, pointY = uy - t * dy;
          const radius = mix(ar, br, t);
          const across = hypot(pointX, pointY) / radius;
          if (across > 1) continue;
          const rim = (dx * pointY - dy * pointX) / (sqrt(length) * radius);
          const grainLine = material === 2 ? 0 : 0.17 * sin(16 * rim + 6 * t + 2 * sin(t * 4));
          const seedling = grain(i, j, seed);
          const light = clamp(0.70 * sqrt(1 - across * across) + 0.24 * rim + grainLine +
            0.17 * (seedling - 0.5));
          const mark = material === 2 || grainLine > 0.03 || seedling > 0.80 ? stroke : seedling > 0.40 ? '.' : ' ';
          paint(k, mix(shade[0], sun[0], light), mix(shade[1], sun[1], light),
            mix(shade[2], sun[2], light), mark, z, material);
        }
      }
    }
  }

  const root = [0.076, 0.072, 0.056], bark = [0.290, 0.263, 0.171];
  function wood(points, seed) {
    const path = [points[0]];
    for (let n = 1; n < points.length; n++) {
      const a = points[max(0, n - 2)], b = points[n - 1];
      const c = points[n], d = points[min(points.length - 1, n + 1)];
      for (let step = 1; step <= 4; step++) {
        const u = step / 4;
        path.push(b.map((v, i) => i === 2 ? mix(v, c[i], u) :
          0.5 * (2 * v + (c[i] - a[i]) * u + (2 * a[i] - 5 * v + 4 * c[i] - d[i]) * u * u +
            (3 * v - a[i] - 3 * c[i] + d[i]) * u * u * u)));
      }
    }
    branch(path, root, bark, 0.21, 1, seed);
  }
  // Snag wedged between the low left stones, with fine tips following the water.
  wood([[-0.026, 0.919, 0.043], [0.062, 0.836, 0.028], [0.120, 0.757, 0.019],
    [0.173, 0.724, 0.010], [0.230, 0.703, 0.0073], [0.282, 0.678, 0.005],
    [0.315, 0.644, 0.0022], [0.363, 0.630, 0.0009]], 87);
  wood([[0.097, 0.785, 0.019], [0.129, 0.709, 0.011], [0.145, 0.668, 0.0048],
    [0.183, 0.628, 0.0021], [0.215, 0.616, 0.0008]], 19);
  wood([[0.176, 0.728, 0.009], [0.237, 0.730, 0.008], [0.282, 0.748, 0.0043],
    [0.337, 0.753, 0.0025], [0.379, 0.746, 0.0012]], 32);
  wood([[0.278, 0.680, 0.0048], [0.307, 0.682, 0.0036], [0.342, 0.670, 0.0025],
    [0.371, 0.650, 0.001]], 57);

  // Thick stones cut by the edge of the frame establish the viewer's position.
  stone(-0.036, 0.958, 0.153, 0.162, 0.047, basalt, 0.29, 217, 0.47);
  stone(0.117, 0.963, 0.172, 0.152, -0.017, quartzite, 0.33, 179, 0.47);
  stone(0.302, 0.904, 0.073, 0.053, -0.016, mica, 0.21, 66, 0.22, 0.41);
  stone(0.244, 1.014, 0.130, 0.090, -0.033, slate, 0.49, 102, 0.39);
  stone(0.799, 0.905, 0.153, 0.136, -0.038, granite, 0.33, 77, 0.75);
  stone(0.977, 0.981, 0.177, 0.151, -0.031, basalt, 0.49, 34, 0.58);
  stone(0.612, 1.001, 0.108, 0.083, -0.013, sandstone, 0.52, 47, 0.28);
  stone(0.776, 1.039, 0.130, 0.114, -0.026, mica, 0.56, 20, 0.12);
  gravel(-0.014, 1.025, 0.888, 1.024, 86, 966);
  stone(0.446, 0.980, 0.037, 0.028, 0.009, basalt, 0.43, 121, 0, 0.65);
  stone(0.495, 0.945, 0.022, 0.016, -0.005, sandstone, 0.33, 91, 0, 0.77);
  stone(0.351, 0.986, 0.034, 0.025, -0.007, quartzite, 0.45, 18, 0, 0.54);
  stone(0.580, 0.891, 0.021, 0.015, 0.001, slate, 0.27, 92, 0, 0.76);
  stone(0.424, 0.922, 0.022, 0.021, -0.009, quartzite, 0.37, 247, 0, 0.68);
  stone(0.543, 0.867, 0.015, 0.011, -0.003, granite, 0.23, 333, 0, 0.64);
  stone(0.626, 0.759, 0.017, 0.009, -0.004, quartzite, -0.37, 191, 0, 0.49);

  function tuft(x, y, span, reach, z, seed) {
    const shade = [0.076, 0.133, 0.068];
    const greens = [[0.181, 0.283, 0.111], [0.237, 0.332, 0.144], [0.281, 0.356, 0.186]];
    for (let blade = 0; blade < 17; blade++) {
      const rootX = x + span * (grain(seed, blade, 71) - 0.5);
      const rootY = y + 0.27 * span * (grain(seed, blade, 15) - 0.5);
      const h = reach * mix(0.27, 1.15, grain(seed, blade, 86));
      const bend = h * mix(-0.34, 1.41, grain(seed, blade, 35));
      const thin = span * mix(0.041, 0.084, grain(seed, blade, 103));
      const path = Array.from({ length: 6 }, (_, n) => {
        const t = n / 5;
        return [rootX + bend * t ** 1.9, rootY - h * (t - 0.25 * t ** 3),
          thin * mix(1.0, 0.22, t)];
      });
      branch(path, shade, greens[blade % greens.length], z, 2, seed + blade);
    }
  }
  tuft(0.063, 0.751, 0.071, 0.117, 0.14, 36);
  tuft(0.104, 0.714, 0.035, 0.059, -0.08, 181);
  tuft(0.144, 0.770, 0.049, 0.076, 0.063, 285);
  tuft(0.221, 0.856, 0.047, 0.081, 0.40, 92);
  tuft(0.826, 0.718, 0.045, 0.061, 0.011, 366);
  tuft(0.939, 0.805, 0.072, 0.077, 0.37, 77);
  tuft(0.677, 0.875, 0.042, 0.048, 0.39, 128);

  // A thin, interrupted engraving on the water. Only these fixed ink cells
  // are eligible for a moving glint. The meanders hug the exposed cobbles.
  function streamline(x, y, span, slope, arch, lift, seed) {
    const phase = 6.28 * grain(seed, 3);
    for (let i = max(0, floor(x * W)); i < min(W, (x + span) * W); i++) {
      const u = ((i + 0.5) / W - x) / span;
      const end = fade(0, 0.16, u) * fade(1, 0.79, u);
      const gap = fade(-0.60, 0.53, sin(u * 22 + phase) + 0.39 * sin(u * 63 + 2 * phase));
      const crest = y + slope * u - arch * sin(u * 3.66) + 0.002 * sin(u * 13 + phase);
      const j = floor(crest * H);
      if (j < 0 || j >= H || end * gap < 0.065) continue;
      const k = j * W + i;
      if (tag[k] || grain(i, j, seed) < 0.15) continue;
      const inkWeight = lift * end * gap;
      base[3 * k] += 0.77 * inkWeight;
      base[3 * k + 1] += 0.96 * inkWeight;
      base[3 * k + 2] += inkWeight;
      key[k] = ink(gap > 0.89 ? '~' : '-');
    }
  }
  for (let n = 0; n < 88; n++) {
    const x = mix(-0.12, 1.02, grain(n, 67));
    const y = mix(0.004, 0.134, grain(n, 34) ** 1.97);
      const glare = bell((x - 0.52) / 0.31) * fade(0.145, 0.015, y);
    const span = mix(0.020, 0.24, grain(n, 104)) * (0.48 + 0.52 * glare);
    streamline(x, y, span, mix(-0.011, 0.010, grain(n, 55)), 0.0015,
      0.014 + 0.109 * glare * grain(n, 8), n + 42);
  }
  const seams = [
    [0.002, 0.538, 0.29, 0.037, 0.017, 0.018],
    [0.10, 0.54, 0.33, 0.024, 0.014, 0.033],
    [0.19, 0.571, 0.29, -0.003, 0.015, 0.028],
    [0.25, 0.555, 0.34, -0.020, 0.016, 0.042],
    [0.34, 0.535, 0.39, -0.039, 0.013, 0.031],
    [0.47, 0.537, 0.31, -0.046, 0.011, 0.030],
    [0.505, 0.523, 0.45, -0.094, 0.008, 0.046],
    [0.62, 0.515, 0.37, -0.057, 0.020, 0.028],
    [0.69, 0.495, 0.32, -0.048, 0.017, 0.043],
    [0.77, 0.485, 0.20, -0.037, 0.015, 0.024],
    [0.29, 0.429, 0.19, -0.015, 0.005, 0.016],
  ];
  seams.forEach((line, n) => streamline(...line, 814 + 13 * n));
  return { base, depth, key, tag };
}
