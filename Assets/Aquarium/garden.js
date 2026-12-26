function gardenTerrain(W, H) {
    const base = new Float32Array(W * H * 3);
    const depth = new Float32Array(W * H);
    const key = new Uint8Array(W * H);
    const tag = new Uint8Array(W * H);
    const A = 16 / 9;
    const pi = Math.PI;
    const clamp = (x, a = 0, b = 1) => Math.min(b, Math.max(a, x));
    const mix = (a, b, t) => a + (b - a) * t;
    const ease = (a, b, x) => {
        const t = clamp((x - a) / (b - a));
        return t * t * (3 - 2 * t);
    };
    let seed = 0x9dfc037b;
    function rand() {
        seed ^= seed << 13;
        seed ^= seed >>> 17;
        seed ^= seed << 5;
        return (seed >>> 0) / 4294967296;
    }
    function grain(x, y) {
        let h = Math.imul(x ^ 0x495d2109, 0x9e3779b1) ^ Math.imul(y + 31, 0x85ebca77);
        h = Math.imul(h ^ (h >>> 15), 0xc2b2ae3d);
        return ((h ^ (h >>> 16)) >>> 0) / 4294967296;
    }

    // A few ink colors, with the warmer inks reserved for lit leaves and sand.
    const oldWood = [[.044, .084, .071], [.31, .292, .178]];
    const woodInk = [[.048, .075, .062], [.363, .303, .185]];
    const bankInk = [[.025, .058, .052], [.135, .212, .147]];
    const rockInk = [[.039, .069, .065], [.255, .316, .223]];
    const mossInk = [[.048, .112, .071], [.515, .620, .243]];
    const mossShade = [[.032, .103, .071], [.221, .390, .151]];
    const hinterInk = [[.029, .120, .102], [.250, .382, .221]];
    const fernInk = [[.040, .129, .081], [.372, .594, .241]];
    const fernShade = [[.026, .083, .057], [.178, .367, .151]];
    const anubiasInk = [[.035, .108, .072], [.468, .675, .302]];
    const cryptoInk = [[.080, .122, .074], [.506, .583, .252]];
    const reedInk = [[.033, .116, .074], [.434, .517, .231]];
    const rotalaInk = [[.117, .075, .067], [.505, .250, .140]];
    const rotalaShade = [[.068, .084, .071], [.309, .206, .125]];
    const waterInk = [[.039, .113, .110], [.272, .435, .330]];
    const sandInk = [[.241, .258, .192], [.675, .642, .434]];

    function put(x, y, z, type, symbol, colors, tone, opacity = 1) {
        const i = y * W + x;
        if (tag[i] !== 3 && depth[i] > z + .0001) return;
        if (tag[i] === 3 && type === 1 && z < -.32) return;
        const j = 3 * i;
        const [lo, hi] = colors;
        tone = clamp(tone);
        base[j] = mix(base[j], mix(lo[0], hi[0], tone), opacity);
        base[j + 1] = mix(base[j + 1], mix(lo[1], hi[1], tone), opacity);
        base[j + 2] = mix(base[j + 2], mix(lo[2], hi[2], tone), opacity);
        depth[i] = z;
        tag[i] = type;
        key[i] = symbol.charCodeAt(0) - 32;
    }

    function mark(dx, dy) {
        if (Math.abs(dx) > 2.15 * Math.abs(dy)) return '-';
        if (Math.abs(dy) > 2.0 * Math.abs(dx)) return '|';
        return dx * dy > 0 ? '\\' : '/';
    }

    function sandRoute(v) {
        if (v < .75) return .546 + .078 * ease(.616, .75, v);
        return .624 - .119 * ease(.75, .929, v);
    }

    for (let y = 0; y < H; y++) {
        const v = (y + .5) / H;
        for (let x = 0; x < W; x++) {
            const u = (x + .5) / W;
            const i = y * W + x;
            const j = 3 * i;
            const n = grain(x, y);
            const shaft = 1 - ease(.05, .40, Math.abs(u - .56 + .12 * v));
            const halo = shaft * (1 - ease(.05, .92, v));
            const dusk = (1 - v) * (.13 + .12 * Math.sin(pi * u));
            const fall = .012 * (1 - ease(.0, .38, Math.abs(u - .64 - .13 * v)));
            const tide = .012 * Math.sin(12.0 * u + 29.0 * v) * shaft * (1 - ease(.01, .29, v));
            base[j] = .025 + halo * .163 + dusk * .08 + tide * .45;
            base[j + 1] = .044 + halo * .297 + dusk * .17 + fall + tide;
            base[j + 2] = .045 + halo * .249 + dusk * .20 + fall + tide * .86;
            key[i] = (n < .003 * shaft ? '-' : n < .016 * shaft ? '.' : ' ').charCodeAt(0) - 32;
            depth[i] = -4;

            const perspective = clamp((v - .615) / .385);
            const center = sandRoute(v);
            const span = .006 + .234 * perspective * perspective;
            const ripple = .004 * Math.sin(39 * v + u * 11) * perspective;
            const distance = Math.abs(u - center + ripple) / span;
            if (perspective && distance < 1.10) {
                const edge = 1 - ease(.63, 1.08, distance);
                const light = .32 + .57 * ease(.03, .76, perspective) - .14 * ease(.82, 1.0, perspective);
                const grainLine = Math.sin(v * (77 + 24 * perspective) + 10 * u + 1.9 * Math.sin(19 * u));
                const s = light * (.57 + .43 * edge) + (.033 * grainLine + .037 * (n - .5));
                const symbol = n < .018 ? ':' : n < .065 ? ',' : n < .135 ? '.' :
                    n < .22 && grainLine > .09 ? '-' : ' ';
                put(x, y, .42, 3, perspective < .07 ? ' ' : symbol, sandInk, s,
                    ease(.00, .081, perspective) * (.68 + .32 * edge));
            }
        }
    }

    // Reflections sit on the upper plane as short, broken horizontal marks.
    for (let k = 0; k < 48; k++) {
        const cx = .545 + (rand() - .5) * .68;
        const cy = mix(.010, .118, Math.pow(rand(), 1.7));
        const light = (1 - ease(.09, .35, Math.abs(cx - .54))) * (1 - 4.2 * cy);
        const radius = mix(.007, .062, rand()) * (1 - cy * 4);
        const from = Math.max(0, Math.floor((cx - radius) * W));
        const to = Math.min(W - 1, Math.ceil((cx + radius) * W));
        for (let x = from; x <= to; x++) {
            const u = (x + .5) / W;
            const d = (u - cx) / radius;
            const n = grain(x + 500, k * 4 + 7);
            const stroke = light * (1 - ease(.35, 1, Math.abs(d)));
            if (n > .79 || stroke < .05) continue;
            const y = Math.floor(H * (cy + .004 * Math.sin(3 * d + k)));
            put(x, y, -4, 0, n < .12 ? '~' : '-', waterInk, stroke, .44 + .26 * stroke);
        }
    }

    // The foliage layout has its own seed so changing the reflections does not move the plants.
    seed = 0x4463336f;

    // Elliptic silhouettes form the low banks underneath the separate planes of foliage.
    function mound(cx, cy, rx, ry, z, colors, light, kind = 1, sample = 0) {
        const x0 = Math.max(0, Math.floor((cx - rx * 1.14) * W));
        const x1 = Math.min(W - 1, Math.ceil((cx + rx * 1.14) * W));
        const y0 = Math.max(0, Math.floor((cy - ry * 1.14) * H));
        const y1 = Math.min(H - 1, Math.ceil((cy + ry * 1.14) * H));
        for (let y = y0; y <= y1; y++) {
            const v = ((y + .5) / H - cy) / ry;
            for (let x = x0; x <= x1; x++) {
                const u = ((x + .5) / W - cx) / rx;
                const r = u * u + v * v;
                if (r > 1.14) continue;
                const theta = Math.atan2(v, u);
                const contour = 1 + .12 * Math.sin(3 * theta + sample) + .08 * Math.sin(7 * theta - sample);
                if (r >= contour) continue;
                const n = grain(x + 31, y + 1);
                const face = -.69 * v + .23 * u + .13 * Math.sin(3.8 * u + sample);
                const rim = ease(.67, .97, r) * (1 - ease(-.55, .03, v));
                const plane = face > .38 ? .30 : face > -.17 ? .10 : -.14;
                const tone = light + plane + .12 * rim + .055 * (n - .5);
                const symbol = kind === 4
                    ? (n < .26 ? '.' : n < .40 ? ':' : n < .52 ? ',' : ' ')
                    : (rim > .28 && n < .69 ? '_' : n < .075 ? '.' : n < .13 && face > 0 ? '/' : ' ');
                put(x, y, z, kind, symbol, colors, tone);
            }
        }
    }

    function tip(x, y, length, angle) {
        return [x + Math.cos(angle) * length / A, y + Math.sin(angle) * length];
    }

    // A blade has a curved midrib, a lighter face, and spaced veins along its length.
    function leaf(x0, y0, x1, y1, width, bend, z, colors, light, style = 0) {
        const dx = (x1 - x0) * A, dy = y1 - y0;
        const len = Math.hypot(dx, dy);
        const ex = dx / len, ey = dy / len;
        const pad = width * 1.25 + Math.abs(bend) + .002;
        const startX = Math.max(0, Math.floor((Math.min(x0, x1) - pad / A) * W));
        const endX = Math.min(W - 1, Math.ceil((Math.max(x0, x1) + pad / A) * W));
        const startY = Math.max(0, Math.floor((Math.min(y0, y1) - pad) * H));
        const endY = Math.min(H - 1, Math.ceil((Math.max(y0, y1) + pad) * H));
        const precision = Math.max(.002, .66 / H);
        const stroke = mark(dx, dy);
        const vein = mark(dx + dy * .73, dy - dx * .73);
        const steps = style === 2 ? 8 : style === 1 ? 6 : 4;
        for (let y = startY; y <= endY; y++) {
            const py = (y + .5) / H - y0;
            for (let x = startX; x <= endX; x++) {
                const px = ((x + .5) / W - x0) * A;
                const s = (px * ex + py * ey) / len;
                if (s <= 0 || s >= 1) continue;
                const sin = Math.sin(pi * s);
                const t = -px * ey + py * ex - bend * sin;
                const teeth = style === 2 ? 1 + .14 * Math.sin(s * 51 + 1.1 * Math.sign(t)) : 1;
                const side = width * Math.pow(sin, style === 1 ? .57 : .83) * (1.20 - .43 * s) * teeth;
                if (Math.abs(t) >= side) continue;
                const n = grain(x + 7, y - 3);
                const spine = Math.abs(t) < precision * .96;
                const left = t * (ex - .45 * ey) < 0;
                const ribs = (s * steps - Math.abs(t) / width * .43) % 1;
                const rib = width > .012 && ribs > .82 && s > .14 && s < .92 && n < .82;
                const rim = side - Math.abs(t) < precision * .70;
                const edgeLight = rim && left;
                const shade = left ? .10 : -.14;
                const plane = s < .23 ? -.17 : s > .77 ? .075 : .0;
                const lightness = light + shade + plane + .055 * (n - .5) +
                    (spine ? .17 : rib ? .073 : edgeLight ? .066 : 0);
                const symbol = spine ? stroke : rib ? vein : edgeLight && n < .68 ? stroke :
                    n < .14 ? '.' : n < .20 && left ? ',' : ' ';
                put(x, y, z, 2, symbol, colors, lightness);
            }
        }
    }

    function curve(points, t) {
        const u = 1 - t, v = t * t;
        const a = u * u * u, b = 3 * t * u * u, c = 3 * u * v, d = t * v;
        return [
            a * points[0][0] + b * points[1][0] + c * points[2][0] + d * points[3][0],
            a * points[0][1] + b * points[1][1] + c * points[2][1] + d * points[3][1]
        ];
    }

    function line(a, b, r0, r1, z, light, colors, type, texturePhase = 0) {
        const dx = (b[0] - a[0]) * A, dy = b[1] - a[1];
        const length = Math.hypot(dx, dy);
        const margin = Math.max(r0, r1);
        const xa = Math.max(0, Math.floor((Math.min(a[0], b[0]) - margin / A) * W));
        const xb = Math.min(W - 1, Math.ceil((Math.max(a[0], b[0]) + margin / A) * W));
        const ya = Math.max(0, Math.floor((Math.min(a[1], b[1]) - margin) * H));
        const yb = Math.min(H - 1, Math.ceil((Math.max(a[1], b[1]) + margin) * H));
        const stroke = mark(dx, dy);
        for (let y = ya; y <= yb; y++) {
            const v = (y + .5) / H - a[1];
            for (let x = xa; x <= xb; x++) {
                const u = ((x + .5) / W - a[0]) * A;
                const t = clamp((u * dx + v * dy) / (length * length));
                const radius = mix(r0, r1, t);
                const perpendicular = (v * dx - u * dy) / length;
                const d = Math.hypot(u - dx * t, v - dy * t);
                if (d >= radius) continue;
                const angle = perpendicular / radius * Math.sign(dx - .27 * dy || 1);
                const face = angle < -.25 ? .23 : angle < .47 ? .055 : -.14;
                const notch = type === 1 && Math.sin(13 * angle + .68 * texturePhase + t * .58) > .91;
                const n = grain(x - 6, y + 17);
                const glyph = type === 2 || (notch && n < .85) || (angle < -.30 && n < .67) ? stroke :
                    n < .065 ? '.' : ' ';
                put(x, y, z, type, glyph, colors, light + face - (notch ? .085 : 0));
            }
        }
    }

    function trunk(points, start, end, z, tone, colors = woodInk) {
        const steps = 21;
        let old = points[0];
        for (let k = 1; k <= steps; k++) {
            const a = (k - 1) / steps, b = k / steps;
            const next = curve(points, b);
            const r0 = mix(end, start, Math.pow(1 - a, 1.36)) * (1 + .09 * Math.sin(a * 21));
            const r1 = mix(end, start, Math.pow(1 - b, 1.36)) * (1 + .09 * Math.sin(b * 21));
            line(old, next, r0, r1, z, tone + .16 * b, colors, 1, b * 17);
            old = next;
        }
    }

    function tuft(cx, cy, radius, z, tone, colors = mossInk) {
        for (let j = 0; j < 13; j++) {
            const x = cx + (rand() - .5) * radius * 2 / A;
            const y = cy + (rand() - .5) * radius * .91;
            const size = radius * mix(.20, .49, rand());
            mound(x, y, size / A, size * .60, z + j * .0004, colors,
                tone + .25 * rand(), 4, j * .48);
        }
    }

    function stems(cx, cy, count, height, z, colors, tone, spread, angle = 0) {
        for (let k = 0; k < count; k++) {
            const off = (rand() - .50) * spread;
            const l = height * mix(.54, 1.16, rand());
            const lean = (rand() - .5) * l * .62 / A + angle * l;
            const x = cx + off;
            const y = cy + (rand() - .5) * spread * .55;
            const track = [[x, y], [x + lean * .15, y - l * .32],
                [x + lean * .66, y - l * .68], [x + lean, y - l]];
            const zz = z + k * .0006;
            let from = track[0];
            for (let j = 1; j <= 6; j++) {
                const p = curve(track, j / 6);
                line(from, p, .0020, .0019, zz, tone - .12, colors, 2);
                from = p;
            }
            for (let j = 0; j < 7; j++) {
                const t = .21 + j * .116;
                const p = curve(track, t);
                const length = l * mix(.22, .102, t) * mix(.71, 1.40, rand());
                for (const sign of [-1, 1]) {
                    const d = tip(p[0], p[1], length, -pi / 2 + sign * mix(.59, 1.20, rand()));
                    leaf(p[0], p[1], d[0], d[1], length * .21, sign * length * .10,
                        zz + .003, colors, tone + .27 * t + .10 * rand());
                }
            }
        }
    }

    function straps(cx, cy, count, length, z, colors, tone, curl, spread) {
        for (let j = 0; j < count; j++) {
            const x = cx + (rand() - .5) * spread;
            const y = cy + (rand() - .5) * spread * .68;
            const l = length * mix(.50, 1.16, rand());
            const angle = -pi / 2 + (rand() - .5) * 1.12 + curl;
            const p = tip(x, y, l, angle);
            leaf(x, y, p[0], p[1], l * mix(.024, .068, rand()),
                l * mix(-.27, .24, rand()), z + j * .00055, colors, tone + .23 * rand());
        }
    }

    function fern(cx, cy, count, height, z, colors, tone, bias) {
        for (let j = 0; j < count; j++) {
            const angle = -pi / 2 + (j / Math.max(1, count - 1) - .5) * 2.25 + bias;
            const l = height * mix(.71, 1.18, rand());
            const delta = tip(0, 0, l, angle);
            const end = [cx + delta[0], cy + delta[1]];
            const bend = (rand() - .50) * l * .35;
            const track = [[cx, cy], [cx + .28 * delta[0] + bend / A, cy + .37 * delta[1]],
                [cx + .65 * delta[0] + bend / A, cy + .93 * delta[1]], end];
            const zz = z + j * .0008;
            let prev = track[0];
            for (let n = 1; n <= 7; n++) {
                const p = curve(track, n / 7);
                line(prev, p, mix(.0034, .0016, n / 7), mix(.0029, .0014, n / 7),
                    zz, tone - .046, colors, 2);
                prev = p;
            }
            for (let k = 0; k < 9; k++) {
                const t = .17 + .089 * k;
                const a = curve(track, t), b = curve(track, t + .035);
                const tangent = Math.atan2(b[1] - a[1], (b[0] - a[0]) * A);
                const size = l * mix(.27, .045, t) * (1 + .12 * Math.sin(10 * t));
                for (const sign of [-1, 1]) {
                    const p = tip(a[0], a[1], size, tangent + sign * mix(.91, 1.08, rand()));
                    leaf(a[0], a[1], p[0], p[1], size * .147, sign * size * .11,
                        zz + .004, colors, tone + .075 * rand() + .11 * t);
                }
            }
        }
    }

    function rosette(cx, cy, count, height, z, colors, tone, ruffled = false) {
        for (let k = 0; k < count; k++) {
            const angle = -pi / 2 + (k / (count - 1) - .5) * 2.49 + (rand() - .5) * .41;
            const length = height * mix(.60, 1.17, rand());
            const stemEnd = tip(cx, cy, length * .30, angle - .17);
            const end = tip(stemEnd[0], stemEnd[1], length, angle);
            const zz = z + k * .0016;
            line([cx, cy], stemEnd, .0033, .0020, zz, tone - .093, colors, 2);
            leaf(stemEnd[0], stemEnd[1], end[0], end[1],
                length * mix(ruffled ? .116 : .22, ruffled ? .177 : .32, rand()),
                length * mix(-.11, .12, rand()), zz + .001, colors,
                tone + .18 * rand(), ruffled ? 2 : 1);
        }
    }

    // Distant foliage sits behind the split in the banks and flattens into blue-green planes.
    mound(.368, .658, .181, .232, -.72, hinterInk, .24, 1, 6);
    mound(.727, .655, .176, .199, -.72, hinterInk, .19, 1, 5);
    mound(.210, .637, .167, .244, -.72, hinterInk, .19, 1, 2);
    mound(.898, .638, .223, .257, -.72, hinterInk, .19, 1, 3);
    stems(.397, .715, 14, .237, -.71, hinterInk, .29, .131, .13);
    stems(.732, .725, 13, .254, -.71, hinterInk, .23, .161, -.14);
    stems(.203, .588, 10, .238, -.70, hinterInk, .33, .101, .14);
    straps(.470, .694, 11, .146, -.69, hinterInk, .23, -.08, .061);
    straps(.666, .724, 11, .146, -.68, hinterInk, .24, -.04, .066);
    fern(.322, .628, 8, .232, -.66, hinterInk, .33, .26);
    fern(.838, .589, 6, .251, -.64, hinterInk, .39, -.17);
    fern(.950, .710, 6, .229, -.60, hinterInk, .38, .16);
    fern(.101, .530, 6, .268, -.59, fernShade, .32, -.22);
    fern(.958, .530, 6, .269, -.58, fernShade, .28, -.12);

    // The two banks are offset in height and mass, with their bases framing the sand.
    mound(.081, .821, .267, .326, -.48, bankInk, .27, 1, 3);
    mound(.246, .819, .198, .258, -.47, bankInk, .29, 1, 2);
    mound(.908, .844, .255, .314, -.46, bankInk, .33, 1, 5);
    mound(.819, .835, .163, .193, -.42, bankInk, .34, 1, 1);
    mound(.348, .817, .119, .118, -.39, rockInk, .28, 1, 9);
    mound(.691, .811, .078, .113, -.38, rockInk, .22, 1, 7);
    mound(.037, .882, .159, .134, -.37, rockInk, .29, 1, 3);
    mound(.424, .773, .065, .053, -.36, bankInk, .30, 1, 3);
    mound(.746, .882, .114, .069, -.35, rockInk, .27, 1, 2);
    mound(.995, .932, .164, .124, -.34, rockInk, .22, 1, 1);
    mound(.298, .894, .124, .092, -.33, bankInk, .22, 1, 7);

    stems(.165, .623, 12, .271, -.32, fernShade, .39, .139, .05);
    stems(.305, .578, 13, .242, -.30, fernInk, .48, .121, .03);
    stems(.722, .642, 9, .238, -.28, rotalaShade, .40, .096, -.08);
    stems(.784, .643, 11, .254, -.26, rotalaInk, .39, .118, .02);
    stems(.915, .703, 17, .289, -.25, fernInk, .34, .171, -.03);
    straps(.343, .745, 17, .258, -.23, reedInk, .38, .16, .092);
    straps(.814, .753, 12, .216, -.22, reedInk, .42, -.30, .069);
    fern(.118, .738, 8, .291, -.21, fernShade, .41, -.12);
    fern(.947, .811, 7, .251, -.20, fernShade, .42, .14);

    // An exposed left root forks toward the light. The right root descends along the bank.
    const leftRoot = [[.075, .942], [.145, .684], [.236, .607], [.364, .375]];
    const fork = [[.192, .671], [.238, .555], [.349, .530], [.454, .469]];
    const upperFork = [[.214, .614], [.248, .433], [.238, .343], [.271, .276]];
    const rightRoot = [[.930, .896], [.830, .674], [.877, .411], [.948, .194]];
    const lowerRoot = [[.906, .836], [.852, .781], [.733, .827], [.650, .771]];
    trunk([[-.064, .424], [.040, .251], [.143, .283], [.286, .186]], .049, .005, -.18, .31, oldWood);
    trunk([[.036, .303], [.046, .254], [.067, .202], [.122, .188]], .019, .003, -.17, .31, oldWood);
    trunk(upperFork, .039, .005, -.32, .36, oldWood);
    trunk([[.279, .529], [.308, .472], [.376, .435], [.386, .346]], .019, .003, -.31, .40, oldWood);
    trunk(fork, .046, .004, -.02, .44);
    trunk(leftRoot, .083, .008, .015, .40);
    trunk([[.141, .823], [.227, .866], [.309, .808], [.398, .789]], .048, .004, .023, .31);
    trunk(rightRoot, .068, .007, -.09, .39);
    trunk([[.876, .643], [.812, .593], [.791, .519], [.745, .450]], .034, .005, -.07, .42, oldWood);
    trunk(lowerRoot, .047, .006, -.002, .43);
    trunk([[.903, .787], [.928, .727], [.984, .695], [1.021, .656]], .032, .005, .01, .34);
    trunk([[.257, .839], [.309, .864], [.349, .869], [.400, .851]], .023, .004, .029, .30);

    tuft(.161, .710, .043, .028, .19, mossShade);
    tuft(.225, .615, .042, .029, .30);
    tuft(.260, .578, .036, .031, .33);
    tuft(.306, .537, .030, .028, .39);
    tuft(.353, .512, .024, .021, .39);
    tuft(.407, .490, .015, .010, .42);
    tuft(.143, .812, .055, .027, .21, mossShade);
    tuft(.313, .819, .043, .035, .20, mossShade);
    tuft(.871, .450, .033, -.056, .38);
    tuft(.859, .528, .042, -.046, .32);
    tuft(.860, .616, .041, -.040, .32, mossShade);
    tuft(.833, .746, .041, .015, .26);
    tuft(.762, .791, .039, .023, .32);
    tuft(.686, .784, .024, .017, .37);
    tuft(.912, .868, .056, .025, .23, mossShade);
    tuft(.359, .841, .026, .034, .30);
    tuft(.076, .259, .036, -.15, .28, mossShade);
    tuft(.121, .247, .044, -.15, .32, mossShade);
    tuft(.219, .222, .025, -.15, .39, mossShade);
    mound(.233, .595, .021, .016, .045, mossInk, .51, 4, 8);
    mound(.269, .561, .019, .014, .044, mossInk, .50, 4, 5);
    mound(.297, .538, .015, .013, .042, mossInk, .56, 4, 6);
    mound(.774, .792, .018, .014, .047, mossInk, .46, 4, 3);
    mound(.396, .816, .057, .056, .031, rockInk, .31, 1, 5);
    mound(.705, .846, .043, .033, .035, rockInk, .43, 1, 1);

    // Near leaves are larger and fewer. Air between stems leaves the silhouettes legible.
    stems(.108, .790, 8, .264, .061, fernShade, .39, .113, -.11);
    fern(.270, .775, 6, .209, .084, fernInk, .47, .22);
    fern(.802, .794, 7, .184, .078, fernInk, .48, -.23);
    fern(.948, .836, 5, .202, .091, fernShade, .36, .30);
    rosette(.096, .913, 8, .221, .182, anubiasInk, .63);
    rosette(.218, .882, 8, .174, .151, anubiasInk, .58);
    rosette(.035, .966, 7, .154, .208, anubiasInk, .44);
    rosette(.922, .928, 9, .214, .166, cryptoInk, .60, true);
    rosette(.852, .887, 6, .169, .148, anubiasInk, .59);
    rosette(.978, .992, 7, .168, .204, anubiasInk, .40);
    straps(.322, .918, 13, .174, .195, reedInk, .49, -.19, .094);
    straps(.748, .888, 12, .140, .18, reedInk, .40, .24, .081);
    straps(.959, .955, 13, .220, .22, fernShade, .36, -.08, .107);
    tuft(.279, .935, .067, .208, .18, mossShade);
    tuft(.178, .967, .064, .233, .25, mossShade);
    tuft(.842, .962, .072, .222, .19, mossShade);
    tuft(.893, .968, .066, .227, .18, mossShade);

    // A scattering of low pebbles marks the banks without filling the floor in the valley.
    for (let j = 0; j < 34; j++) {
        const y = mix(.754, .994, rand());
        const p = (y - .615) / .385;
        const side = j % 2 ? 1 : -1;
        const x = sandRoute(y) + (.006 + .232 * p * p) * side * mix(.69, 1.02, rand());
        const size = mix(.0045, .016, p) * mix(.47, 1.23, rand());
        mound(x, y, size * .50, size * .40, .092, rockInk, mix(.35, .68, rand()), 1, rand() * 6);
    }
    return {base, depth, key, tag};
}
