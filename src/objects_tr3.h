#ifndef H_OBJECTS_TR3
#define H_OBJECTS_TR3

// the objects of Tomb Raider 3

#include "objects.h"

// the small fire of a torch on a wall: a still flame with licks of fire rising from it, it lights the room and does
// no harm. The sprites are the four puffs the level has for all its fire and smoke, the darker a lick the later one
#define TORCH_FORWARD       288.0f
#define TORCH_HEIGHT        192.0f
#define TORCH_LICK_HEIGHT   224.0f
#define TORCH_LICKS         16
#define TORCH_LIGHT_RADIUS  3072.0f

struct TorchFlame : Controller {

    struct Lick {
        vec3  pos, prev, vel;
        vec3  colorA, colorB;
        float gravity, maxVel, size;
        int   life, lifeMax, fadeIn;
    } licks[TORCH_LICKS];

    vec3        origin;
    float       tick;
    int         frame;
    float       coreSize;
    vec3        coreColor;
    EffectLight light;

    TorchFlame(IGame *game, int entity) : Controller(game, entity), tick(0.0f), frame(rand() & 31), coreSize(0.0f) {
        memset(licks, 0, sizeof(licks));
        origin = pos + vec3(sinf(angle.y), 0.0f, cosf(angle.y)) * TORCH_FORWARD;
    }

    virtual ~TorchFlame() {
        light.off(level, entity);
    }

    void addLick() {
        for (int i = 0; i < TORCH_LICKS; i++) {
            Lick &l = licks[i];
            if (l.life > 0)
                continue;
            l.pos     = origin + vec3(float(rand() & 31) - 16.0f, -TORCH_LICK_HEIGHT, float(rand() & 31) - 16.0f);
            l.prev    = l.pos;
            l.vel     = vec3(float((rand() & 255) - 128), -float(16 + (rand() & 15)), float((rand() & 255) - 128)) * (1.0f / 32.0f);
            l.colorA  = vec3(255.0f, float(48 + (rand() & 31)), 48.0f);
            l.colorB  = vec3(float(192 + (rand() & 63)), float(128 + (rand() & 63)), 32.0f);
            l.gravity = -float(16 + (rand() & 31)) / 32.0f;
            l.maxVel  = -float(16 + (rand() & 7));
            l.size    = float(64 + (rand() & 31)) * 2.0f;
            l.fadeIn  = 20 + (rand() & 3);
            l.life    = l.lifeMax = 40 + (rand() & 7);
            return;
        }
    }

    virtual void update() {
        if (!isActive()) {
            if (coreSize > 0.0f) {
                coreSize = 0.0f;
                memset(licks, 0, sizeof(licks));
                light.off(level, entity);
                Sound::stop(TR::SND_FLAME);
            }
            return;
        }

        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;
            frame++;

            coreSize  = float(32 + (rand() & 15)) * 2.0f;
            coreColor = vec3(float(192 + (rand() & 63)), float(128 + (rand() & 63)), 64.0f);

            if (!(frame & 6)) // two frames of eight
                addLick();

            for (int i = 0; i < TORCH_LICKS; i++) {
                Lick &l = licks[i];
                if (l.life <= 0)
                    continue;
                l.life--;
                l.prev   = l.pos;
                l.vel.y  = max(l.vel.y + l.gravity, l.maxVel);
                l.vel.x -= l.vel.x / 8.0f;
                l.vel.z -= l.vel.z / 8.0f;
                l.vel.y -= l.vel.y / 8.0f;
                l.pos   += l.vel;
            }
        }

        game->playSound(TR::SND_FLAME, origin, Sound::PAN);
        light.set(level, entity, getRoomIndex(), origin - vec3(0.0f, TORCH_HEIGHT, 0.0f), FIRE_LIGHT_COLOR * (0.8f + randf() * 0.2f), TORCH_LIGHT_RADIUS);
    }

    void addPuff(MeshBuilder *mesh, const vec3 &p, float size, const vec3 &c) {
        const TR::SpriteSequence &seq = level->spriteSequences[-(getEntity().modelIndex + 1)];
        float m = max(c.x, max(c.y, c.z));
        int   f = m < 16.0f ? 3 : (m < 64.0f ? 2 : (m < 96.0f ? 1 : 0)); // the darker the later puff
        vec3  v = p - Core::viewPos.xyz();
        Color32 color(uint8(clamp(c.x * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.y * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.z * 0.5f, 0.0f, 255.0f)), 255);
        mesh->addDynSpriteSized(seq.sStart + min(f, int(seq.sCount) - 1), short3(int16(v.x), int16(v.y), int16(v.z)), int16(max(1.0f, size)), color);
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (coreSize <= 0.0f || getEntity().modelIndex >= 0)
            return;

        addPuff(mesh, origin - vec3(0.0f, TORCH_HEIGHT, 0.0f), coreSize, coreColor);

        for (int i = 0; i < TORCH_LICKS; i++) {
            Lick &l = licks[i];
            if (l.life <= 0)
                continue;
            float lived = float(l.lifeMax - l.life) + tick;
            float left  = float(l.life) - tick;
            vec3  c     = l.colorA.lerp(l.colorB, min(1.0f, lived / float(l.fadeIn)));
            if (left < 8.0f)
                c = c * max(0.0f, left / 8.0f);
            float t = min(1.0f, lived / float(l.lifeMax));
            addPuff(mesh, l.prev.lerp(l.pos, tick), l.size * (1.0f - t * (15.0f / 16.0f)), c);
        }
    }
};

// TR3 periodic horizontal wall flame jet (PARTICLE_FIRE_4 / SIDE_FLAME_EMITTER): placed facing into the wall,
// pulses ON/OFF every 2 seconds shooting fire puffs out along -getDir(), burning and igniting Lara on contact
#define SIDE_FLAME_PUFFS        24
#define SIDE_FLAME_CYCLE        120     // 60 ticks ON + 60 ticks OFF at 30 Hz
#define SIDE_FLAME_ON_TIME      60
#define SIDE_FLAME_LIGHT_RADIUS 3584.0f
#define SIDE_FLAME_HIT_RADIUS   200.0f

struct SideFlame : Controller {

    struct Puff {
        vec3  pos, prev, vel;
        float sizeStart, sizeEnd;
        int   life, lifeMax;
    } puffs[SIDE_FLAME_PUFFS];

    vec3        dir, origin;
    int         cycle;
    float       tick;
    float       sleepTime;
    bool        on;
    EffectLight light;

    SideFlame(IGame *game, int entity) : Controller(game, entity), cycle(SIDE_FLAME_CYCLE), tick(0.0f), sleepTime(0.0f), on(false) {
        memset(puffs, 0, sizeof(puffs));
        dir    = -getDir(); // entity faces into the wall; jet shoots out into the room
        origin = pos + dir * 256.0f;
    }

    virtual ~SideFlame() {
        light.off(level, entity);
        Sound::stop(TR::SND_FLAME, &origin);
    }

    void spawnPuff() {
        for (int i = 0; i < SIDE_FLAME_PUFFS; i++) {
            Puff &p = puffs[i];
            if (p.life > 0)
                continue;
            vec3 side(-dir.z, 0.0f, dir.x);
            float spd = 84.0f + float(rand() & 31);
            p.pos       = origin + vec3(float((rand() & 31) - 16), float((rand() & 31) - 16), float((rand() & 31) - 16));
            p.prev      = p.pos;
            p.vel       = dir * spd + side * (float((rand() & 15) - 8) * 1.2f) + vec3(0.0f, -float(rand() & 7) * 0.5f, 0.0f);
            p.sizeStart = 48.0f + float(rand() & 15);
            p.sizeEnd   = 176.0f + float(rand() & 31);
            p.life      = p.lifeMax = 20 + (rand() & 7);
            return;
        }
    }

    virtual void update() {
        if (!isActive()) {
            if (on) {
                on = false;
                memset(puffs, 0, sizeof(puffs));
                light.off(level, entity);
                Sound::stop(TR::SND_FLAME, &origin);
            }
            return;
        }

        if (sleepTime > 0.0f)
            sleepTime = max(0.0f, sleepTime - Core::deltaTime);

        bool wasOn = on;

        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;
            if (--cycle <= 0)
                cycle = SIDE_FLAME_CYCLE;
            on = cycle > (SIDE_FLAME_CYCLE - SIDE_FLAME_ON_TIME);

            if (on)
                spawnPuff();

            for (int i = 0; i < SIDE_FLAME_PUFFS; i++) {
                Puff &p = puffs[i];
                if (p.life <= 0)
                    continue;
                p.life--;
                p.prev   = p.pos;
                p.vel.x *= 0.94f;
                p.vel.z *= 0.94f;
                p.vel.y -= 1.2f; // gentle upward curl at the tip
                p.pos   += p.vel;
            }
        }

        if (on) {
            game->playSound(TR::SND_FLAME, origin, Sound::PAN | Sound::UNIQUE);
            light.set(level, entity, getRoomIndex(), origin + dir * 512.0f, FIRE_LIGHT_COLOR * (0.85f + randf() * 0.15f), SIDE_FLAME_LIGHT_RADIUS);
        } else if (wasOn) {
            light.off(level, entity);
            Sound::stop(TR::SND_FLAME, &origin);
        }

        Character *lara = (Character*)game->getLara(origin);
        if (lara && lara->health > 0.0f) {
            for (int i = 0; i < SIDE_FLAME_PUFFS; i++) {
                Puff &p = puffs[i];
                if (p.life <= 4)
                    continue;
                if (lara->collide(Sphere(p.pos, SIDE_FLAME_HIT_RADIUS))) {
                    lara->hit(FLAME_HEAT_DAMAGE * Core::deltaTime, this);
                    if (sleepTime == 0.0f && !lara->burn && lara->stand != Character::STAND_UNDERWATER && lara->stand != Character::STAND_ONWATER) {
                        Flame::add(game, lara, 0);
                        sleepTime = 3.0f;
                    }
                    break;
                }
            }
        }
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (getEntity().modelIndex >= 0)
            return;

        const TR::SpriteSequence &seq = level->spriteSequences[-(getEntity().modelIndex + 1)];

        for (int i = 0; i < SIDE_FLAME_PUFFS; i++) {
            Puff &p = puffs[i];
            if (p.life <= 0)
                continue;

            float lived = float(p.lifeMax - p.life) + tick;
            float k     = clamp(lived / float(p.lifeMax), 0.0f, 1.0f);
            vec3  c     = k < 0.35f ? vec3(255.0f, 224.0f, 96.0f).lerp(vec3(255.0f, 112.0f, 24.0f), k / 0.35f)
                                    : vec3(255.0f, 112.0f, 24.0f).lerp(vec3(0.0f, 0.0f, 0.0f), (k - 0.35f) / 0.65f);
            float m = max(c.x, max(c.y, c.z));
            int   f = m < 16.0f ? 3 : (m < 64.0f ? 2 : (m < 96.0f ? 1 : 0));
            vec3  v = p.prev.lerp(p.pos, tick) - Core::viewPos.xyz();
            float s = lerp(p.sizeStart, p.sizeEnd, k) * (k < 0.8f ? 1.0f : max(0.1f, (1.0f - k) / 0.2f));
            Color32 color(uint8(clamp(c.x * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.y * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.z * 0.5f, 0.0f, 255.0f)), 255);
            mesh->addDynSpriteSized(seq.sStart + min(f, int(seq.sCount) - 1), short3(int16(v.x), int16(v.y), int16(v.z)), int16(max(1.0f, s)), color);
        }
    }
};

// a shoal of piranhas: two dozen fish after a leader that wanders through the range of the shoal. With Lara in the
// water room of the shoal the leader makes for her, and every fish that gets to her bites
#define SHOAL_FISH          24
#define SHOAL_BITE_RANGE    256.0f
#define SHOAL_BITE_DAMAGE   4.0f
#define SHOAL_BLOOD_WAIT    8
#define SHOAL_SPRITE        20      // the pieces of the sprites of the level the fish wear

struct PiranhaShoal : Controller {

    struct Fish {
        vec3 pos, prev;
        int  angle, anglePrev;  // 0..4095
        int  angAdd;
        int  speed;
        int  swim;
        float destY;
    } fish[SHOAL_FISH + 1];     // the leader comes first

    vec3  anchor;
    int   anchorRoom;
    vec3  range;
    bool  on;
    int   leaderAngle, leaderSpeed, angleTime, speedTime;
    int   hitWait;
    float tick;

    PiranhaShoal(IGame *game, int entity) : Controller(game, entity), on(false), hitWait(0), tick(0.0f) {
        anchor     = pos;
        anchorRoom = getRoomIndex();
        // the range comes with the level in the original (a quarter of a sector each)
        range = vec3(1.0f, 1.0f, 1.0f);
        if (level->id == TR::LVL_TR3_JUNGLE)
            range = vec3(10.0f, 3.0f, 22.0f);
        range = range * 256.0f;
    }

    static int rnd(int mask) {
        return rand() & mask;
    }

    static int angleTo(float dx, float dz) {
        return int(atan2f(dx, dz) * (4096.0f / (PI * 2.0f))) & 0xFFF;
    }

    static int angleDiff(int a, int b) {
        int d = a - b;
        if (d > 2048)  d -= 4096;
        if (d < -2048) d += 4096;
        return d;
    }

    static vec3 heading(int angle, float len) {
        float a = float(angle) * (PI * 2.0f / 4096.0f);
        return vec3(sinf(a) * len, 0.0f, cosf(a) * len);
    }

    void setup() {
        Fish &l = fish[0];
        l.pos   = l.prev = vec3(0.0f);
        l.angle = l.anglePrev = l.angAdd = 0;
        l.speed = rnd(0x3F) + 8;
        l.swim  = rnd(0x3F);
        for (int i = 1; i <= SHOAL_FISH; i++) {
            Fish &f = fish[i];
            f.pos    = vec3((randf() * 2.0f - 1.0f) * range.x, randf() * range.y, (randf() * 2.0f - 1.0f) * range.z);
            f.prev   = f.pos;
            f.destY  = randf() * range.y;
            f.angle  = f.anglePrev = rnd(0xFFF);
            f.angAdd = 0;
            f.speed  = rnd(0x1F) + 32;
            f.swim   = rnd(0x3F);
        }
        on = true;
        leaderAngle = 0;
        leaderSpeed = rnd(0x7F) + 32;
        angleTime = speedTime = 0;
        hitWait = 0;
    }

    void steer(Fish &f, int desired, int limit) {
        int diff = angleDiff(f.angle, desired);
        if (diff > 128)
            f.angAdd = max(f.angAdd - 4, -limit);
        else if (diff < -128)
            f.angAdd = min(f.angAdd + 4, limit);
        else {
            f.angAdd -= f.angAdd / 4;
            if (abs(f.angAdd) < 4)
                f.angAdd = 0;
        }
        f.angle = (f.angle + f.angAdd) & 0xFFF;
        if (diff > 1024)
            f.angle = (f.angle + f.angAdd / 4) & 0xFFF;
    }

    void turnBack() { // at the bounds of the range the leader turns away for a while
        leaderAngle = (angleTo(-fish[0].pos.x, -fish[0].pos.z) + rnd(0xFF) - 128) & 0xFFF;
        angleTime   = rnd(0xF) + 8;
        speedTime   = 0;
    }

    void step() {
        Character *lara = (Character*)game->getLara(anchor);
        bool attack = lara && lara->health > 0.0f && lara->getRoomIndex() == anchorRoom;

        if (hitWait)
            hitWait--;

        Fish &l = fish[0];
        for (int i = 0; i <= SHOAL_FISH; i++) {
            fish[i].prev      = fish[i].pos;
            fish[i].anglePrev = fish[i].angle;
        }

        if (attack) {
            l.angle     = angleTo(lara->pos.x - (anchor.x + l.pos.x), lara->pos.z - (anchor.z + l.pos.z));
            leaderAngle = l.angle;
            leaderSpeed = 192 + rnd(0x3F);
        }

        steer(l, leaderAngle, 120);

        int diff = l.speed - leaderSpeed;
        if (diff < -4)
            l.speed = min(255, l.speed + rnd(3) + 1);
        else if (diff > 4)
            l.speed = max(0, l.speed - rnd(3) - 1);

        l.swim = (l.swim + (l.speed >> 4)) & 0x3F;
        l.pos += heading(l.angle, float(l.speed) * 0.5f);

        if (!attack) {
            if (fabsf(l.pos.x) > range.x || fabsf(l.pos.z) > range.z) {
                l.pos.x = clamp(l.pos.x, -range.x, range.x);
                l.pos.z = clamp(l.pos.z, -range.z, range.z);
                turnBack();
            }

            if (!rnd(0xF))
                angleTime = 0;

            if (angleTime)
                angleTime--;
            else {
                angleTime = rnd(0xF) + 8;
                int delta = rnd(0x3F) - 24;
                if (!rnd(3))
                    delta *= 32;
                leaderAngle = (leaderAngle + delta) & 0xFFF;
            }

            if (speedTime)
                speedTime--;
            else {
                speedTime = rnd(0x1F) + 32;
                if (!rnd(7))
                    leaderSpeed = rnd(0x7F) + 128;
                else if (!rnd(3))
                    leaderSpeed += rnd(0x7F) + 32;
                else if (leaderSpeed > 140)
                    leaderSpeed += 208 - rnd(0x1F);
                else {
                    speedTime = rnd(3) + 4;
                    leaderSpeed += rnd(0x1F) - 15;
                }
                leaderSpeed &= 0xFF;
            }
        }

        for (int i = 0; i < SHOAL_FISH; i++) {
            Fish &f = fish[i + 1];

            if (attack) {
                vec3  p = anchor + f.pos;
                float dx = p.x - lara->pos.x, dz = p.z - lara->pos.z, dy = fabsf(p.y - lara->pos.y);
                if (dx * dx + dz * dz <= SQR(SHOAL_BITE_RANGE) && dy <= SHOAL_BITE_RANGE) {
                    if (!hitWait) {
                        game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), p);
                        hitWait = SHOAL_BLOOD_WAIT;
                    }
                    lara->hit(SHOAL_BITE_DAMAGE, this);
                }
            }

            float dx = f.pos.x - l.pos.x - 128.0f * i + 3072.0f;
            float dz = f.pos.z - l.pos.z + 128.0f * i - 3072.0f;

            steer(f, angleTo(l.pos.x - f.pos.x, l.pos.z - f.pos.z), (i >> 1) + 92);

            if (dx * dx + dz * dz < 16384.0f * float(i * i) + SQR(1024.0f)) {
                if (f.speed > 2 * i + 32)
                    f.speed -= f.speed >> 5;
            } else {
                if (f.speed < (i >> 1) + 160)
                    f.speed += (i >> 1) + rnd(3) + 1;
                if (f.speed > (i >> 1) - 4 * i + 160)
                    f.speed = ((i >> 1) - 4 * i - 96) & 0xFF;
            }
            f.speed += rnd(1) ? -rnd(1) : rnd(1);
            f.speed  = clamp(f.speed, 32, 200);
            f.swim   = (f.swim + (f.speed >> 4) + (f.speed >> 5)) & 0x3F;

            f.pos += heading(f.angle, float(f.speed) * 0.5f);
            f.pos.x = clamp(f.pos.x, -32000.0f, 32000.0f);
            f.pos.z = clamp(f.pos.z, -32000.0f, 32000.0f);

            if (fabsf(f.pos.y - f.destY) < 16.0f)
                f.destY = attack ? (lara->pos.y - anchor.y + float(rnd(0xFF))) : (randf() * range.y);
            f.pos.y += (f.destY - f.pos.y) / 16.0f;
        }
    }

    virtual void update() {
        if (!isActive()) {
            on = false;
            return;
        }

        if (!on)
            setup();

        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;
            step();
        }
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (!on || getEntity().modelIndex >= 0)
            return;

        const TR::SpriteSequence &seq = level->spriteSequences[-(getEntity().modelIndex + 1)];
        if (seq.sCount <= SHOAL_SPRITE + 1)
            return;

        vec3 view = Core::viewPos.xyz();

        for (int i = 0; i < SHOAL_FISH; i++) {
            const Fish &f = fish[i + 1];
            vec3 p = anchor + f.prev.lerp(f.pos, tick) - view;
            if (fabsf(p.x) > 30000.0f || fabsf(p.y) > 30000.0f || fabsf(p.z) > 30000.0f)
                continue;

            int   wibble = int(sinf(float(f.swim) * (PI * 2.0f / 64.0f)) * 128.0f);
            int   ang    = (f.anglePrev + int(float(angleDiff(f.angle, f.anglePrev)) * tick) + wibble) & 0xFFF;
            float size   = 192.0f + 128.0f * sinf(float(i) * (PI * 2.0f / 64.0f));
            vec3  back   = p - heading(ang, size);

            // it glints as it turns
            int shade = ang & 1023;
            shade = (shade < 256) ? (shade >> 2) : (shade < 512 ? ((512 - shade) >> 2) : 0);
            shade = min(shade + i, 128) + 80;
            uint8 c = uint8(shade >> 1);

            mesh->addDynSpriteTri(seq.sStart + SHOAL_SPRITE + (i & 1),
                                  short3(int16(p.x), int16(p.y), int16(p.z)),
                                  short3(int16(back.x), int16(back.y - size), int16(back.z)),
                                  short3(int16(back.x), int16(back.y + size), int16(back.z)),
                                  Color32(c, c, c, 255));
        }
    }
};

// TR3 Quadbike (Lara's Home racetrack, The River Ganges, Nevada Desert): reuses TR2 Vehicle floor/wall/shift
// physics with TR3's 29-animation quadbike state machine (shared slot 11 LARA_UPV), turbo rev-boost (DASH),
// enemy ramming, water bail-out, and quadbike engine sounds (152..156)
#define QUAD_RADIUS         500
#define QUAD_SIDE           260
#define QUAD_FRONT          500
#define QUAD_GET_OFF_DIST   360
#define QUAD_TARGET_DIST    2048
#define QUAD_MIN_SPEED      16
#define QUAD_MAX_SPEED      124
#define QUAD_SLOW_SPEED     64
#define QUAD_FAST_SPEED     164
#define QUAD_ACCEL          10
#define QUAD_SLOWDOWN       3
#define QUAD_SLIP           100
#define QUAD_SLIP_SIDE      50
#define QUAD_MAX_BACK       (-48)
#define QUAD_BRAKE          8
#define QUAD_REVERSE        (-6)
#define QUAD_UNDO_TURN      (182 * 2)
#define QUAD_TURN           (182 / 2 + QUAD_UNDO_TURN)
#define QUAD_MAX_TURN       (182 * 6)
#define QUAD_MOMENTUM_TURN  (182 * 3)
#define QUAD_MAX_MOMENTUM   (182 * 140)
#define QUAD_MIN_BOUNCE     50
#define QUAD_MAX_KICK       (-80)
#define QUAD_GRAVITY        6
#define QUAD_FATAL_FALL     154
#define QUAD_REV_MAX        45      // 1.5s full turbo rev charge at 30 Hz

#define SND_TR3_QUAD_START  152
#define SND_TR3_QUAD_IDLE   153
#define SND_TR3_QUAD_ACCEL  154
#define SND_TR3_QUAD_MOVING 155
#define SND_TR3_QUAD_STOP   156

struct Quadbike : Vehicle {

    // states of Lara on the quadbike (TR3 slot 11 LARA_UPV model)
    enum {
        STATE_DRIVE      = 1,
        STATE_LEFT       = 2,
        STATE_BRAKE      = 5,
        STATE_REVERSE    = 6,
        STATE_FALLOFF    = 7,
        STATE_FALL       = 8,
        STATE_GET_ON_R   = 9,
        STATE_GET_OFF_R  = 10,
        STATE_HIT_L      = 11,
        STATE_HIT_R      = 12,
        STATE_HIT_F      = 13,
        STATE_HIT_B      = 14,
        STATE_STILL      = 15,
        STATE_LAND       = 17,
        STATE_STOP       = 18,
        STATE_DEATH      = 19,
        STATE_FALL_DEATH = 20,
        STATE_REV        = 21,
        STATE_RIGHT      = 22,
        STATE_GET_ON_L   = 23,
        STATE_GET_OFF_L  = 24,
    };

    enum {
        ANIM_FALLOFF    = 0,
        ANIM_REVERSE    = 1,
        ANIM_DRIVE      = 2,
        ANIM_FALL       = 6,
        ANIM_LAND       = 8,
        ANIM_GET_ON_R   = 9,
        ANIM_GET_OFF_R  = 10,
        ANIM_REV        = 17,
        ANIM_STILL      = 18,
        ANIM_DEATH      = 19,
        ANIM_GET_ON_L   = 23,
        ANIM_GET_OFF_L  = 24,
        ANIM_FALL_DEATH = 28,
        ANIM_COUNT      = 29,
    };

    enum { FLAG_SUBMERGED = 1 };

    int  turn, leftFall, rightFall, momentum, extraRot, pitch;
    int  floor;
    int  drive;     // 1 pulling, 0 idle, -1 mounting/dismounting
    int  goal;
    int  revCharge; // handbrake turbo rev buildup

    Quadbike(IGame *game, int entity) : Vehicle(game, entity), goal(STATE_STILL), revCharge(0) {
        reset();
        animation.setAnim(ANIM_STILL);
    }

    bool isSubmerged() const {
        return (flags.unused & FLAG_SUBMERGED) != 0;
    }

    void reset() {
        resetPos();
        speed = fallSpeed = turn = leftFall = rightFall = extraRot = pitch = drive = revCharge = 0;
        momentum  = rotY;
        floor     = y;
        collide   = 0;
    }

    virtual bool isCollider() {
        return !isSubmerged();
    }

    int testHeight(int zOff, int xOff, Pos &p) {
        int s = tsin(rotY), c = tcos(rotY);
        p.x = x + ((c * xOff + s * zOff) >> 14);
        p.z = z + ((c * zOff - s * xOff) >> 14);
        p.y = y + ((xOff * tsin(rotZ) - zOff * tsin(rotX)) >> 14);
        int16 room = getRoomIndex();
        return getHeight(room, p);
    }

    static int doDynamics(int height, int fall, int &py) {
        if (height > py) {
            py += fall;
            if (py > height - QUAD_MIN_BOUNCE) {
                py = height;
                return 0;
            }
            return fall + QUAD_GRAVITY;
        }
        int kick = max(4 * (height - py), QUAD_MAX_KICK);
        if (py > height) py = height;
        return fall + ((kick - fall) >> 3);
    }

    void runOver() {
        if (abs(speed) < QUAD_MIN_SPEED)
            return;
        for (int i = 0; i < level->entitiesCount; i++) {
            TR::Entity &e = level->entities[i];
            Controller *c = (Controller*)e.controller;
            if (!c || c == this || c == driver || c->flags.invisible || !e.isEnemy())
                continue;

            vec3 d = vec3(float(x), float(y), float(z)) - c->pos;
            if (fabsf(d.x) > QUAD_TARGET_DIST || fabsf(d.y) > QUAD_TARGET_DIST || fabsf(d.z) > QUAD_TARGET_DIST)
                continue;

            Box box = c->getBoundingBoxLocal();
            box.expand(vec3(QUAD_RADIUS, 0.0f, QUAD_RADIUS));
            vec3 p = d.rotateY(c->angle.y);
            if (p.x < box.min.x || p.x > box.max.x || p.z < box.min.z || p.z > box.max.z || p.y < box.min.y || p.y > box.max.y)
                continue;

            Character *enemy = (Character*)c;
            if (enemy->health <= 0.0f || enemy->flying)
                continue;
            vec3 dir = vec3(tsin(rotY) / 16384.0f, 0.0f, tcos(rotY) / 16384.0f);
            for (int j = 0; j < 3; j++)
                enemy->addBlood(vec3(enemy->pos.x + randf() * 128.0f - 64.0f, float(y - 256) - randf() * 128.0f, enemy->pos.z + randf() * 128.0f - 64.0f), dir * float(speed));
            enemy->hit(enemy->health + 1.0f, driver ? (Controller*)driver : (Controller*)this);
        }
    }

    int dynamics() {
        Pos flOld, frOld, blOld, brOld;
        int hflOld = testHeight( QUAD_FRONT, -QUAD_SIDE, flOld);
        int hfrOld = testHeight( QUAD_FRONT,  QUAD_SIDE, frOld);
        int hblOld = testHeight(-QUAD_FRONT, -QUAD_SIDE, blOld);
        int hbrOld = testHeight(-QUAD_FRONT,  QUAD_SIDE, brOld);
        Pos old = { x, y, z };
        blOld.y = min(blOld.y, hblOld);
        brOld.y = min(brOld.y, hbrOld);
        flOld.y = min(flOld.y, hflOld);
        frOld.y = min(frOld.y, hfrOld);

        if (y <= floor - 256) {
            rotY += extraRot + turn;
        } else {
            if (turn < -QUAD_UNDO_TURN)
                turn += QUAD_UNDO_TURN;
            else if (turn > QUAD_UNDO_TURN)
                turn -= QUAD_UNDO_TURN;
            else
                turn = 0;
            rotY += turn + extraRot;

            int16 rot = int16(rotY - momentum);
            if (rot < -QUAD_MOMENTUM_TURN) {
                if (rot < -QUAD_MAX_MOMENTUM)
                    momentum = rotY + QUAD_MAX_MOMENTUM;
                else
                    momentum -= QUAD_MOMENTUM_TURN;
            } else if (rot > QUAD_MOMENTUM_TURN) {
                if (rot > QUAD_MAX_MOMENTUM)
                    momentum = rotY - QUAD_MAX_MOMENTUM;
                else
                    momentum += QUAD_MOMENTUM_TURN;
            } else
                momentum = rotY;
        }

        x += (speed * tsin(momentum)) >> 14;
        z += (speed * tcos(momentum)) >> 14;

        int slip = (QUAD_SLIP * tsin(rotX)) >> 14;
        if (abs(slip) > QUAD_SLIP / 2) {
            x -= (slip * tsin(rotY)) >> 14;
            z -= (slip * tcos(rotY)) >> 14;
        }

        slip = (QUAD_SLIP_SIDE * tsin(rotZ)) >> 14;
        if (abs(slip) > QUAD_SLIP_SIDE / 2) {
            x += (slip * tcos(rotY)) >> 14;
            z -= (slip * tsin(rotY)) >> 14;
        }

        int movedX = x, movedZ = z;
        runOver();

        int rot = 0;
        Pos p;
        if (testHeight(-QUAD_FRONT, -QUAD_SIDE, p) < blOld.y - 256) rot  = doShift(p, blOld);
        if (testHeight(-QUAD_FRONT,  QUAD_SIDE, p) < brOld.y - 256) rot += doShift(p, brOld);
        if (testHeight( QUAD_FRONT, -QUAD_SIDE, p) < flOld.y - 256) rot += doShift(p, flOld);
        if (testHeight( QUAD_FRONT,  QUAD_SIDE, p) < frOld.y - 256) rot += doShift(p, frOld);

        int16 room = getRoomIndex();
        Pos cur = { x, y, z };
        if (getHeight(room, cur) < y - 256)
            doShift(cur, old);

        extraRot = rot;

        int hit = getCollisionAnim(movedX, movedZ);
        if (hit) {
            int dx = x - old.x, dz = z - old.z;
            int newSpeed = (dx * tsin(momentum) + dz * tcos(momentum)) >> 14;

            if (driver && speed > QUAD_MAX_SPEED + QUAD_ACCEL && newSpeed < speed - QUAD_ACCEL)
                driver->hit(float((speed - newSpeed) / 2));

            if (speed > 0 && newSpeed < speed)
                speed = max(newSpeed, 0);
            else if (speed < 0 && newSpeed > speed)
                speed = min(newSpeed, 0);

            if (speed < QUAD_MAX_BACK)
                speed = QUAD_MAX_BACK;
        }
        return hit;
    }

    bool userControl(int input, int height, int &newPitch) {
        // classic TR3: ACTION accelerates, JUMP brakes/reverses, DASH boosts; also support FORTH/BACK like Snowmobile
        bool gas   = (input & (Character::ACTION | Character::FORTH)) != 0;
        bool brake = (input & (Character::JUMP | Character::BACK)) != 0;
        bool boost = (input & Character::DASH) != 0;
        bool left  = (input & Character::LEFT) != 0;
        bool right = (input & Character::RIGHT) != 0;

        if (y < height - 256) {
            if (gas || brake) {
                newPitch = pitch + 50;
                return true;
            }
            return false;
        }

        bool pull = false;
        newPitch = speed + (height - y);

        if ((left && !brake) || (right && brake))
            turn = max(turn - QUAD_TURN, -QUAD_MAX_TURN);
        if ((right && !brake) || (left && brake))
            turn = min(turn + QUAD_TURN, QUAD_MAX_TURN);

        // stationary handbrake turbo rev (hold DASH + gas while stopped, release DASH to burst forward)
        if (speed == 0 && boost && gas && !brake) {
            revCharge = min(revCharge + 1, QUAD_REV_MAX);
            newPitch  = 60 + revCharge * 2;
            return true;
        }

        if (revCharge > 0 && !boost && gas && !brake) {
            speed = min(QUAD_FAST_SPEED, QUAD_MAX_SPEED + (revCharge * (QUAD_FAST_SPEED - QUAD_MAX_SPEED)) / QUAD_REV_MAX);
            revCharge = 0;
            game->playSound(SND_TR3_QUAD_ACCEL, pos, Sound::PAN);
            newPitch = speed;
            return true;
        }
        if (!boost)
            revCharge = 0;

        if (brake && !gas) {
            if (speed > 0) {
                speed = max(0, speed - QUAD_BRAKE);
            } else {
                if (speed > QUAD_MAX_BACK)
                    speed += QUAD_REVERSE;
                pull = true;
            }
        } else if (gas) {
            int maxSpeed = boost ? QUAD_FAST_SPEED : ((input & Character::WALK) ? QUAD_SLOW_SPEED : QUAD_MAX_SPEED);
            if (speed < maxSpeed)
                speed += QUAD_ACCEL * speed / (2 * maxSpeed) + QUAD_ACCEL / 2;
            else if (speed > maxSpeed + QUAD_SLOWDOWN)
                speed -= QUAD_SLOWDOWN;
            pull = true;
        } else if (speed >= 0 && speed < QUAD_MIN_SPEED && (left || right)) {
            speed = QUAD_MIN_SPEED;
            pull = true;
        } else if (speed > QUAD_SLOWDOWN) {
            speed -= QUAD_SLOWDOWN;
            if ((rand() & 0x7F) < speed)
                pull = true;
        } else if (speed < -QUAD_SLOWDOWN) {
            speed += QUAD_SLOWDOWN;
        } else {
            speed = 0;
        }

        return pull;
    }

    bool canGetOff(bool left) {
        int rot = rotY + (left ? 0x4000 : -0x4000);
        vec3 p = vec3(float(x - ((QUAD_GET_OFF_DIST * tsin(rot)) >> 14)), float(y), float(z - ((QUAD_GET_OFF_DIST * tcos(rot)) >> 14)));

        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), p, info);
        if (info.floor == TR::NO_FLOOR * 256.0f || abs(info.slantX) > 2 || abs(info.slantZ) > 2 || (info.slantX && info.slantZ))
            return false;
        if (fabsf(info.floor - y) > 512.0f)
            return false;
        if (info.ceiling - y > -762.0f || info.floor - info.ceiling < 762.0f)
            return false;
        return true;
    }

    void playEngine(bool pulling) {
        if (pulling) {
            Sound::stop(SND_TR3_QUAD_IDLE, &pos);
            Sound::Sample *s = game->playSound(SND_TR3_QUAD_MOVING, pos, Sound::PAN | Sound::UNIQUE);
            if (s) s->pitch = clamp(0.75f + float(abs(pitch)) / float(QUAD_FAST_SPEED) * 0.65f, 0.5f, 1.6f);
        } else {
            Sound::stop(SND_TR3_QUAD_MOVING, &pos);
            game->playSound(SND_TR3_QUAD_IDLE, pos, Sound::PAN | Sound::UNIQUE);
        }
    }

    void stopSounds() {
        Sound::stop(SND_TR3_QUAD_IDLE, &pos);
        Sound::stop(SND_TR3_QUAD_MOVING, &pos);
    }

    virtual void step() {
        int hit = dynamics();

        Pos fl, fr;
        int hfl = testHeight(QUAD_FRONT, -QUAD_SIDE, fl);
        int hfr = testHeight(QUAD_FRONT,  QUAD_SIDE, fr);
        int16 room = getRoomIndex();
        Pos cur = { x, y, z };
        int height = getHeight(room, cur);

        int s = driver ? driver->animation.state : STATE_STILL;
        bool dead = driver && (driver->health <= 0.0f || s == STATE_FALLOFF || s == STATE_DEATH || s == STATE_FALL_DEATH);

        int newPitch = 0;
        if (!driver || isSubmerged()) {
            drive = 0;
            hit   = 0;
        } else if (!control) {
            drive = -1;
            hit   = 0;
        } else {
            drive = userControl(driver->health > 0.0f ? driver->input : 0, height, newPitch) ? 1 : 0;
        }

        if (drive > 0)
            pitch += (newPitch - pitch) >> 2;
        else
            pitch = 0;

        if (driver && !isSubmerged()) {
            if (drive >= 0)
                playEngine(drive > 0);
        } else {
            stopSounds();
        }

        floor     = height;
        leftFall  = doDynamics(hfl, leftFall,  fl.y);
        rightFall = doDynamics(hfr, rightFall, fr.y);
        fallSpeed = doDynamics(height, fallSpeed, y);

        height = (fr.y + fl.y) / 2;
        int xr = tatan(QUAD_FRONT, y - height);
        int zr = tatan(QUAD_SIDE, height - fl.y);
        rotX += (int16(xr - rotX)) >> 1;
        rotZ += (int16(zr - rotZ)) >> 1;

        room = getRoomIndex();
        level->getSector(room, vec3(float(x), float(y - 16), float(z)));
        if (room >= 0 && room < level->roomsCount) {
            roomIndex = room;
            if (level->rooms[roomIndex].flags.water) {
                flags.unused |= FLAG_SUBMERGED;
                speed         = 0;
                stopSounds();
            }
        }

        collide = dead ? 0 : hit;
    }

    void mount(Character *lara) {
        driver    = lara;
        control   = false;
        goal      = STATE_STILL;
        revCharge = 0;
        collide   = 0;
        activate();
    }

    void dismount() {
        driver    = NULL;
        control   = false;
        speed     = 0;
        revCharge = 0;
        collide   = 0;
        stopSounds();
        animation.setAnim(ANIM_STILL);
        drive = 0;
    }

    virtual void setSaveData(const SaveEntity &data) {
        Controller::setSaveData(data);
        driver  = NULL;
        control = false;
        reset();
        animation.setAnim(ANIM_STILL);
    }

    void syncAnim(int index, int frame) {
        if (index >= 0 && index < ANIM_COUNT)
            animation.setAnim(index, -frame);
    }

    virtual void update() {
        if (!driver && (!isSubmerged() || y >= floor)) {
            deactivate();
            return;
        }
        updateSteps();
        updateLights();
    }
};

#endif
