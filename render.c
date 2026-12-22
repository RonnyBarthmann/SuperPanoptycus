/* Darstellung: Texturen, Monster-Sprites, Heldenansicht, HUD.
 * (wird von game.c eingebunden) */

static int Tex_body[CLASS_COUNT][2], Tex_back[CLASS_COUNT], Tex_leg, Tex_chest[TIER_COUNT], Tex_handL, Tex_handR, Tex_wingL, Tex_wingR;
static int Tex_arrow, Tex_arcArrow, Tex_target;
static int Tex_autopilotOn, Tex_autopilotOff, Tex_tiled, Tex_fullscreen;
static int Tex_won, Tex_lost;
static int Tex_skillBG, Tex_skillActive, Tex_skill5, Tex_skillCircle, Tex_skillSpray, Tex_skillShotgun;
static int Tex_monster[MONSTER_TYPES];
static int Tex_glow;
static int CanvasBG, HeroBG, VoidBG;

/* Klassenfarben (Ring unter dem Helden, Namen in Listen) */
static const unsigned int CLASS_COLORS[CLASS_COUNT] = {
    0x9AA7B8, 0x5A8CFF, 0x57C257, 0xE0793A, 0x8E5BD0, 0x33B5A5, 0xF2D04D
};

/* ================================================================== */
/* Prozedurale Texturen                                               */
/* ================================================================== */

static int MakeGlowTexture(void) {
    int img = CreateImage(128, 128);
    DrawOutput(img);
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++) {
            double d = Dist(x, y, 63.5, 63.5) / 64.0;
            if (d >= 1.0) continue;
            double a = 1.0 - d; a = a * a * 255.0 * 1.2; if (a > 255) a = 255;
            Plot(x, y, RGBA(255, 255, 255, (int)a));
        }
    DrawOutput(0);
    return img;
}

static void MonsterDraw(int type) {
    switch (type) {
    case MONSTER_SLIME:
        IcCircle(64, 74, 46, 0x6FD36F); IcCircle(64, 62, 42, 0x6FD36F); IcCircle(46, 48, 9, 0xD8FFD8);
        IcCircle(48, 64, 8, 0xFFFFFF); IcCircle(80, 64, 8, 0xFFFFFF);
        if (icPass == 1) { IcCircle(50, 66, 4, 0x202020); IcCircle(82, 66, 4, 0x202020); IcRect(52, 86, 24, 4, 0x2E7A2E); }
        break;
    case MONSTER_BAT:
        IcCircle(24, 62, 22, 0x5A3A80); IcCircle(104, 62, 22, 0x5A3A80); IcCircle(12, 74, 12, 0x5A3A80); IcCircle(116, 74, 12, 0x5A3A80);
        IcCircle(64, 66, 30, 0x7A4BA8); IcCircle(50, 38, 9, 0x7A4BA8); IcCircle(78, 38, 9, 0x7A4BA8);
        IcCircle(54, 62, 6, 0xFF3030); IcCircle(74, 62, 6, 0xFF3030);
        IcRect(55, 80, 5, 10, 0xFFFFFF); IcRect(69, 80, 5, 10, 0xFFFFFF);
        break;
    case MONSTER_BRUTE:
        IcCircle(12, 86, 17, 0x8C7258); IcCircle(116, 86, 17, 0x8C7258);
        IcCircle(64, 64, 54, 0xA38C74); IcRect(34, 40, 60, 11, 0x5A4632);
        IcCircle(48, 62, 6, 0xFFFFFF); IcCircle(80, 62, 6, 0xFFFFFF);
        if (icPass == 1) { IcCircle(48, 63, 3, 0xC02020); IcCircle(80, 63, 3, 0xC02020); }
        IcRect(40, 88, 9, 18, 0xFFF3D8); IcRect(79, 88, 9, 18, 0xFFF3D8);
        break;
    case MONSTER_SPITTER:
        IcLine(40, 32, 30, 10, 3, 0xA6B04A); IcLine(88, 32, 98, 10, 3, 0xA6B04A);
        IcCircle(30, 10, 9, 0xFFFFFF); IcCircle(98, 10, 9, 0xFFFFFF);
        IcCircle(64, 68, 50, 0xA6B04A); IcCircle(64, 80, 17, 0x301810); IcCircle(64, 86, 8, 0xE04060);
        if (icPass == 1) { IcCircle(30, 11, 4, 0x101010); IcCircle(98, 11, 4, 0x101010); }
        IcCircle(46, 56, 6, 0xE8F0A0); IcCircle(82, 54, 5, 0xE8F0A0);
        break;
    }
}

static void InitMonsterTextures(void) {
    Tex_monster[MONSTER_NULL] = 0;
    Tex_monster[MONSTER_HUMAN] = GenHumanMonster();
    icN = 128;
    for (int t = MONSTER_SLIME; t < MONSTER_TYPES; t++) {
        for (int i = 0; i < 128 * 128; i++) icBuf[i] = 0;
        for (icPass = 0; icPass < 2; icPass++) MonsterDraw(t);
        Tex_monster[t] = CreateImage(128, 128);
        DrawOutput(Tex_monster[t]);
        for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) if (icBuf[y * 128 + x]) Plot(x, y, icBuf[y * 128 + x]);
    }
    icN = IC_SIZE;
    DrawOutput(0);
}

static int FlatTexture(unsigned int rgb, int alpha) {
    unsigned int px[4]; for (int i = 0; i < 4; i++) px[i] = rgb | ((unsigned int)alpha << 24);
    return CreateImageFromPixels(2, 2, px);
}

/* Alle Grafiken entstehen zur Laufzeit (gfx.c) */
static int LoadTextures(void) {
    for (int c = 0; c < CLASS_COUNT; c++) {
        Tex_body[c][0] = GenHeroSide(c, 0, 0); Tex_body[c][1] = GenHeroSide(c, 0, 1); Tex_back[c] = GenHeroSide(c, 1, 0);
    }
    Tex_leg = GenLeg();
    for (int t = 0; t < TIER_COUNT; t++) { unsigned int tc = t == TIER_NORMAL ? 0xC8B070 : TierColor(t); Tex_chest[t] = GenChest(GC((tc >> 16) & 255, (tc >> 8) & 255, tc & 255)); }
    Tex_handL = GenHand(0); Tex_handR = GenHand(1);
    Tex_wingL = GenWing(0); Tex_wingR = GenWing(1);
    Tex_arrow = GenArrow(); Tex_arcArrow = GenArcArrow(); Tex_target = GenTarget();
    Tex_autopilotOn = GenAutopilot(1); Tex_autopilotOff = GenAutopilot(0);
    Tex_tiled = GenTiled(0); Tex_fullscreen = GenTiled(1);
    Tex_won = FlatTexture(GC(0, 255, 0), 85); Tex_lost = FlatTexture(GC(255, 0, 0), 85);
    VoidBG = FlatTexture(GC(0, 0, 0), 255); CanvasBG = FlatTexture(GC(255, 199, 153), 255); HeroBG = GenHeroBG();
    {   /* Fertigkeiten-Hintergrund: halbtransparentes Weiß mit schwarzem Rahmen */
        Gfx g = GfxNew(256, 256); GfxFill(&g, GC(255, 255, 255), 128);
        for (int i = 0; i < 256; i++) for (int t = 0; t < 8; t++) { g.px[t * 256 + i] = g.px[(255 - t) * 256 + i] = g.px[i * 256 + t] = g.px[i * 256 + 255 - t] = 0xFF000000u; }
        Tex_skillBG = GfxToImage(&g);
    }
    Tex_skillActive = FlatTexture(GC(255, 0, 0), 85);
    Tex_skill5 = GenSkill(0); Tex_skillCircle = GenSkill(1); Tex_skillSpray = GenSkill(2); Tex_skillShotgun = GenSkill(3);
    if (!UiInitFont()) { fprintf(stderr, "Schrift konnte nicht erzeugt werden\n"); return 0; }
    UiInitIcons();
    InitMonsterTextures();
    Tex_glow = MakeGlowTexture();
    InitFxTextures();
    return 1;
}

/* ================================================================== */
/* Zeichen-Helfer                                                     */
/* ================================================================== */

static void DrawSprite(int img, double x, double y, double angle, double s) {
    DrawImageRotated(img, (int)(x * scale), (int)(y * scale), angle, s * scale);
}
static void DrawSpriteTint(int img, double x, double y, double angle, double s, unsigned int rgb, int alpha) {
    DrawImageRotatedTint(img, (int)(x * scale), (int)(y * scale), angle, s * scale, RGBA((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, alpha));
}
/* Screen-Blending-Helfer (Mittelpunkt, Größe, Drehung, Farbe 0xRRGGBB, Stärke 0..1) */
static void DrawScreenFx(int tex, double x, double y, double w, double h, double angle, unsigned int rgb, double power) {
    if (power <= 0 || tex <= 0) return;
    if (power > 1) power = 1;
    DrawImageScreen(tex, x * scale, y * scale, w * scale, h * scale, angle, RGBA((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, (int)(power * 255)));
}
/* weiches Leuchten; alpha 0..255 wie bisher */
static void DrawGlow(double x, double y, double radius, unsigned int rgb, int alpha) {
    DrawScreenFx(Fx_glow, x, y, radius * 2, radius * 2, 0, rgb, alpha / 255.0);
}

/* ================================================================== */
/* Welt                                                               */
/* ================================================================== */

static void DrawMonster(int in, int mi, double cx, double cy) {
    Monster *m = &instances[in].mon[mi];
    if (!m->alive) return;
    double sx = gVX + m->x - cx, sy = gVY + m->y - cy;
    if (sx < -200 || sx > gVW + 200 || sy < -200 || sy > gVH + 200) return;
    double r = m->radius;
    if (m->type != MONSTER_BAT) sy += r * 0.14;                    /* steht auf dem Boden */
    if (m->tier >= TIER_MAGIC) {              /* Schimmer in der Tier-Farbe (Boss rot, legendär rosa) */
        double pulse = 0.88 + 0.12 * sin(engineStep * 0.12 + mi);
        static const double gr[TIER_COUNT]  = { 0, 2.4, 2.6, 2.9, 3.3, 3.5 };
        static const int    ga[TIER_COUNT]  = { 0, 210, 230, 245, 255, 255 };
        DrawGlow(sx, sy, r * gr[m->tier] * pulse, TierColor(m->tier), ga[m->tier]);          /* äußerer Schimmer */
        DrawGlow(sx, sy, r * 1.5 * pulse, TierColor(m->tier), 255);                          /* kräftiger Kern */
    }
    int tex = Tex_monster[m->type];
    if (tex) {
        if (m->hitFlash > 0) DrawSpriteTint(tex, sx, sy, 0, r / 64.0, 0xFF8080, 255);
        else DrawSprite(tex, sx, sy, m->type == MONSTER_BAT ? sin(engineStep * 0.35 + mi) * 14 : sin(engineStep * 0.08 + mi) * 4, r / 64.0);
    }
    /* Lebensbalken */
    double frac = m->hp / m->hpMax;
    if (m->role == ROLE_BOSS) {
        UiBar(sx - 150, sy - r - 40, 300, 22, frac, 0xC03030);
    } else {
        double w = r * 2 + 14 > 60 ? r * 2 + 14 : 60;
        UiBar(sx - w / 2, sy - r - 18, w, 8, frac, 0xC03030);
    }
}

static void DrawChests(int in, double cx, double cy) {
    const Instance *I = &instances[in];
    for (int i = 0; i < I->nChest; i++) {
        const MapChest *c = &I->chest[i];
        if (c->taken) continue;
        double sx = gVX + c->x - cx, sy = gVY + c->y - cy;
        if (sx < -80 || sx > gVW + 80 || sy < -80 || sy > gVH + 80) continue;
        if (c->tier >= TIER_MAGIC) DrawGlow(sx, sy - 18, 56 + c->tier * 8 + 6 * sin(engineStep * 0.1 + i), TierColor(c->tier), 190);
        DrawSprite(Tex_chest[c->tier], sx, sy - 29, 0, 0.6);       /* Texturboden (y = 112) liegt auf dem Boden */
    }
}

static void DrawProjectiles(int in, double cx, double cy) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *p = &projectiles[i];
        if (!p->valid || p->inst != in) continue;
        double sx = gVX + p->x - cx, sy = gVY + p->y - cy;
        if (sx < -50 || sx > gVW + 50 || sy < -50 || sy > gVH + 50) continue;
        switch (p->visual) {
        case PROJ_ARROW:  DrawSprite(Tex_arrow, sx, sy, p->angle, 0.5); break;
        case PROJ_ARCANE: DrawGlow(sx, sy, 30, 0xA060FF, 200); DrawSprite(Tex_arcArrow, sx, sy, p->angle, 0.5); break;
        case PROJ_DAGGER: DrawSpriteTint(Tex_arrow, sx, sy, p->angle, 0.5, 0x606070, 255); break;
        case PROJ_HOLY:   DrawGlow(sx, sy, 26, 0xFFF0A0, 230); DrawSpriteTint(Tex_arcArrow, sx, sy, p->angle, 0.5, 0xFFE060, 255); break;
        case PROJ_VENOM:  DrawGlow(sx, sy, 24, 0x50FF30, 170); DrawSpriteTint(Tex_arrow, sx, sy, p->angle, 0.5, 0x60E040, 255); break;
        default:          DrawGlow(sx, sy, 22, 0xFF3030, 230); break;     /* PROJ_ENEMY */
        }
    }
}

/* Effekte: Texturen mit Screen-Blending (siehe fx.c). Textur-Zeichenrichtung: 0 Grad = oben (wie Dir()). */
static void DrawFxBoltSeg(double x1, double y1, double x2, double y2, unsigned rgb, double power, double thick) {
    double len = hypot(x2 - x1, y2 - y1);
    if (len < 1) return;
    double ang = atan2(y2 - y1, x2 - x1) * 180.0 / M_PIMALDAUMEN;
    DrawScreenFx(Fx_bolt, (x1 + x2) / 2, (y1 + y2) / 2, len + 16, thick, ang, rgb, power);
    DrawScreenFx(Fx_bolt, (x1 + x2) / 2, (y1 + y2) / 2, len + 10, thick * 0.4, ang, 0xFFFFFF, power);
}

static void DrawEffects(int in, double cx, double cy) {
    for (int i = 0; i < MAX_FX; i++) {
        Effect *e = &fxs[i];
        if (!e->used || e->inst != in) continue;
        double f = (double)e->life / e->maxLife, t = 1.0 - f;
        double sx = gVX + e->x - cx, sy = gVY + e->y - cy;
        double fadeIn = fmin(1.0, t * 6.0);
        switch (e->kind) {
        case FX_BOLT: {
            double x2 = gVX + e->x2 - cx, y2 = gVY + e->y2 - cy;
            double dx = x2 - sx, dy = y2 - sy, len = hypot(dx, dy);
            if (len < 1) break;
            double nx = -dy / len, ny = dx / len, px = sx, py = sy;
            int n = (int)(len / 40) + 2; if (n > 14) n = 14;
            for (int k = 1; k <= n; k++) {
                double u = (double)k / n, j = k == n ? 0 : Rnd(26) - 13;
                double qx = sx + dx * u + nx * j, qy = sy + dy * u + ny * j;
                DrawFxBoltSeg(px, py, qx, qy, e->color, f, 30);
                px = qx; py = qy;
            }
            DrawGlow(sx, sy, 38, e->color, (int)(200 * f)); DrawGlow(x2, y2, 46, e->color, (int)(230 * f));
            break; }
        case FX_RING: {                                          /* Druckwelle */
            double r = e->r * (1.0 - 0.3 * f);
            DrawScreenFx(Fx_ring, sx, sy, r * 2.5, r * 2.5, 0, e->color, f);
            DrawScreenFx(Fx_glow, sx, sy, r * 2.0, r * 2.0, 0, e->color, 0.25 * f);
            break; }
        case FX_CIRCLE: {                                        /* Magic Circle */
            double w = e->r * 2.15, p = fadeIn * fmin(1.0, f * 2.2);
            DrawScreenFx(Fx_circle, sx, sy, w, w, t * 140.0, e->color, p);
            DrawScreenFx(Fx_circle, sx, sy, w * 0.72, w * 0.72, -t * 220.0, e->color, p * 0.55);
            DrawScreenFx(Fx_glow, sx, sy, w * 0.9, w * 0.9, 0, e->color, 0.35 * p);
            DrawScreenFx(Fx_ring, sx, sy, e->r * (1.2 + 0.8 * t), e->r * (1.2 + 0.8 * t), 0, e->color, 0.6 * f);
            break; }
        case FX_FLASH: {
            double r = e->r * (1.3 - 0.3 * f);
            DrawScreenFx(Fx_glow, sx, sy, r * 2, r * 2, 0, e->color, f);
            DrawScreenFx(Fx_star, sx, sy, r * 2.6, r * 2.6, t * 50.0, 0xFFFFFF, 0.8 * f);
            break; }
        case FX_CONE: {                                          /* Hieb (Halbmond), bei breitem Kegel mehrfach */
            double span = e->y2, ang = e->x2 + (0.5 - f) * fmin(span, 120) * 0.5;
            int copies = span > 130 ? 2 : 1;
            for (int k = 0; k < copies; k++) {
                double off = copies == 1 ? 0 : (k ? 1 : -1) * (span - 120) / 2;
                double w = e->r * 2.4;
                DrawScreenFx(Fx_slash, sx, sy, w, w, ang + off, e->color, f);
                DrawScreenFx(Fx_slash, sx, sy, w * 0.9, w * 0.9, ang + off - 4, 0xFFFFFF, 0.6 * f);
            }
            break; }
        case FX_CLOUD: {                                         /* Giftwolke */
            double w = e->r * 2.3, p = fmin(1.0, t * 5.0) * fmin(1.0, f * 2.5) * 0.85;
            DrawScreenFx(Fx_cloud, sx, sy, w, w, t * 40.0, e->color, p);
            DrawScreenFx(Fx_cloud, sx, sy, w * 0.8, w * 0.8, -t * 70.0 + 90, e->color, p * 0.7);
            DrawScreenFx(Fx_ring, sx, sy, e->r * 2.4, e->r * 2.4, 0, e->color, 0.4 * f);
            break; }
        case FX_STRIKE: {                                        /* Einschlag: Lichtstrahl von oben, dann Aufprall */
            double beam = t < 0.4 ? t / 0.4 : 1.0, hit = t < 0.3 ? 0 : (t - 0.3) / 0.7;
            double bh = 460;
            if (t < 0.6) DrawScreenFx(Fx_pillar, sx, sy - bh / 2 * beam, 74 * (1.2 - t), bh * beam, 0, e->color, 1.0 - t * 0.6);
            if (t >= 0.3) {
                DrawScreenFx(Fx_glow, sx, sy, e->r * 2.4 * (0.6 + hit * 0.6), e->r * 2.4 * (0.6 + hit * 0.6), 0, e->color, 1.0 - hit);
                DrawScreenFx(Fx_ring, sx, sy, e->r * 2.8 * (0.4 + hit), e->r * 2.8 * (0.4 + hit), 0, e->color, 1.0 - hit);
                DrawScreenFx(Fx_star, sx, sy, e->r * 1.6, e->r * 1.6, hit * 40, 0xFFFFFF, 0.9 * (1.0 - hit));
            }
            break; }
        case FX_HEAL: {                                          /* aufsteigende Kreuze */
            DrawScreenFx(Fx_glow, sx, sy, e->r * 3, e->r * 3, 0, e->color, 0.55 * f);
            DrawScreenFx(Fx_aura, sx, sy, e->r * 2.6 * (0.7 + 0.5 * t), e->r * 2.6 * (0.7 + 0.5 * t), 0, e->color, 0.8 * f);
            for (int k = 0; k < 4; k++) {
                double ph = fmod(t * 1.0 + k * 0.25, 1.0), x = sx + sin(k * 2.1 + t * 5) * e->r * 0.8, y = sy + e->r * 0.4 - ph * e->r * 2.0;
                DrawScreenFx(Fx_cross, x, y, 34, 34, 0, e->color, f * (1.0 - ph) * 1.2);
            }
            break; }
        case FX_AURA: {                                          /* Aufwertung: Ring dehnt sich, Funken steigen */
            double s = e->r * 2.2 * (0.55 + 0.9 * t);
            DrawScreenFx(Fx_aura, sx, sy, s, s, t * 90, e->color, f);
            DrawScreenFx(Fx_glow, sx, sy, e->r * 2.2, e->r * 2.2, 0, e->color, 0.45 * f);
            for (int k = 0; k < 6; k++) { double a = k * 1.047 + t * 3, rr = e->r * (0.5 + 0.7 * t); DrawScreenFx(Fx_ember, sx + cos(a) * rr, sy + sin(a) * rr - t * 30, 22, 22, 0, e->color, f); }
            break; }
        case FX_STREAK: {                                        /* Sturmspur */
            double x2 = gVX + e->x2 - cx, y2 = gVY + e->y2 - cy, len = hypot(x2 - sx, y2 - sy);
            if (len < 1) break;
            double ang = atan2(y2 - sy, x2 - sx) * 180.0 / M_PIMALDAUMEN;
            DrawScreenFx(Fx_streak, (sx + x2) / 2, (sy + y2) / 2, len + 70, 90 * (0.4 + 0.6 * f), ang, e->color, f);
            DrawScreenFx(Fx_glow, x2, y2, 90, 90, 0, e->color, 0.6 * f);
            break; }
        }
    }
}

static void DrawFloatTexts(int in, double cx, double cy) {
    if (cfg.floating_text == 0) return;
    for (int i = 0; i < MAX_FLOATTEXT; i++) {
        FloatText *f = &floatTexts[i];
        if (f->life <= 0 || f->inst != in) continue;
        char b[24]; FormatNumber(f->value, b, sizeof b);
        double sx = gVX + f->x - cx, sy = gVY + f->y - cy;
        double size = f->kind == 2 ? 36 : 26;
        UiTextC(sx + 1, sy + 1, size, 0x000000, b);
        UiTextC(sx, sy, size, (unsigned)f->color, b);
    }
}

static const char *HeroWingsTier(const Hero *H) { return ICAT(&H->equip[EQ_WINGS]) == CAT_WINGS ? TierName(ITIER(&H->equip[EQ_WINGS])) : NULL; }

/* klettert der Held gerade an Leiter oder Seil? */
static int HeroClimbing(const Hero *H, int h) {
    if (H->stage < 0 || H->inst < 0) return 0;
    if (gMov[h].type == MV_CLIMB) return 1;
    int x = (int)H->x, y = (int)(H->y + HERO_HH - 1);
    int t = MapgenTileAt(x, y), below = MapgenTileAt(x, y + MG_TILE);
    return (t == MT_LADDER || t == MT_ROPE) && below != MT_SOLID && below != MT_PLATFORM;
}

/* Figur des Helden (Seitenansicht) mit der Körpermitte bei (x0, y0) in logischen Koordinaten; fade < 1: durchscheinend */
static void DrawHeroFigureFade(int h, double x0, double y0, double fade) {
    Hero *H = &heroes[h];
    int dead = H->hp <= 0;
    int alpha = (int)((dead ? 110 : 255) * fade);
    int cls = H->class % CLASS_COUNT;
    int climb = HeroClimbing(H, h), air = MoverAirborne(&gMov[h]);
    int left = sin(H->angle * 3.14159265358979 / 180.0) < -0.001;
    double f = left ? -1 : 1;                                        /* Blickrichtung */
    double phase = H->walkCycle / 6.0;
    double step = H->walking && !air ? sin(phase) : 0;
    double bob = H->walking && !air && !climb ? -fabs(cos(phase)) * 3 : 0;
    /* Ring in Klassenfarbe */
    DrawGlow(x0, y0, 70, CLASS_COLORS[cls], (int)((dead ? 60 : 140) * fade));
    /* Flügel nur mit ausgerüsteten Flügeln, getönt in der Tier-Farbe */
    if (HeroWingsTier(H)) {
        unsigned int wc = TierColor(ITIER(&H->equip[EQ_WINGS]));
        double flap = (air ? sin(engineStep * 0.4) * 24 : sin(engineStep * 0.05) * 6);
        if (climb) {
            DrawSpriteTint(Tex_wingL, x0 - 24, y0 - 4, -flap, 0.34, wc, alpha);
            DrawSpriteTint(Tex_wingR, x0 + 24, y0 - 4, flap, 0.34, wc, alpha);
        } else DrawSpriteTint(left ? Tex_wingR : Tex_wingL, x0 - f * 22, y0 - 4 + bob, -f * flap, 0.38, wc, alpha);
    }
    /* Beine */
    double la = step * 32, lb = -step * 32;
    if (air) { la = 40 * f; lb = -20 * f; }
    if (climb) { la = 0; lb = 0; }
    DrawSpriteTint(Tex_leg, x0 - 7, y0 + 14 + (climb ? step * 5 : 0), la, 0.5, 0xB0B0B0, alpha);
    DrawSpriteTint(Tex_leg, x0 + 7, y0 + 14 - (climb ? step * 5 : 0), lb, 0.5, 0xFFFFFF, alpha);
    if (climb) {                                                     /* Rückenansicht, Hände an der Leiter */
        DrawSpriteTint(Tex_back[cls], x0, y0, 0, 0.5, 0xFFFFFF, alpha);
        DrawSpriteTint(Tex_handL, x0 - 24, y0 - 20 + step * 12, 0, 0.4, 0xFFFFFF, alpha);
        DrawSpriteTint(Tex_handR, x0 + 24, y0 - 20 - step * 12, 0, 0.4, 0xFFFFFF, alpha);
    } else {
        /* hintere Hand mit Nebenhand-Gegenstand */
        double bx = x0 - f * (12 + step * 9), by = y0 + 12 + bob;
        if (ICAT(&H->equip[EQ_OFFHAND]) == CAT_OFFHAND)
            DrawImageRotatedTint(UiIcon[OFFHAND_ICON[cls]], (int)(bx * scale), (int)((by - 6) * scale), 0, 1.1 * scale, RGBA(255, 255, 255, alpha));
        DrawSpriteTint(Tex_body[cls][left], x0, y0 + bob, 0, 0.5, 0xFFFFFF, alpha);
        /* vordere Hand mit Waffe */
        double swing = 0, thrust = 0;
        if (H->attacking && H->attackTotal > 0) {                    /* Schlag-/Stoß-Animation */
            double t = (double)H->attackCycle / H->attackTotal;
            swing = sin(t * M_PIMALDAUMEN) * 60; thrust = sin(t * M_PIMALDAUMEN) * 20;
        }
        double hx = x0 + f * (18 + step * 9 + thrust), hy = y0 + 14 + bob - thrust * 0.3;
        DrawImageRotatedTint(UiIcon[WEAPON_ICON[cls]], (int)((hx + f * 9) * scale), (int)((hy - 9) * scale), f * (35 + swing), 1.15 * scale, RGBA(255, 255, 255, alpha));
        DrawSpriteTint(left ? Tex_handL : Tex_handR, hx, hy, f * 90, 0.36, 0xFFFFFF, alpha);
    }
    /* Buff-Anzeige: Auren, überlagern sich per Screen-Blending */
    {
        static const unsigned col[4] = { 0x60E060, 0x80C0FF, 0xFF6040, 0xFFE040 };      /* BUFF_SPEED, ARMOR, ATTACK, ATKSPEED */
        static const double rad[4] = { 94, 70, 78, 86 };
        for (int b = 0; b < 4; b++) {
            if (H->buffF[b] <= 0) continue;
            double pulse = (0.65 + 0.3 * sin(engineStep * 0.12 + b * 1.7)) * fade;
            DrawScreenFx(Fx_aura, x0, y0, rad[b] * 2, rad[b] * 2, engineStep * (b + 1) * 0.7, col[b], pulse);
            DrawScreenFx(Fx_glow, x0, y0, rad[b] * 1.6, rad[b] * 1.6, 0, col[b], 0.22 * fade);
        }
    }
}
static void DrawHeroFigureAt(int h, double x0, double y0) { DrawHeroFigureFade(h, x0, y0, 1.0); }

static void DrawHeroFigure(int h) { DrawHeroFigureAt(h, gVX, gVY); }

/* ================================================================== */
/* HUD                                                                */
/* ================================================================== */

static const int KEY_LETTER[4] = { 'Q', 'W', 'E', 'R' };

/* HUD-Layout. u = Vergrößerung (1 = Vollbild, 2 = Kachelansicht) */
typedef struct { double size, gap, skillX, skillY, potX, potY, stripY, stripH; } HudLayout;
static HudLayout HudGet(double u) {
    HudLayout L;
    L.size = 80 * u; L.gap = 14 * u;
    L.stripH = 44 * u; L.stripY = 1080 - L.stripH - 4;
    L.skillY = L.stripY - L.size - 8 * u;
    L.potY = L.skillY;
    double potW = 3 * L.size + 2 * L.gap, skillW = 4 * L.size + 3 * L.gap;
    L.potX = 1900 - potW;
    L.skillX = 960 - skillW / 2;
    if (L.skillX + skillW > L.potX - 20) L.skillX = L.potX - 20 - skillW;
    return L;
}

static void DrawSkillSlot(int h, int slot, double x, double y, double size, double u) {
    Hero *H = &heroes[h];
    int id = H->skillSlots[slot];
    DrawImageScaled(Tex_skillBG, x, y, size, size);
    if (id >= 0) {
        const SkillDef *sk = &SkillDefs[id];
        int tex = Tex_skillIcon[id];
        if (tex) DrawImageScaled(tex, x + size * 0.04, y + size * 0.04, size * 0.92, size * 0.92);
        else {
            char buf[32]; snprintf(buf, sizeof buf, "%s", sk->name);
            char *sp = strchr(buf, ' ');
            if (sp) { *sp = 0; UiTextC(x + size / 2, y + size * 0.22, 15 * u, COL_INK, buf); UiTextC(x + size / 2, y + size * 0.46, 15 * u, COL_INK, sk->name + (sp - buf) + 1); }
            else UiTextC(x + size / 2, y + size * 0.32, 15 * u, COL_INK, buf);
        }
        if (H->skillCd[slot] > 0) {
            double f = (double)H->skillCd[slot] / (sk->cd > 0 ? sk->cd : 1); if (f > 1) f = 1;
            UiFillA(x, y, size, size * f, 0x000000, 150);
        } else if (H->mana < SkillManaCost(h, sk)) UiFillA(x, y, size, size, 0x2040A0, 110);
        if (H->skilling && H->skillActive == id) DrawImageScaled(Tex_skillActive, x, y, size, size);
        char b[16]; snprintf(b, sizeof b, "%d", SkillManaCost(h, sk));
        UiTextR(x + size - 4 * u, y + size - 22 * u, 14 * u, 0x1030A0, b);
    }
    { char kb[2] = { "QWER"[slot & 3], 0 }; UiText(x + size * 0.70, y + size * 0.62, 30 * u, 0x000000, kb); }
}

/* Schriftrollen-Symbole: nur aktive (onlyActive) oder alle (inaktive ausgegraut); mit Tooltip und Restzeit.
 * rightAlign: x ist die rechte Kante, sonst die linke. */
static void DrawScrollIcons(double x, double y, double size, int onlyActive, int rightAlign) {
    long long now = (long long)time(NULL);
    int shown = 0;
    for (int k = 0; k < SCR_COUNT; k++) if (!onlyActive || ScrollActive(k)) shown++;
    double gap = size * 0.12, x0 = rightAlign ? x - shown * (size + gap) + gap : x;
    int i = 0;
    for (int k = 0; k < SCR_COUNT; k++) {
        int act = ScrollActive(k);
        if (onlyActive && !act) continue;
        double sx = x0 + i++ * (size + gap);
        UiFill(sx - 2, y - 2, size + 4, size + 4, COL_INK);
        UiFill(sx, y, size, size, act ? 0xF3D9B1 : 0x706860);
        DrawImageScaled(UiIcon[IC_SCROLL + k], (int)(sx + size * 0.06), (int)(y + size * 0.06), (int)(size * 0.88), (int)(size * 0.88));
        if (!act) UiFillA(sx, y, size, size, 0x303030, 150);
        char rest[24] = "";
        if (act) { long long r = player.scrollUntil[k] - now; snprintf(rest, sizeof rest, "%lld:%02lld h", r / 3600, (r / 60) % 60); { double tw = UiTextWidth(rest, size * 0.30), cx = sx + size / 2; if (cx + tw / 2 > renderWidth - 4) cx = renderWidth - 4 - tw / 2; if (cx - tw / 2 < 4) cx = 4 + tw / 2; UiTextC(cx, y + size + 2, size * 0.30, COL_INK, rest); } }
        if (UiHover(sx, y, size, size)) {
            static const char *EFF[SCR_COUNT] = { "Kistenchance x2", "doppelte Erfahrung", "bessere Seltenheit von Kisten", "doppeltes Gold" };
            if (act) snprintf(uiTipStr, sizeof uiTipStr, "%s: %s, noch %s", ScrollName(k), EFF[k], rest);
            else snprintf(uiTipStr, sizeof uiTipStr, "%s: nicht aktiv (%s)", ScrollName(k), EFF[k]);
        }
    }
}

static void DrawHud(int h, double u) {
    Hero *H = &heroes[h];
    char a[32], b[32], line[80];
    /* links oben: Name, Level, Leben, Mana, Erfahrung */
    UiFillA(14, 14, 372 * u * 0.9 + 20, 150 * u * 0.9 + 6, 0xF3D9B1, 215);
    UiFrame(14, 14, 372 * u * 0.9 + 20, 150 * u * 0.9 + 6, 3, COL_INK);
    snprintf(line, sizeof line, "%s   Lv %d", H->name, H->level);
    UiText(26, 20, 28 * u * 0.9, CLASS_COLORS[H->class] == 0 ? COL_INK : COL_INK, line);
    double bw = 340 * u * 0.9;
    UiBar(28, 20 + 38 * u * 0.9, bw, 30 * u * 0.9, H->hp / H->hpMax, 0xD04040);
    FormatNumber(H->hp, a, sizeof a); FormatNumber(H->hpMax, b, sizeof b); snprintf(line, sizeof line, "%s / %s", a, b);
    UiTextC(28 + bw / 2, 20 + 38 * u * 0.9 + 1, 22 * u * 0.9, 0xFFFFFF, line);
    UiBar(28, 20 + 78 * u * 0.9, bw, 26 * u * 0.9, H->mana / H->manaMax, 0x3A6FE0);
    FormatNumber(H->mana, a, sizeof a); FormatNumber(H->manaMax, b, sizeof b); snprintf(line, sizeof line, "%s / %s", a, b);
    UiTextC(28 + bw / 2, 20 + 78 * u * 0.9, 20 * u * 0.9, 0xFFFFFF, line);
    double need = XpNeeded(H->level);
    UiBar(28, 20 + 114 * u * 0.9, bw, 12 * u * 0.9, H->level >= HERO_MAX_LEVEL ? 1.0 : H->xp / need, 0xD9A400);
    Instance *I = H->inst >= 0 ? &instances[H->inst] : NULL;
    if (I) UiText(26, 20 + 130 * u * 0.9, 20 * u * 0.9, COL_INK, Stages[I->stage].name);

    /* Aktive Schriftrollen: rechts neben der Leben/Mana-Box (nur im Vollbild; im Raster stehen alle vier unten rechts) */
    if (u <= 1) DrawScrollIcons(14 + 372 * u * 0.9 + 20 + 14, 20, 56 * u * 0.9, 1, 0);

    /* rechts oben: Autopilot-Anzeige (+ Kachel-Symbol im Vollbild) */
    double sz = 80 * (u > 1 ? 1.4 : 1);
    DrawImageScaled(H->autopilotEnabled ? Tex_autopilotOn : Tex_autopilotOff, 1900 - sz, 20, sz, sz);
    if (u <= 1) {
        DrawImageScaled(Tex_tiled, 1900 - 2 * sz - 20, 20, sz, sz);
        UiButtonEx(1900 - 3 * sz - 40, 20, sz, sz, "Menü", 1, COL_PARCH_D);
    }

    /* unten: Skills, Tränke, Kisten */
    HudLayout L = HudGet(u);
    for (int s = 0; s < 4; s++) DrawSkillSlot(h, s, L.skillX + s * (L.size + L.gap), L.skillY, L.size, u);
    for (int s = 0; s < 3; s++) {
        double x = L.potX + s * (L.size + L.gap);
        Item *p = &H->equip[EQ_POT1 + s];
        UiItemIcon(x, L.skillY, L.size, p);
        char k[12]; snprintf(k, sizeof k, "%d", s + 1);
        UiText(x + 4 * u, L.skillY + 2 * u, 22 * u, 0x000000, k);
        /* Trank mit Dauerwirkung: Restdauer als Balken + Sekunden, solange der Buff läuft */
        if (!ItemIsEmpty(p) && ICAT(p) == CAT_POTION && (IKIND(p) == POT_SPEED || IKIND(p) == POT_ARMOR || IKIND(p) == POT_ATKSPEED)) {
            int b = IKIND(p) == POT_SPEED ? BUFF_SPEED : IKIND(p) == POT_ARMOR ? BUFF_ARMOR : BUFF_ATKSPEED;
            if (H->buffF[b] > 0) {
                int mx = PotionDurationFrames(ITIER(p)); if (mx < H->buffF[b]) mx = H->buffF[b];
                double f = (double)H->buffF[b] / mx;
                UiFillA(x, L.skillY, L.size, L.size * (1.0 - f), 0x000000, 120);      /* abgelaufener Teil dunkel von oben */
                UiFill(x + 2, L.skillY + L.size - 9 * u, L.size - 4, 7 * u, 0x302820);
                UiFill(x + 2, L.skillY + L.size - 9 * u, (L.size - 4) * f, 7 * u, 0xFFD040);
                snprintf(k, sizeof k, "%d", (H->buffF[b] + 59) / 60);
                UiTextC(x + L.size / 2, L.skillY + L.size * 0.30, 30 * u, 0xFFFFFF, k);
            }
        }
    }
    /* Kisten-Leiste */
    UiFillA(0, L.stripY - 2, 1920, L.stripH + 6, 0x2B2118, 200);
    double bx = 20;
    for (int t = 0; t < TIER_COUNT; t++) {
        double bsz = L.stripH - 6;
        UiFill(bx - 2, L.stripY + 1, bsz + 4, bsz + 4, TierColorDark(t));
        UiFill(bx, L.stripY + 3, bsz, bsz, (H->chestMask >> t) & 1 ? TierColor(t) : 0x6E675F);
        DrawImageScaled(UiIcon[IC_CHESTBOX], bx + bsz * 0.08, L.stripY + 3 + bsz * 0.08, bsz * 0.84, bsz * 0.84);
        snprintf(line, sizeof line, "%d", H->chests[t]);
        UiTextR(bx + bsz - 2, L.stripY + 3 + bsz - 20 * u, 20 * u, 0x000000, line);
        bx += bsz + 14 * u;
    }
    snprintf(line, sizeof line, "Kisten %d / %d", HeroChestTotal(h), H->capacity);
    UiText(bx + 10, L.stripY + 6 * u, 26 * u, HeroChestTotal(h) >= H->capacity ? 0xFF7070 : 0xFFE9CC, line);
    if (u <= 1) UiTextR(1900, L.stripY + 8, 22, 0xFFE9CC, "Klick = einsammeln (F) - Stufe anklicken = sammeln an/aus");
}

/* ================================================================== */
/* Heldenansicht                                                      */
/* ================================================================== */

/* u = HUD-Vergrößerung (1 = Vollbild, 2 = 2x2-Kachel); u <= 0: Mini-Ansicht (4x4-Kachel) ohne HUD und Schadenszahlen */
static void DrawHeroView(int canvas, int h, double u) {
    Hero *H = &heroes[h];
    DrawOutput(canvas);
    if (H->stage < 0 || H->inst < 0) {          /* im Lager */
        DrawImageScaled(HeroBG, 0, 0, 1920, 1080);
        UiTextC(960, 440, 52 * (u > 1 ? 1.2 : 1), 0xFFE9CC, H->name);
        UiTextC(960, 520, 34 * (u > 1 ? 1.2 : 1), 0xFFE9CC, "Dieser Held ist im Lager.");
        UiTextC(960, 570, 30 * (u > 1 ? 1.2 : 1), 0xFFC89A, "Menü > Karten: Karte für ihn wählen");
        return;
    }
    int in = H->inst;
    DrawMap(H->x, H->y);
    DrawChests(in, H->x, H->y);
    if (cfg.mapgen_lookahead > 0) { double fx, fy; HeroFuturePos(h, cfg.mapgen_lookahead, &fx, &fy); MapgenInterestAdd(fx, fy); }   /* Vorausschau: Karte dort zuerst erzeugen */
    if (H->walking && (!H->autopilotEnabled || H->manualTimer > 0))
        DrawSprite(Tex_target, 960 + H->xTarget - H->x, 540 + H->yTarget - H->y, 0, 1.0);
    DrawHeroFigure(h);
    if (instances[in].nHeroes > 1) {              /* Partner zeichnen */
        int p = H->partner;
        if (p >= 0) {
            double px = 960 + heroes[p].x - H->x, py = 540 + heroes[p].y - H->y;
            DrawHeroFigureAt(p, px, py);
            UiTextC(px, py - 90, 22, 0xFFFFFF, heroes[p].name);
            UiBar(px - 40, py + 48, 80, 8, heroes[p].hp / heroes[p].hpMax, 0xD04040);
        }
    }
    for (int i = 0; i < instances[in].nMon; i++) DrawMonster(in, i, H->x, H->y);
    DrawProjectiles(in, H->x, H->y);
    DrawEffects(in, H->x, H->y);
    DrawOverlay(H->x, H->y);
    if (MapgenTileAt((int)H->x, (int)H->y) == MT_SECRET) {   /* im Geheimraum: Inhalt und Held durchscheinen lassen */
        DrawChests(in, H->x, H->y);
        for (int i = 0; i < instances[in].nMon; i++) {
            const Monster *m = &instances[in].mon[i];
            if (MapgenTileAt((int)m->x, (int)m->y) == MT_SECRET) DrawMonster(in, i, H->x, H->y);
        }
        DrawHeroFigureFade(h, gVX, gVY, 0.75);
    }
    if (u > 0) DrawFloatTexts(in, H->x, H->y);
    /* kleine Balken über dem Helden */
    UiBar(900, 446, 120, 10, H->hp / H->hpMax, 0xD04040);
    UiBar(900, 460, 120, 6, H->mana / H->manaMax, 0x3A6FE0);
    if (u > 0) DrawHud(h, u);
    if (instances[in].state == RUN_CLEARED) { DrawImageScaled(Tex_won, 0, 0, 1920, 1080);  UiTextC(960, 480, 96, 0x000000, "CLEAR!!!"); }
    if (instances[in].state == RUN_LOST)    { DrawImageScaled(Tex_lost, 0, 0, 1920, 1080); UiTextC(960, 480, 96, 0x000000, "LOST !!!"); }
}
