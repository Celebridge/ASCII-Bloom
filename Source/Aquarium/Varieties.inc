    // All dimensions are relative to the path from the snout to the caudal tip.
    enum StudioColor {
        pearl = 32, silver, paleFin, inkSkin, steelBlue, indigo, zebraGold,
        snoutRed, vermilion, crimson, limeGold, amber, honey, coral,
        turquoise, lagoon, emerald, mint, marineBlue, electricBlue, cobalt,
        lilac, violet, orchid, plum, chalk, smoke, bronze, ember,
        butter, chartreuse, whiteFin, reflection, glassGill, glassLine,
        copper, rust, jade, apricot, eyeRuby, tawny, navy, duskBlue, silverSkin, silverStripe,
        scadBack, scadSilver, scadGold, scadFin, scadIris,
        fusilierBlue, fusilierFlank, fusilierGold, fusilierGoldRay,
        fusilierDorsal, fusilierSide, fusilierBelly,
        lastStudioColor
    };

    static const double *studioInk(int id) {
        static constexpr double colors[][3] = {
            {1.00, 1.05, 1.09}, {.58, .78, .87}, {.43, .67, .81}, {.038, .057, .095},
            {.24, .49, .74}, {.10, .17, .37}, {.96, .80, .44}, {1.29, .119, .16},
            {1.24, .24, .12}, {.91, .07, .20}, {1.14, 1.13, .19}, {1.23, .69, .14},
            {.91, .47, .10}, {1.14, .42, .40}, {.10, 1.12, .99}, {.075, .61, .82},
            {.11, .76, .54}, {.44, 1.14, .85}, {.16, .35, 1.23}, {.22, .64, 1.38},
            {.12, .23, .76}, {.76, .57, 1.10}, {.52, .19, 1.21}, {.93, .38, 1.18},
            {.37, .10, .67}, {1.14, 1.11, 1.00}, {.27, .41, .52}, {.59, .43, .28},
            {1.28, .45, .08}, {1.26, 1.09, .15}, {.89, .73, .058}, {.77, .91, .90},
            {.79, 1.19, 1.28}, {.26, .52, .65}, {.38, .81, .99}, {1.15, .64, .39},
            {.67, .27, .19}, {.13, .59, .46}, {1.15, .86, .61}, {1.24, .17, .20},
            {.84, .64, .41}, {.049, .090, .21}, {.23, .37, .61}, {.94, .99, 1.03}, {.80, .99, 1.12},
            {.25, .53, .63}, {.85, .98, 1.05}, {.99, .91, .60}, {.52, .68, .74}, {.98, .88, .68},
            {.14, .58, 1.19}, {.46, .82, 1.14}, {1.24, 1.13, .15}, {1.12, .88, .09},
            {.14, .58, 1.19}, {.46, .82, 1.14}, {.86, .98, 1.06}
        };
        static_assert(sizeof(colors) / sizeof(colors[0]) == lastStudioColor - pearl);
        if (id >= pearl && id < lastStudioColor) return colors[id - pearl];
        return inks[id >= 0 && id < pearl ? id : 0];
    }

    struct StudioSection { double top, belly, width; };
    enum StudioTailType { forked, roundTail, fanTail, longFork, shovelTail };
    struct StudioAnatomy {
        double bodyEnd, lowerTail, upperTail;
        StudioTailType tail;
        StudioSection cross[7];
    };

    static constexpr StudioAnatomy studioBodies[] = {
        // Snout, forehead, gill plate, shoulder, trunk, rear flank, peduncle.
        {}, // Blackline-tail tetra shares its mesh with Haoliang.
        // Zebra danio
        {.79, .125, .123, forked, {{.018,.015,.018},{.059,.062,.048},{.084,.085,.067},
            {.090,.109,.071},{.080,.109,.057},{.052,.063,.035},{.030,.031,.018}}},
        // Rummy-nose tetra
        {.80, .135, .134, forked, {{.019,.025,.018},{.076,.065,.049},{.101,.105,.069},
            {.114,.134,.077},{.101,.110,.057},{.057,.070,.032},{.030,.031,.014}}},
        // Fancy guppy
        {.66, .240, .259, fanTail, {{.023,.023,.019},{.061,.061,.043},{.082,.107,.065},
            {.091,.118,.078},{.085,.102,.064},{.054,.048,.033},{.032,.031,.020}}},
        // Long-finned Siamese fighting fish
        {.69, .309, .273, fanTail, {{.027,.016,.017},{.067,.054,.043},{.091,.092,.059},
            {.100,.120,.063},{.093,.115,.052},{.067,.078,.034},{.047,.043,.023}}},
        // Freshwater angelfish
        {.76, .134, .142, shovelTail, {{.021,.027,.013},{.105,.105,.041},{.177,.220,.073},
            {.208,.270,.091},{.201,.263,.079},{.126,.157,.041},{.045,.055,.014}}},
        // Discus
        {.81, .145, .143, roundTail, {{.032,.034,.018},{.143,.146,.051},{.246,.244,.081},
            {.302,.302,.106},{.298,.291,.092},{.212,.208,.053},{.062,.062,.016}}},
        // Harlequin rasbora
        {.79, .147, .147, forked, {{.018,.023,.012},{.062,.072,.039},{.112,.114,.055},
            {.147,.157,.061},{.126,.145,.050},{.068,.078,.031},{.027,.033,.015}}},
        // Pearl gourami
        {.81, .155, .143, shovelTail, {{.024,.015,.017},{.071,.078,.044},{.119,.129,.060},
            {.156,.178,.071},{.153,.187,.065},{.101,.157,.041},{.042,.045,.016}}},
        // Ocellaris clownfish
        {.79, .144, .144, roundTail, {{.024,.020,.029},{.088,.091,.074},{.135,.137,.099},
            {.179,.169,.111},{.165,.154,.092},{.100,.114,.056},{.043,.045,.031}}},
        // Palette surgeonfish
        {.80, .140, .149, shovelTail, {{.028,.024,.019},{.101,.091,.044},{.173,.133,.070},
            {.210,.181,.090},{.206,.185,.081},{.150,.127,.046},{.036,.036,.020}}},
        // Yellow tang
        {.82, .126, .135, shovelTail, {{.019,.020,.012},{.044,.037,.027},{.122,.091,.047},
            {.223,.189,.063},{.232,.220,.059},{.150,.148,.041},{.039,.041,.015}}},
        // Green chromis
        {.77, .174, .165, longFork, {{.020,.017,.018},{.067,.063,.043},{.118,.114,.062},
            {.145,.148,.067},{.129,.132,.053},{.080,.091,.032},{.029,.033,.018}}},
        // Banggai cardinalfish
        {.76, .194, .201, longFork, {{.024,.029,.016},{.091,.091,.048},{.130,.150,.076},
            {.149,.175,.084},{.128,.164,.068},{.080,.101,.035},{.028,.035,.017}}},
        // Royal gramma
        {.80, .136, .139, roundTail, {{.024,.020,.018},{.079,.078,.046},{.127,.120,.074},
            {.139,.156,.079},{.139,.143,.063},{.109,.106,.033},{.034,.035,.022}}},
        // Fire dartfish
        {.85, .102, .111, shovelTail, {{.016,.018,.012},{.055,.055,.035},{.072,.074,.045},
            {.084,.075,.052},{.074,.064,.048},{.050,.043,.037},{.030,.030,.017}}},
        // Mandarinfish
        {.82, .123, .133, roundTail, {{.019,.036,.019},{.075,.075,.077},{.132,.100,.107},
            {.149,.106,.111},{.102,.095,.083},{.072,.067,.048},{.034,.030,.023}}},
        // Yellow wrasse
        {.83, .109, .103, roundTail, {{.012,.016,.014},{.047,.050,.034},{.074,.078,.051},
            {.084,.085,.058},{.080,.080,.049},{.063,.054,.031},{.031,.031,.016}}},
        // Bluestreak cleaner wrasse
        {.84, .105, .103, roundTail, {{.013,.016,.015},{.039,.039,.030},{.061,.059,.043},
            {.075,.066,.047},{.073,.063,.041},{.053,.048,.028},{.027,.032,.013}}},
        // Cardinal tetra
        {.81, .133, .138, forked, {{.017,.025,.015},{.071,.055,.043},{.097,.087,.058},
            {.107,.123,.064},{.103,.112,.051},{.062,.076,.037},{.027,.033,.015}}},
        // Blackline penguinfish
        {.80, .189, .130, forked, {{.017,.017,.014},{.071,.059,.041},{.101,.091,.065},
            {.109,.117,.071},{.091,.113,.059},{.052,.061,.032},{.029,.036,.017}}},
        // Glass catfish
        {.83, .132, .133, forked, {{.027,.026,.024},{.073,.061,.046},{.073,.085,.055},
            {.046,.089,.046},{.043,.082,.037},{.037,.064,.024},{.026,.035,.015}}}
    };
    static_assert(sizeof(studioBodies) / sizeof(studioBodies[0]) == 22);

    static constexpr StudioAnatomy pelagicBodies[] = {
        // Bigeye scad. Rounded shoulder, long taper, thin tail stem.
        {.795, .195, .202, longFork, {{.015,.017,.022},{.065,.058,.050},{.103,.102,.072},
            {.119,.123,.078},{.099,.108,.067},{.062,.068,.040},{.020,.022,.014}}},
        // Blue fusilier. Fuller head and flank, with a shorter taper to the fork.
        {.822, .168, .182, longFork, {{.021,.022,.025},{.068,.064,.056},{.106,.107,.075},
            {.130,.132,.083},{.123,.120,.073},{.088,.087,.045},{.026,.026,.018}}}
    };

    static StudioSection studioSection(const StudioAnatomy &shape, double t) {
        static constexpr double stations[] = {0, .076, .173, .329, .526, .760, 1};
        int i = 0;
        while (i < 5 && t > stations[i + 1]) ++i;
        const double f = clip((t - stations[i]) / (stations[i + 1] - stations[i]));
        const double span = stations[i + 1] - stations[i];
        auto interpolate = [&](double StudioSection::*component) {
            const double a = shape.cross[i].*component;
            const double b = shape.cross[i + 1].*component;
            const double slope = (b - a) / span;
            const double before = i == 0 ? slope :
                (a - shape.cross[i - 1].*component) / (stations[i] - stations[i - 1]);
            const double after = i == 5 ? slope :
                (shape.cross[i + 2].*component - b) / (stations[i + 2] - stations[i + 1]);
            // Continue the flank smoothly through each station and flatten the tangent at crests.
            const double start = before * slope > 0 ? 2 * before * slope / (before + slope) : 0;
            const double finish = slope * after > 0 ? 2 * slope * after / (slope + after) : 0;
            const double curve = f * (1 - f);
            return mix(a, b, f * f * (3 - 2 * f)) + span * curve * ((1 - f) * start - f * finish);
        };
        return {interpolate(&StudioSection::top), interpolate(&StudioSection::belly),
                interpolate(&StudioSection::width)};
    }

    static int studioPigment(int kind, double s, double y, int ring, int angle) {
        const bool scatter = hash32(ring * 43 + std::min(angle, samples - 1 - angle) * 101) % 7 < 2;
        const bool ventral = y < -.59;
        const bool dorsal = y > .73;
        switch (kind) {
        case 11: {
            const double stripe = (y + .72 + .035 * sin(s * 11)) * 2.54;
            const bool dark = abs(stripe - round(stripe)) < .25;
            if (s > .20 && (dark || dorsal)) return dorsal ? indigo : duskBlue;
            return ventral ? pearl : y > .36 ? zebraGold : silver;
        }
        case 12:
            if (s < .229 + .101 * (1 - sq(y))) return dorsal ? crimson : snoutRed;
            return dorsal ? steelBlue : y > -.24 ? pearl : silver;
        case 13:
            if (s > .41 && (scatter || abs(y + .26 * sin(14 * s)) < .12)) return inkSkin;
            return dorsal ? emerald : ventral ? amber : s < .34 ? mint : (s > .69 ? limeGold : turquoise);
        case 14:
            if (s < .28) return dorsal ? marineBlue : ventral ? crimson : indigo;
            return scatter ? electricBlue : dorsal ? cobalt : ventral ? plum : marineBlue;
        case 15: {
            const double line = s + .05 * y + .045 * sq(y);
            if (abs(line - .154) < .045 || abs(line - .447) < .057 ||
                abs(line - .689) < .044 || s > .899) return inkSkin;
            return dorsal ? bronze : ventral ? silver : pearl;
        }
        case 16: {
            const double cheek = .18 + .033 * sin(5 * y);
            if (abs(s - cheek) < .027 || s > .89) return rust;
            if (s < cheek - .027) return dorsal ? copper : ventral ? apricot : honey;
            const double wave = (y + (.09 + .13 * s) * sin(s * 18 + y * 4) + .07 * s) * 2.64;
            if (abs(wave - round(wave)) < .20) return y > .32 ? turquoise : lagoon;
            return ventral ? honey : scatter ? apricot : coral;
        }
        case 17:
            if (s > .419 + .09 * max(0., -y) && abs(y + .03) < 1.30 * (1 - s) + .17) return inkSkin;
            return ventral ? apricot : dorsal ? copper : coral;
        case 18:
            if (s > .29 && abs(y + .034) < .096) return bronze;
            if (s > .22 && scatter) return pearl;
            return dorsal ? jade : ventral && s < .57 ? ember : silver;
        case 19: {
            const double f = s + .07 * sin((y - .2) * 2.3);
            const double d = min(abs(f - .237) / .064, abs(f - .566) / .091, abs(s - .896) / .066);
            if (d < 1) return chalk;
            if (d < 1.30) return inkSkin;
            return ventral ? amber : dorsal ? vermilion : ember;
        }
        case 20: {
            const bool palette = sq((s - .55) / .43) + sq((y - .31) / .72) < 1;
            const bool oval = sq((s - .50) / .23) + sq((y + .075) / .47) < 1;
            if ((palette && !oval) || (s > .82 && y > -.50)) return navy;
            return ventral ? cobalt : dorsal ? marineBlue : electricBlue;
        }
        case 21:
            if (s > .939 && abs(y + .032) < .29) return chalk;
            return dorsal || ventral ? chartreuse : butter;
        case 22:
            if (s > .30 && s < .78 && y > .04 && y < .36) return mint;
            return dorsal ? turquoise : ventral ? silver : emerald;
        case 23: {
            const double f = s + .07 * y;
            if (abs(f - .144) < .067 || abs(f - .444) < .069 || abs(f - .755) < .066) return inkSkin;
            if (scatter && s > .24) return chalk;
            return dorsal ? silver : pearl;
        }
        case 24: {
            const double split = s + .04 * y;
            if (s < .30 && abs(y - .17 + .26 * s) < .083) return plum;
            if (split < .51) return dorsal ? violet : orchid;
            if (split < .58) return lilac;
            return ventral ? amber : butter;
        }
        case 25:
            if (s > .57 + .10 * y) return s > .81 ? crimson : vermilion;
            if (s > .425 + .10 * y) return coral;
            return dorsal ? lilac : ventral ? apricot : chalk;
        case 26: {
            const double wave = (s + .074 * sin(9 * y + s * 8) + .035 * sin(17 * s)) * 5;
            const double d = abs(wave - round(wave));
            if (ventral) return jade;
            if (d < .13) return navy;
            if (d < .34) return turquoise;
            return dorsal ? ember : coral;
        }
        case 27:
            return dorsal ? chartreuse : ventral ? limeGold : butter;
        case 28: {
            const double centre = .055 - .17 * s;
            if (abs(y - centre) < .143 + .43 * sq(s)) return inkSkin;
            if (y < centre && s < .32) return chalk;
            return dorsal ? steelBlue : s > .49 ? electricBlue : mint;
        }
        case 29:
            if (s > .126 && s < .948 && y > -.095 && y < .485) return 4;
            if (s > .19 && s < .984 && y < -.046) return snoutRed;
            return dorsal ? indigo : silver;
        case 30: {
            const double stripe = -.068 - .20 * fade(.66, 1, s);
            if (s > .277 && abs(y - stripe) < .221) return inkSkin;
            return dorsal ? bronze : pearl;
        }
        case 31:
            if (s < .25 - .058 * y) return y < -.36 ? glassGill : silver;
            if (y > .89 || y < -.895) return glassLine;
            if (abs(y - .123) < .087) return reflection;
            if (scatter && ring % 4 == 0 && y > -.39 && y < .12) return glassGill;
            return 0;
        case 50: {
            const double stripe = .20 - .14 * fade(.20, .99, s);
            if (s > .239 && abs(y - stripe) < .086) return scadGold;
            if (y > .57) return scadBack;
            return y > .31 ? scadFin : scadSilver;
        }
        case 51:
            if (s == 1.) return fusilierGold;
            if (y > .19) return fusilierDorsal;
            return y > -.32 ? fusilierSide : fusilierBelly;
        default:
            return silver;
        }
    }

    static double flankWidth(double y) { return 1.09 - .09 * y - .09 * sq(y); }

    void studioBody(const Fish &f, const StudioAnatomy &shape, const FishLight &light) {
        constexpr int rings = 30;
        const int offset = vertexCount;
        const int winding = f.type == 31 ? 0 : 1;
        const auto finish = scaleFinish(f.type);
        const bool isPelagic = pelagic(f.type), isFusilier = f.type == 51;
        const double bankFlash = isPelagic ?
            sq(sq(clip(1 - 1.57 * abs(toward(light.half, {f.ux, f.uy, f.uz}))))) : 0.;
        StudioSection sections[rings + 1];
        for (int i = 0; i <= rings; ++i) sections[i] = studioSection(shape, double(i) / rings);
        for (int i = 0; i <= rings; ++i) {
            const double u = double(i) / rings;
            const double s = shape.bodyEnd * u;
            const auto &sec = sections[i], &before = sections[std::max(0, i - 1)], &after = sections[std::min(rings, i + 1)];
            const double slope = rings / (shape.bodyEnd * (i == 0 || i == rings ? 1 : 2));
            const auto direction = scaleNormal(light, int(s * 32 + .5));
            const double goldEdge = isFusilier ? mix(1.04, -1.15, fade(.48, .98, u)) : 0.;
            const double flankFlash = isPelagic ?
                (isFusilier ? .20 : .39) * bankFlash * fade(.06, .24, u) * fade(.88, .38, u) : 0.;
            for (int j = 0; j < samples; ++j) {
                const double y = profile[j][0], r = profile[j][1];
                const double height = y >= 0 ? sec.top : sec.belly;
                const double rise = y >= 0 ? after.top - before.top : after.belly - before.belly;
                const double width = flankWidth(y);
                const double taper = slope * (sq(r) * (after.width - before.width) + sq(y) * rise * sec.width / height);
                const double normal = (width * y + (.09 + .18 * y) * sq(r)) * sec.width / height;
                double gill = .94 + .11 * fade(.067, .163, u) + .03 * fade(.227, .291, u)
                    - .21 * fade(.055, .017, abs(u - (.206 + .039 * y - .027 * sq(y))));
                if (isPelagic) {
                    gill *= 1. + flankFlash * fade(.86, .16, abs(y));
                    litScale<true>(light, direction, finish, s, height * y, width * sec.width * r,
                                   normal, r, taper, gill, i, j);
                } else {
                    litScale(light, direction, finish, s, height * y, width * sec.width * r,
                             normal, r, taper, gill, i, j);
                }
                // This pigment uses the vertex hue channel to trace the yellow
                // saddle across the flank, independently of the scale sheen.
                if (isFusilier) vertexHue[vertexCount - 1] = fade(-.115, .105, y - goldEdge);
            }
            if (i == 0) continue;
            for (int j = 0; j < samples; ++j) {
                const int next = (j + 1) % samples;
                const double y = .5 * (profile[j][0] + profile[next][0]);
                const int pigment = studioPigment(f.type, (i - .5) / rings, y, i, j);
                if (!pigment) continue;
                const int a = offset + (i - 1) * samples + j;
                const int b = offset + (i - 1) * samples + next;
                triangle<true>(a, b, a + samples, pigment, winding);
                triangle<true>(b, b + samples, a + samples, pigment, winding);
            }
        }
        const int snout = world(0, 0, 0, light.gain * .58);
        for (int j = 0; j < samples; ++j) {
            const int next = (j + 1) % samples;
            const int pigment = studioPigment(f.type, 0, profile[j][0], 0, j);
            if (pigment) triangle(snout, offset + j, offset + next, pigment);
        }
        if (f.type != 31) {
            const int root = world(shape.bodyEnd, 0, 0, light.gain * .49);
            const int last = offset + rings * samples;
            for (int j = 0; j < samples; ++j) {
                const int next = (j + 1) % samples;
                const int pigment = studioPigment(f.type, 1, profile[j][0], rings, j);
                if (pigment) triangle(root, last + j, last + next, pigment);
            }
        }
    }

    static int studioTailPigment(int kind, double across, double radial, int ray) {
        const double side = abs(across);
        switch (kind) {
        case 11: return (ray % 4) < 2 ? duskBlue : zebraGold;
        case 12: return side < .19 || (side > .51 && side < .83) ? inkSkin : chalk;
        case 13:
            if (radial > .84) return ray % 3 == 0 ? chalk : amber;
            if (radial < .36) return turquoise;
            return (ray / 2 + int(radial * 6)) % 4 < 2 ? inkSkin : limeGold;
        case 14:
            if (radial > .85) return ray % 3 == 0 ? orchid : crimson;
            if (radial > .63) return ray % 2 ? coral : vermilion;
            return ray % 4 < 2 ? electricBlue : cobalt;
        case 15: return radial > .77 || side > .84 ? paleFin : ray % 3 ? silver : bronze;
        case 16: return radial > .77 ? paleFin : ray % 3 ? coral : turquoise;
        case 17: return radial < .39 ? bronze : apricot;
        case 18: return ray % 3 == 1 ? pearl : radial > .71 ? paleFin : bronze;
        case 19: return radial > .80 ? inkSkin : radial < .33 ? amber : ember;
        case 20: return radial < .25 && side < .35 ? navy : butter;
        case 21: return radial > .75 ? butter : limeGold;
        case 22: return ray % 3 == 0 ? mint : lagoon;
        case 23:
            if ((ray + int(radial * 6)) % 5 < 2) return chalk;
            return radial < .39 || side < .25 ? inkSkin : silver;
        case 24: return radial > .79 ? limeGold : butter;
        case 25: return side > .68 || radial > .79 ? crimson : vermilion;
        case 26: return ray % 4 < 2 ? turquoise : radial > .79 ? jade : ember;
        case 27: return radial > .79 ? limeGold : butter;
        case 28: return radial < .51 && side < .47 ? inkSkin : electricBlue;
        case 30: {
            const double mid = -.20 - .37 * radial;
            return abs(across - mid) < .23 + .07 * radial ? inkSkin : silver;
        }
        case 31: return (ray % 4 < 2 && radial > .37) ? glassLine : 0;
        case 50: return radial > .73 && ray % 5 == 0 ? paleFin : scadFin;
        case 51: return ray % 4 == 1 && radial > .39 ? fusilierGoldRay : fusilierGold;
        default: return paleFin;
        }
    }

    int studioMembrane(const FishLight &light,const ScaleNormal &normal,double gain,double s,double h,double z,
                       double level,double wave,double rib){
        const double side=cos(wave),up=sin(wave);
        const double key=abs(normal.keySide*side+normal.keyUp*up);
        const double view=abs(normal.viewSide*side+normal.viewUp*up);
        const double rim=level*(.40+.60*rib);
        const double value=gain*(.49+.17*level+.12*rib+.13*key+.11*light.sun-.06*view);
        const int vertex=world(s,h,z,value);
        vertexSheen[vertex]=clip(.45*rim*(.22+.78*light.sun)*(.43+.57*key));
        vertexHue[vertex]=clip(.16+.53*view+.23*key+.11*wave);
        return vertex;
    }

    void studioTail(const Fish &f, const StudioAnatomy &shape, const FishLight& light, double gain, double opening) {
        constexpr int rays = 20, layers = 4;
        static constexpr double depth[] = {.075, .38, .69, .87, 1};
        int points[rays + 1][layers + 1];
        const double root = shape.bodyEnd - .047;
        const auto normal = scaleNormal(light, int(shape.bodyEnd * 32));
        const bool ornate = f.type == 13 || f.type == 14;
        const double lift = ornate ? .81 + .34 * opening : .96 + .10 * opening;
        for (int i = 0; i <= rays; ++i) {
            const double across = i * (2. / rays) - 1;
            const double a = abs(across);
            const double lobe = across < 0 ? shape.lowerTail : shape.upperTail;
            double overhang = 0;
            switch (shape.tail) {
            case forked: overhang = .48 + .52 * a; break;
            case longFork:
                if (f.type == 50) overhang = .22 + .78 * a * (.85 + .15 * a);
                else if (f.type == 51) overhang = .39 + .61 * a;
                else overhang = .33 + .67 * a;
                break;
            case roundTail: overhang = .46 + .54 * sqrt(max(0., 1 - a * a)); break;
            case fanTail: overhang = .57 + .43 * sqrt(max(0., 1 - a * a)); break;
            case shovelTail: overhang = .80 + .20 * sqrt(max(0., 1 - a * a)); break;
            }
            const double rib = sin(i * 2.8 + .25 * sin(f.beat));
            const double outer = shape.bodyEnd + (1 - shape.bodyEnd) * overhang;
            for (int j = 0; j <= layers; ++j) {
                const double r = depth[j];
                const double flutter = sin(f.beat - r * 3.2 + across * 2.8);
                const double s = mix(root, outer, r) + (ornate ? .013 * rib * sq(r) : 0);
                const double frill = f.type == 14 ? .019 * sq(r) * rib * across : 0;
                const double h = across * mix(.038, lobe * lift, r) + frill;
                const double z = (.012 + (ornate ? .053 : .011) * sq(r)) * across * flutter;
                points[i][j] = studioMembrane(light,normal,gain,s,h,z,r,.41*flutter,.5+.5*rib);
            }
        }
        for (int i = 0; i < rays; ++i) {
            const double across = (i + .5) * (2. / rays) - 1;
            for (int j = 0; j < layers; ++j) {
                const int ink = studioTailPigment(f.type, across, (depth[j] + depth[j + 1]) * .5, i);
                if (!ink) continue;
                triangle<true,true>(points[i][j], points[i+1][j], points[i][j+1], ink|finInk);
                triangle<true,true>(points[i+1][j], points[i+1][j+1], points[i][j+1], ink|finInk);
            }
        }
    }

    struct StudioFinPoint { double s, height; };
    struct StudioCrest {
        double start, end;
        StudioFinPoint outer[3];
        StudioColor membrane, rim;
    };
    struct StudioFinSet { StudioCrest dorsalFin, analFin; };

    // The crest coordinates trace the outside edge. The root follows the body
    // contour independently, so a sail can lean past its insertion point.
    static constexpr StudioFinSet studioFins[] = {
        {},
        {{.478,.710,{{.536,.109},{.595,.169},{.683,.137}},silver,indigo},
         {.447,.713,{{.499,.150},{.570,.135},{.678,.086}},paleFin,duskBlue}},
        {{.321,.555,{{.401,.185},{.467,.197},{.537,.136}},paleFin,whiteFin},
         {.417,.724,{{.489,.181},{.581,.159},{.684,.076}},paleFin,whiteFin}},
        {{.266,.572,{{.318,.149},{.399,.247},{.588,.205}},turquoise,limeGold},
         {.395,.590,{{.458,.139},{.521,.161},{.572,.124}},silver,turquoise}},
        {{.303,.664,{{.381,.190},{.467,.278},{.699,.213}},electricBlue,crimson},
         {.211,.670,{{.299,.190},{.552,.261},{.790,.280}},cobalt,vermilion}},
        {{.135,.683,{{.268,.316},{.356,.594},{.606,.336}},silver,pearl},
         {.211,.681,{{.320,.354},{.412,.515},{.647,.249}},silver,pearl}},
        {{.123,.771,{{.214,.336},{.411,.399},{.693,.273}},coral,turquoise},
         {.165,.776,{{.242,.329},{.426,.390},{.712,.271}},coral,turquoise}},
        {{.263,.547,{{.358,.177},{.418,.253},{.509,.193}},copper,apricot},
         {.501,.704,{{.543,.164},{.606,.161},{.679,.100}},paleFin,apricot}},
        {{.331,.764,{{.429,.188},{.630,.248},{.755,.207}},jade,pearl},
         {.248,.790,{{.355,.201},{.630,.234},{.788,.146}},bronze,pearl}},
        {{.209,.734,{{.288,.213},{.454,.260},{.666,.192}},ember,inkSkin},
         {.437,.720,{{.507,.181},{.604,.232},{.684,.153}},ember,inkSkin}},
        {{.121,.757,{{.215,.230},{.412,.271},{.725,.158}},marineBlue,cobalt},
         {.232,.769,{{.382,.218},{.563,.233},{.739,.129}},marineBlue,cobalt}},
        {{.164,.775,{{.288,.297},{.449,.344},{.691,.236}},butter,chartreuse},
         {.210,.778,{{.311,.256},{.479,.334},{.711,.221}},butter,chartreuse}},
        {{.180,.701,{{.257,.170},{.460,.202},{.660,.143}},lagoon,mint},
         {.423,.715,{{.478,.161},{.574,.187},{.674,.122}},lagoon,mint}},
        {{.195,.437,{{.239,.295},{.283,.421},{.374,.246}},silver,inkSkin},
         {.399,.690,{{.482,.228},{.552,.350},{.683,.205}},silver,inkSkin}},
        {{.176,.756,{{.255,.174},{.425,.209},{.705,.192}},orchid,plum},
         {.456,.745,{{.534,.179},{.618,.211},{.720,.150}},amber,butter}},
        {{.451,.821,{{.509,.117},{.681,.173},{.789,.131}},vermilion,crimson},
         {.439,.831,{{.520,.104},{.706,.154},{.805,.112}},vermilion,crimson}},
        {{.174,.443,{{.215,.173},{.254,.285},{.413,.217}},turquoise,navy},
         {.475,.791,{{.552,.105},{.685,.151},{.772,.113}},coral,jade}},
        {{.193,.802,{{.281,.107},{.509,.143},{.765,.118}},butter,limeGold},
         {.487,.798,{{.572,.101},{.684,.108},{.772,.096}},butter,limeGold}},
        {{.209,.799,{{.292,.094},{.528,.117},{.754,.103}},lagoon,electricBlue},
         {.462,.804,{{.512,.083},{.665,.107},{.779,.097}},electricBlue,cobalt}},
        {{.285,.558,{{.370,.157},{.432,.207},{.527,.148}},paleFin,reflection},
         {.414,.773,{{.478,.155},{.588,.142},{.742,.065}},paleFin,reflection}},
        {{.281,.548,{{.344,.165},{.490,.221},{.527,.142}},silver,pearl},
         {.422,.744,{{.490,.163},{.566,.186},{.716,.079}},paleFin,silver}},
        {{.177,.228,{{.189,.086},{.197,.123},{.221,.085}},glassGill,glassLine},
         {.267,.819,{{.327,.105},{.541,.130},{.790,.085}},glassGill,glassLine}}
    };
    static_assert(sizeof(studioFins) / sizeof(studioFins[0]) == 22);

    static constexpr StudioFinSet pelagicFins[] = {
        {{.266,.426,{{.308,.208},{.346,.182},{.395,.130}},scadFin,steelBlue},
         {.472,.755,{{.512,.155},{.567,.146},{.720,.073}},paleFin,scadFin}},
        {{.268,.765,{{.337,.207},{.447,.184},{.656,.132}},fusilierBlue,fusilierFlank},
         {.484,.758,{{.535,.159},{.602,.142},{.726,.079}},paleFin,whiteFin}}
    };

    void studioSail(const Fish &f, const StudioAnatomy &shape, const StudioCrest &fin,
                    int side, const FishLight &light, double gain, double opening) {
        constexpr int rays = 12, layers = 3;
        const StudioFinPoint edge[] = {{fin.start, 0}, fin.outer[0], fin.outer[1], fin.outer[2], {fin.end, 0}};
        int points[rays + 1][layers + 1];
        for (int i = 0; i <= rays; ++i) {
            const int segment = std::min(3, i / 3);
            const double t = (i - segment * 3) / 3.;
            const double s = mix(edge[segment].s, edge[segment + 1].s, t);
            const double p = clip((s - fin.start) / (fin.end - fin.start));
            const double baseS = mix(fin.start, fin.end, p);
            const auto sec = studioSection(shape, baseS / shape.bodyEnd);
            const double root = (side > 0 ? sec.top : sec.belly) - .006;
            const auto &a = edge[segment], &b = edge[segment + 1];
            const double peak = mix(segment == 0 ? root : a.height, segment == 3 ? root : b.height, t);
            const double tall = max(root, peak);
            const auto normal = scaleNormal(light, int(s * 32 + .5));
            for (int j = 0; j <= layers; ++j) {
                const double level = j / double(layers);
                const double height = mix(root, tall, level * (.74 + .35 * opening));
                const double billow = sq(level) * sin(f.beat - 6.5 * s + side * .6);
                points[i][j] = studioMembrane(light,normal,gain,mix(baseS,s,level),side*height,
                                              .027*billow,level,.51*billow,i%3==0?1.:.24);
            }
        }
        for (int i = 0; i < rays; ++i) {
            for (int j = 0; j < layers; ++j) {
                int dye = j == layers - 1 ? fin.rim : fin.membrane;
                if (f.type == 24 && i > 5 && side > 0) dye = j == layers - 1 ? butter : amber;
                if (f.type == 51 && i >= 6 && side > 0) dye = j == layers - 1 ? fusilierGoldRay : fusilierGold;
                if (f.type == 23 && i % 3 == 2 && j > 0) dye = chalk;
                if (f.type == 27 && side > 0 && (i == 2 || i == 3 || i == 8) && j == 2) dye = inkSkin;
                if (f.type == 31 && ((j == 0 && i % 4) || (j == 1 && i % 2))) continue;
                triangle<true,true>(points[i][j], points[i+1][j], points[i][j+1], dye|finInk);
                triangle<true,true>(points[i+1][j], points[i+1][j+1], points[i][j+1], dye|finInk);
            }
        }
    }

    struct StudioRayPoint { double s, h, r, width; };

    template<int n> void studioRibbon(const StudioRayPoint (&path)[n], int dye, double light) {
        int left = 0, right = 0;
        for (int i = 0; i < n; ++i) {
            const auto &p = path[i];
            const int a = world(p.s, p.h + p.width, p.r, light, .002);
            const int b = world(p.s, p.h - p.width, p.r, light * .85, .002);
            if (i) {
                triangle(left, right, a, dye);
                triangle(right, b, a, dye);
            }
            left = a;
            right = b;
        }
    }

    static double studioSurface(const StudioAnatomy &shape, double s, double h) {
        const auto sec = studioSection(shape, s / shape.bodyEnd);
        const double y = clip(h / (h >= 0 ? sec.top : sec.belly),-1.,1.);
        return flankWidth(y) * sec.width * sqrt(max(.009, 1 - sq(y)));
    }

    void studioCheeks(const Fish &f, const StudioAnatomy &shape, double gain) {
        const int kind = f.type;
        double eyeS = kind == 21 ? .155 : kind == 15 ? .129 : kind == 31 ? .082 : .100;
        double eyeH = kind == 15 ? .035 : kind == 16 ? .082 : kind == 23 ? .038 : .023;
        double size = kind == 23 || kind == 16 ? .041 : kind == 31 ? .029 : .033;
        int iris = kind == 16 || kind == 29 ? eyeRuby :
                   kind == 14 || kind == 25 ? lilac :
                   kind == 21 || kind == 27 ? tawny : zebraGold;
        const bool scad = kind == 50;
        if (scad) {
            eyeS = .111;
            eyeH = .027;
            size = .052;
            iris = scadIris;
        } else if (kind == 51) {
            size = .030;
            iris = scadIris;
        }
        const double pupilRadius = scad ? .77 : .62;
        for (int side = -1; side <= 1; side += 2) {
            auto onSide = [&](double s, double h, double offset, double light) {
                const double depth = studioSurface(shape, s, h) + offset;
                return world(s, h, side * depth, light);
            };
            const int pupil = onSide(eyeS, eyeH, .013, .039);
            constexpr int cornerCount = 10;
            int rim[cornerCount], ring[cornerCount], eyelid[cornerCount];
            for (int i = 0; i < cornerCount; ++i) {
                const double a = tau * i / cornerCount;
                const double x = cos(a) * size, y = sin(a) * size;
                rim[i] = onSide(eyeS + x, eyeH + y, .003, gain * (.73 + .21 * sin(a)));
                ring[i] = onSide(eyeS + x * pupilRadius, eyeH + y * pupilRadius, .011, gain * .85);
                if (scad) eyelid[i] = onSide(eyeS + x * 1.15, eyeH + y * 1.14, .002, gain * .69);
            }
            for (int i = 0; i < cornerCount; ++i) {
                const int next = (i + 1) % cornerCount;
                if (scad) {
                    triangle(eyelid[i], eyelid[next], rim[i], smoke);
                    triangle(eyelid[next], rim[next], rim[i], smoke);
                }
                triangle(rim[i], rim[next], ring[i], iris);
                triangle(rim[next], ring[next], ring[i], iris);
                triangle(ring[i], ring[next], pupil, 6);
            }
            const int shineA = onSide(eyeS - size * .51, eyeH + size * .43, .018, gain);
            const int shineB = onSide(eyeS - size * .43, eyeH + size * .02, .018, gain * .9);
            const int shineC = onSide(eyeS - size * .05, eyeH + size * .27, .018, gain);
            triangle(shineA, shineB, shineC, 5);
            const bool wideMouth = kind == 26 || kind == 24;
            const double bite = .008 + .014 * clip(f.nibble);
            const int upperLip = onSide(.010, -.006, .002, .46 * gain);
            const int lowerLip = onSide(.003, -bite, .004, .46 * gain);
            const int corner = onSide(wideMouth ? .084 : .051, -.022, .004, .38 * gain);
            triangle(upperLip, corner, lowerLip, kind == 31 ? glassGill : smoke);
            if (pelagic(kind)) {
                // The scad's opercular spot sits higher than the fusilier's
                // dark pectoral root. Both markings follow the flank in 3D.
                const double s = scad ? .197 : .248, h = scad ? .050 : -.011;
                const int dye = scad ? inkSkin : navy;
                const int center = onSide(s, h, .005, .68 * gain);
                const int first = onSide(s + .018, h, .004, .75 * gain);
                int previous = first;
                for (int i = 1; i < 8; ++i) {
                    const double a = tau * i / 8;
                    const int point = onSide(s + .018 * cos(a), h + .012 * sin(a), .004, .75 * gain);
                    triangle(center, previous, point, dye);
                    previous = point;
                }
                triangle(center, previous, first, dye);
            }
        }
    }

    void studioPairedFins(const Fish &f, const StudioAnatomy &shape, double gain, double opening) {
        const int kind = f.type;
        double s = kind == 26 ? .175 : kind == 16 || kind == 20 ? .246 : .209;
        double reach = kind == 26 ? .180 : kind == 16 ? .136 : kind == 31 ? .065 : .105;
        const bool blue = kind == 20 || kind == 22 || kind == 28;
        const bool golden = kind == 19 || kind == 21 || kind == 27;
        int color = kind == 26 ? turquoise : kind == 31 ? glassGill : blue ? lagoon : golden ? amber : silver;
        if (kind == 50) {
            s = .239;
            reach = .154;
            color = scadFin;
        } else if (kind == 51) {
            s = .253;
            reach = .123;
            color = paleFin;
        }
        const auto sec = studioSection(shape, s / shape.bodyEnd);
        const double h = -.22 * sec.belly;
        for (int side = -1; side <= 1; side += 2) {
            const double stroke = sin(f.beat * 1.07 + .57 * side);
            const double span = .042 + reach * (.35 + .29 * stroke + .32 * opening);
            const int root = world(s, h, side * sec.width * .99, .64 * gain);
            const int a = world(s + .048 + .027 * stroke, h - reach * .44, side * (sec.width + span), .77 * gain);
            const int b = world(s + reach, h - reach * .64, side * (sec.width + span * .80), .76 * gain);
            const int c = world(s + reach + .045, h - reach * .25, side * (sec.width + span * .40), .54 * gain);
            const int d = world(s + .071, h + .012, side * sec.width * .99, .57 * gain);
            triangle<false,true>(root, a, b, color|finInk);
            triangle<false,true>(root, b, c, (kind == 26 ? coral : color)|finInk);
            triangle<false,true>(root, c, d, color|finInk);
            if (pelagic(kind)) {
                const int base = world(.31, -.094, .040 * side, .56 * gain);
                const int tip = world(.406, -.158 - .013 * stroke, .066 * side, .67 * gain);
                const int edge = world(.381, -.105, .042 * side, .57 * gain);
                triangle<false,true>(base, tip, edge, paleFin|finInk);
            }
            if (kind == 15 || kind == 18 || kind == 23 || kind == 31) {
                const double swing = sin(f.beat * .56 + side + (kind == 18 ? time * .8 : 0));
                if (kind == 31) {
                    const StudioRayPoint whisker[] = {
                        {.019, -.013, side * .024, .008},
                        {.007, -.081, side * .069, .008},
                        {.111, -.144, side * .111, .007},
                        {.268, -.158 + .023 * swing, side * .130, .005},
                        {.486, -.132 + .028 * swing, side * .147, .002}
                    };
                    studioRibbon(whisker, glassLine, gain * .77);
                } else {
                    const double start = kind == 15 ? .228 : kind == 18 ? .276 : .271;
                    const double length = kind == 15 ? .60 : kind == 18 ? .39 : .345;
                    const double y = kind == 15 ? -.171 : -.118;
                    const StudioRayPoint filament[] = {
                        {start, y, side * .033, .009},
                        {start + .033, -length * .65, side * .074, .013},
                        {start + .144 + .048 * swing, -length, side * .104, .008},
                        {start + .290 + .075 * swing, -length + .017 * swing, side * .089, .003}
                    };
                    const double value = gain * (kind == 18 ? .93 : .78);
                    studioRibbon(filament, kind == 23 ? whiteFin : pearl, value);
                }
            }
        }
    }

    void studioSecondaryFins(const Fish &f, const StudioAnatomy &shape, const FishLight& light, double gain, double opening) {
        switch (f.type) {
        case 12: case 29: case 30: {
            const StudioCrest adipose = {.650, .757, {{.689,.086},{.717,.103},{.742,.067}}, paleFin, whiteFin};
            studioSail(f, shape, adipose, 1, light, .78 * gain, opening);
            break;
        }
        case 23: {
            const StudioCrest second = {.434, .703, {{.507,.237},{.563,.396},{.658,.238}}, silver, inkSkin};
            studioSail(f, shape, second, 1, light, gain, opening);
            break;
        }
        case 25: {
            const double lean = .08 * sin(f.beat - .7);
            const StudioCrest flag = {.218, .410,
                {{.246,.229},{.271 + lean,.433},{.307 + lean,.404}}, paleFin, lilac};
            studioSail(f, shape, flag, 1, light, gain, opening);
            break;
        }
        case 26: {
            const StudioCrest second = {.424, .776, {{.494,.132},{.626,.187},{.737,.158}}, turquoise, jade};
            studioSail(f, shape, second, 1, light, gain, opening);
            break;
        }
        case 50: {
            const StudioCrest second = {.441, .753, {{.496,.145},{.563,.142},{.715,.076}}, scadFin, paleFin};
            studioSail(f, shape, second, 1, light, .84 * gain, opening);
            break;
        }
        default:
            break;
        }
    }

    void studioFish(const Fish &f) {
        slim = 1;
        const bool isPelagic = pelagic(f.type);
        if (!isPelagic && (f.type <= 10 || f.type > 31)) return;
        spectral = plainInk;
        const auto &shape = isPelagic ? pelagicBodies[f.type - 50] : studioBodies[f.type - 10];
        const auto &fins = isPelagic ? pelagicFins[f.type - 50] : studioFins[f.type - 10];
        const auto light = fishLight(f);
        const double incidence = abs(light.key.x * sideX[11] + light.key.y * sideY[11] + light.key.z * sideZ[11]);
        const double finGain = light.gain * (.85 + (.14 + .20 * light.sun) * incidence);
        const double opening = clip(f.spread);
        studioTail(f, shape, light, finGain, opening);
        studioSail(f, shape, fins.dorsalFin, 1, light, finGain, opening);
        studioSail(f, shape, fins.analFin, -1, light, finGain, opening);
        studioSecondaryFins(f, shape, light, finGain, opening);
        studioBody(f, shape, light);
        studioPairedFins(f, shape, finGain, opening);
        studioCheeks(f, shape, light.gain);
    }
