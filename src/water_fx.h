#ifndef H_WATER_FX
#define H_WATER_FX

#include "core.h"
#include "format.h"
#include "mesh.h"
#include "sound.h"

// The mist of the waterfalls and the kayak of TR3, as in the original (TriggerWaterfallMist, TriggerRapidsMist, DoWake,
// S_DrawWakeFX, SetupSplash, S_DrawSplashes): puffs of the sprites every level has, added to the scene. All of them are
// kept here and not as entities, there are only a few slots for those. They move a tick of the game (1/30 s) at a time,
// drawn in between. The water quality sets how many there are: a half at low, as many as the original at medium, and
// a spray rising from the falls besides at high.

#define WATER_FX_TICK       (1.0f / 30.0f)
#define WATER_FX_PUFFS      256
#define WATER_FX_WAKE       32
#define WATER_FX_WAKE_LIFE  64
#define WATER_FX_WAKE_GAP   1024.0f     // no wake between points further apart (the kayak was moved)
#define WATER_FX_SPLASHES   4
#define WATER_FX_RANGE      16384.0f    // of a waterfall to Lara
#define WATER_FX_SOURCE     4096.0f     // a waterfall that near to a sound source of its sound is silent
#define WATER_FX_NEARER     1024.0f
#define SND_TR3_WATERFALL   79

struct WaterFX {

    struct Puff {
        vec3  pos, prev, vel;
        float sizeA, sizeB; // a half of the side
        float bright;
        bool  fall;         // of a waterfall
        int   life, lifeMax; // ticks, 0 - a free slot
    };

    struct WakePoint {
        vec3 pos[2], vel[2];
        int  life;
    };

    // three rings of the water thrown up, each of 8 points at its bottom and 8 at its top
    struct Splash {
        struct Vertex {
            vec3  pos, prev, vel;
            float slowX, slowZ; // it doesn't get slower across than that
            float gravity, friction;
        } v[48];
        vec3 pos;
        int  life; // ticks, 0 - a free slot
        bool fell[3];
    };

    TR::Level *level;
    Puff      puffs[WATER_FX_PUFFS];
    WakePoint wake[WATER_FX_WAKE][2];
    Splash    splashes[WATER_FX_SPLASHES];
    int       wakeIndex;
    int       wakeShade;    // 0..16, it shows up as the kayak moves
    bool      wakeMoving;
    bool      wakeUsed;     // the kayak is ridden this tick
    vec3      wakeStart[2];
    int       frame;
    int       due;          // the ticks of this frame, for the waterfalls updated after
    float     timer;        // the part of the tick passed

    vec3      sndPos;       // of the nearest waterfall, one sound for all of them as in the original
    float     sndDist;
    bool      sndPlaying;

    WaterFX() : level(NULL), sndPlaying(false) {
        clear();
    }

    void clear() {
        memset(puffs, 0, sizeof(puffs));
        memset(wake, 0, sizeof(wake));
        memset(splashes, 0, sizeof(splashes));
        wakeIndex = wakeShade = frame = due = 0;
        wakeMoving = wakeUsed = false;
        timer   = 0.0f;
        sndDist = -1.0f;
    }

    void init(TR::Level *level) {
        this->level = level;
        clear();
    }

    // the renderers of the handhelds and the software one go without
    bool isActive() const {
    #if defined(_GAPI_SW) || defined(_GAPI_GU) || defined(_GAPI_C3D) || defined(FFP)
        return false;
    #else
        return level && (level->version & TR::VER_TR3);
    #endif
    }

    static bool isLow()  { return Core::settings.detail.water == Core::Settings::LOW; }
    static bool isHigh() { return Core::settings.detail.water >  Core::Settings::MEDIUM; }

    static float spread(float range) { // -range..range
        return (randf() * 2.0f - 1.0f) * range;
    }

    void stopSound() {
        if (sndPlaying)
            Sound::stop(SND_TR3_WATERFALL, &sndPos);
        sndPlaying = false;
    }

    void addPuff(const vec3 &pos, const vec3 &vel, float size, float bright, int life, bool fall = false) {
        for (int i = 0; i < WATER_FX_PUFFS; i++) {
            Puff &p = puffs[i];
            if (p.life > 0) continue;
            p.pos    = p.prev = pos;
            p.vel    = vel;
            p.sizeA  = size * 0.5f;
            p.sizeB  = size;
            p.bright = bright;
            p.fall   = fall;
            p.life   = p.lifeMax = life;
            return;
        }
    }

// a row of 4 puffs every 4 ticks across dir, called every frame
    void addFallMist(const vec3 &pos, const vec3 &dir) {
        if (!isActive()) return;

        static const float offsets[] = { 576.0f, 203.0f, -203.0f, -576.0f };
        vec3 base = pos + dir * 544.0f;
        vec3 side(dir.z, 0.0f, -dir.x);

        for (int k = 0; k < due; k++) {
            int f = frame - k;
            if (f & 3) continue;
            for (int i = 0; i < COUNT(offsets); i++) {
                if (isLow() && ((i ^ (f >> 2)) & 1)) continue;
                addPuff(base + side * (offsets[i] + spread(16.0f)) + vec3(spread(8.0f), spread(8.0f), spread(8.0f)), vec3(0.0f),
                        float((rand() & 7) + 12) * 32.0f, 192.0f, (rand() & 3) + 6, true);
            }
        }
    }

// a waterfall that runs, called every frame: dir - to the wall it falls down, dist - to Lara
    void addFall(const vec3 &pos, const vec3 &dir, float dist, int index) {
        if (!hasSource(pos) && (sndDist < 0.0f || dist < sndDist)) {
            sndDist = dist;
            sndPos  = pos;
        }

        if (!isActive() || !due) return;

        vec3 base = pos + dir * 544.0f;
        vec3 side(dir.z, 0.0f, -dir.x);

        addFallMist(pos, dir);

        for (int k = 0; k < due; k++) {
            int f = frame - k;

            if (isHigh() && ((f + index) & 3) == 2) // the spray rises off the water and drifts away from the wall
                for (int i = 0; i < 2; i++)
                    addPuff(base + side * spread(576.0f) + dir * spread(96.0f), side * spread(5.0f) - dir * (6.0f + randf() * 10.0f) - vec3(0.0f, 10.0f + randf() * 16.0f, 0.0f),
                            float((rand() & 7) + 14) * 32.0f, 72.0f, (rand() & 7) + 16, true);
        }
    }

    // the level has a sound of a waterfall of its own there
    bool hasSource(const vec3 &pos) const {
        for (int i = 0; i < level->soundSourcesCount; i++) {
            const TR::SoundSource &src = level->soundSources[i];
            if (src.id == SND_TR3_WATERFALL && (vec3(float(src.x), float(src.y), float(src.z)) - pos).length2() < SQR(WATER_FX_SOURCE))
                return true;
        }
        return false;
    }

// the kayak over the rapids, it's called every tick with the turn of the kayak
    void addKayakMist(const vec3 &pos, const quat &rot, int tick) {
        if (!isActive() || !(tick & 1)) return;

        static const float mistX[] = {  16.0f,  48.0f,  85.0f, 110.0f, 150.0f, 200.0f, 200.0f,  150.0f,  100.0f,   32.0f };
        static const float mistZ[] = { 900.0f, 750.0f, 600.0f, 450.0f, 300.0f, 150.0f,   0.0f, -150.0f, -300.0f, -450.0f };

        for (int i = (tick >> 1) & 1; i < COUNT(mistX); i += isLow() ? 4 : 2) {
            vec3 p = rot * vec3((rand() & 1) ? mistX[i] : -mistX[i], 50.0f, mistZ[i]);
            addPuff(pos + p + vec3(spread(8.0f), spread(8.0f), spread(8.0f)), vec3(spread(4.0f), spread(4.0f), spread(4.0f)),
                    float((rand() & 7) + 16) * 8.0f, 192.0f, (rand() & 3) + 6);
        }
    }

// the wake of the kayak, called every tick it's ridden: y - of the water
    void addKayakWake(const vec3 &pos, float angle, float y, bool forward, bool moving, bool water, int tick) {
        if (!isActive()) return;

        wakeUsed   = true;
        wakeMoving = moving;

        vec3 right(cosf(angle), 0.0f, -sinf(angle));
        for (int i = 0; i < 2; i++) {
            float s = i ? 1.0f : -1.0f;
            wakeStart[i]   = pos + right * (s * 128.0f);
            wakeStart[i].y = y;

            if (!water || (tick & 3)) continue;

            WakePoint &p = wake[wakeIndex][i];
            float a[2] = { 170.0f * DEG2RAD, 150.0f * DEG2RAD }; // to the back and aside
            if (!forward) {
                a[0] = 10.0f * DEG2RAD;
                a[1] = 30.0f * DEG2RAD;
            }
            for (int j = 0; j < 2; j++) {
                float r = angle + a[j] * s;
                p.pos[j] = wakeStart[i];
                p.vel[j] = vec3(sinf(r), 0.0f, cosf(r)) * (j ? 6.0f : 4.0f);
            }
            p.life = WATER_FX_WAKE_LIFE;
        }

        if (water && !(tick & 3))
            wakeIndex = (wakeIndex + 1) % WATER_FX_WAKE;
    }

// the kayak drops into the water: fall - the speed it lost
    void addKayakSplash(const vec3 &pos, float fall) {
        if (!isActive()) return;

        Splash *s = NULL;
        for (int i = 0; i < WATER_FX_SPLASHES && !s; i++)
            if (splashes[i].life <= 0)
                s = &splashes[i];
        if (!s) return;

        // of a ring: the radius, the width and the height of its top, the speeds and the gravity, the friction
        static const struct { float offset, size, height, vel, up, gravity, friction; } rings[3] = {
            { 128.0f,  48.0f, -384.0f, 160.0f, 0.5f,  16.0f, 7.0f },
            { 192.0f,  96.0f, -256.0f, 224.0f, 0.25f,  9.0f, 8.0f },
            { 256.0f, 128.0f,    0.0f, 272.0f, 0.0f,   0.0f, 9.0f },
        };

        s->pos  = pos;
        s->life = 63;

        for (int i = 0; i < 3; i++) {
            s->fell[i] = i == 2;
            for (int j = 0; j < 16; j++) {
                bool  top = j >= 8;
                float a   = float(j & 7) * (PI * 0.25f);
                vec3  dir = vec3(sinf(a), 0.0f, -cosf(a));
                float vel = rings[i].vel * 24.0f / 64.0f * (top ? 1.0f / 8.0f : 1.0f / 12.0f);

                Splash::Vertex &v = s->v[i * 16 + j];
                v.pos      = dir * ((rings[i].offset + (top ? rings[i].size : 0.0f)) * 3.0f);
                v.pos.y    = top ? rings[i].height : 0.0f;
                v.prev     = v.pos;
                v.vel      = dir * vel;
                v.slowX    = fabsf(v.vel.x) / 8.0f;
                v.slowZ    = fabsf(v.vel.z) / 8.0f;
                v.vel.y    = top ? -fall * rings[i].up : 0.0f;
                v.gravity  = top ? rings[i].gravity : 0.0f;
                v.friction = 1.0f - powf(0.5f, rings[i].friction - (top ? 0.0f : 2.0f));
            }
        }
    }

    static float slowDown(float vel, float friction, float slow) {
        float v = vel * friction;
        return fabsf(v) < slow ? (vel < 0.0f ? -slow : slow) : v;
    }

    void tick() {
        frame++;

        for (int i = 0; i < WATER_FX_PUFFS; i++) {
            Puff &p = puffs[i];
            if (p.life <= 0) continue;
            p.life--;
            p.prev   = p.pos;
            p.vel.x *= 0.875f;
            p.vel.z *= 0.875f;
            p.pos   += p.vel;
        }

        if (wakeUsed && wakeMoving)
            wakeShade = min(wakeShade + 1, 16);
        else
            wakeShade = max(wakeShade - 1, 0);
        wakeUsed = false;

        for (int i = 0; i < WATER_FX_WAKE; i++)
            for (int j = 0; j < 2; j++) {
                WakePoint &p = wake[i][j];
                if (p.life <= 0) continue;
                p.life--;
                p.pos[0] += p.vel[0];
                p.pos[1] += p.vel[1];
            }

        for (int i = 0; i < WATER_FX_SPLASHES; i++) {
            Splash &s = splashes[i];
            if (s.life <= 0) continue;

            bool landed = false;
            for (int j = 0; j < COUNT(s.v); j++) {
                Splash::Vertex &v = s.v[j];
                v.prev   = v.pos;
                v.pos   += v.vel;
                v.vel.x  = slowDown(v.vel.x, v.friction, v.slowX);
                v.vel.z  = slowDown(v.vel.z, v.friction, v.slowZ);
                v.vel.y += v.gravity;
                if (v.pos.y > 0.0f) {
                    v.pos.y = 0.0f;
                    s.fell[j / 16] = landed = true;
                }
            }
            if (landed) // it fades once the water has fallen back
                s.life--;
        }
    }

// before the objects of the level
    void update() {
        due     = 0;
        sndDist = -1.0f;
        if (!isActive()) return;

        timer += Core::deltaTime;
        while (timer >= WATER_FX_TICK && due < 4) {
            timer -= WATER_FX_TICK;
            tick();
            due++;
        }
        if (timer >= WATER_FX_TICK)
            timer = 0.0f;
    }

    static inline bool toShort(const vec3 &v, short3 &res) {
        if (fabsf(v.x) > 30000.0f || fabsf(v.y) > 30000.0f || fabsf(v.z) > 30000.0f)
            return false;
        res = short3(int16(v.x), int16(v.y), int16(v.z));
        return true;
    }

    static inline Color32 gray(float value) { // the shader doubles it
        uint8 c = uint8(clamp(value * 0.5f, 0.0f, 255.0f));
        return Color32(c, c, c, 255);
    }

    const TR::SpriteSequence* getSprites() const {
        int16 index = level->getModelIndex(TR::Entity::MISC_SPRITES);
        return index < 0 ? &level->spriteSequences[-(index + 1)] : NULL;
    }

    bool hasSprites() const {
        if (!isActive()) return false;
        for (int i = 0; i < WATER_FX_PUFFS; i++)
            if (puffs[i].life > 0) return true;
        for (int i = 0; i < WATER_FX_SPLASHES; i++)
            if (splashes[i].life > 0) return true;
        return false;
    }

    bool hasWake() const {
        return isActive() && wakeShade > 0;
    }

// of the atlas of the sprites
    void renderSprites(MeshBuilder *mesh, const vec3 &viewPos) {
        const TR::SpriteSequence *seq = getSprites();
        if (!seq || seq->sCount < 9) return;

        float t = clamp(timer / WATER_FX_TICK, 0.0f, 1.0f);

        for (int i = 0; i < WATER_FX_PUFFS; i++) {
            const Puff &p = puffs[i];
            if (p.life <= 0) continue;

            vec3  v    = p.prev.lerp(p.pos, t) - viewPos;
            float left = float(p.life) - t;
            float age  = float(p.lifeMax) - left;
            float size = lerp(p.sizeA, p.sizeB, age / float(p.lifeMax));

            // it shows up from two thirds of its brightness in 2 ticks and fades in its last 4
            float c = p.bright;
            if (p.bright < 100.0f) // the spray is slow to do both
                c *= min(1.0f, min(age / 4.0f, left / 10.0f));
            else
                c *= min(min(1.0f, 0.667f + age / 6.0f), left / 4.0f);

            // right before the camera it would cover all of the screen
            float dist = v.length();
            c *= clamp((dist - size) / 768.0f, 0.0f, 1.0f);
            if (c < 2.0f) continue;

            // the surface of the water would cut the lower half off, it's in the depth buffer here and wasn't in the
            // original: the puff goes a bit higher, and up to a block nearer to the camera with the same look
            if (p.fall && v.y > 0.0f) {
                v.y -= size * 0.25f;
                float k = max(v.y / (v.y + size), 1.0f - WATER_FX_NEARER / dist);
                if (k > 0.0f && k < 1.0f) {
                    v    *= k;
                    size *= k;
                }
            }

            short3 center;
            if (!toShort(v, center)) continue;
            int f = c < 16.0f ? 3 : (c < 64.0f ? 2 : (c < 96.0f ? 1 : 0));
            mesh->addDynSpriteSized(seq->sStart + (p.bright < 100.0f ? (i & 1) : f), center, int16(size), gray(c));
        }

        for (int i = 0; i < WATER_FX_SPLASHES; i++) {
            const Splash &s = splashes[i];
            if (s.life <= 0) continue;

            Color32 bottom = gray(float(s.life) * 2.0f);
            Color32 top    = gray(float(s.life) * 1.5f);

            for (int j = 0; j < 3; j++) {
                int sprite = seq->sStart + (s.fell[j] ? 4 + ((frame >> 2) & 3) : 8);
                for (int k = 0; k < 8; k++) {
                    int n = (k + 1) & 7;
                    const Splash::Vertex *v = &s.v[j * 16];
                    const int ids[4] = { k + 8, n + 8, n, k };
                    short3 q[4];
                    bool   ok = true;
                    for (int m = 0; m < 4; m++)
                        ok &= toShort(s.pos + v[ids[m]].prev.lerp(v[ids[m]].pos, t) - viewPos, q[m]);
                    if (!ok) continue;
                    Color32 c[4] = { top, top, bottom, bottom };
                    mesh->addDynSpriteQuad(sprite, q, c);
                }
            }
        }
    }

// the bands of foam behind the kayak, of a plain color
    void renderWake(MeshBuilder *mesh, const vec3 &viewPos) {
        float shade = float(wakeShade) / 16.0f;

        for (int i = 0; i < 2; i++) {
            vec3  a[2] = { wakeStart[i], wakeStart[i] };
            float la   = float(WATER_FX_WAKE_LIFE);

            for (int j = 1; j <= WATER_FX_WAKE; j++) {
                const WakePoint &p = wake[(wakeIndex - j + WATER_FX_WAKE) % WATER_FX_WAKE][i];
                if (p.life <= 0) break;
                if ((p.pos[0] - a[0]).length2() > SQR(WATER_FX_WAKE_GAP)) break;

                float   lb = float(p.life);
                short3  q[4];
                if (toShort(a[0] - viewPos, q[0]) && toShort(a[1] - viewPos, q[1]) && toShort(p.pos[1] - viewPos, q[2]) && toShort(p.pos[0] - viewPos, q[3])) {
                    Color32 c[4] = { gray(la * shade), gray(la * shade * 2.0f), gray(lb * shade * 2.0f), gray(lb * shade) };
                    mesh->addDynQuadFX(q, c);
                }
                a[0] = p.pos[0];
                a[1] = p.pos[1];
                la   = lb;
            }
        }
    }
};

#endif
