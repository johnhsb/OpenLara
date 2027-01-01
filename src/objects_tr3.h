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

// TR3 periodic horizontal wall flame jet (PARTICLE_FIRE_4 / FLAME_EMITTER_SIDE): placed facing into the wall, it shoots
// out along -getDir() as the original FLAME_SIDE: 60 frames resting, then 64 frames burning (its phase from 128 down by 2)
// with the jet growing to 2048 in the first 32. It finds Lara in a box along the jet from 512 behind the emitter, 256 to
// each side, against her body from 384 over to 128 under the emitter, and sets her on fire (she is only singed in the
// last 9 frames), as M_TR3_SideFlameDetection
#define SIDE_FLAME_PUFFS        24
#define SIDE_FLAME_BURN         128     // the phase of a burst, 2 a frame
#define SIDE_FLAME_REST         60      // frames between bursts
#define SIDE_FLAME_REST_RAPIDS  120
#define SIDE_FLAME_LENGTH       2048
#define SIDE_FLAME_HALF_WIDTH   256
#define SIDE_FLAME_DAMAGE       5.0f
#define SIDE_FLAME_LIGHT_RADIUS 3584.0f

struct SideFlame : Controller {

    struct Puff {
        vec3  pos, prev, vel;
        float sizeStart, sizeEnd;
        int   life, lifeMax;
    } puffs[SIDE_FLAME_PUFFS];

    vec3        dir, origin;
    int         phase;  // flag1 of the original: the burst, from 128 down by 2 a frame
    int         rest;   // flag2: the frames left resting
    float       tick;
    bool        on;
    EffectLight light;

    SideFlame(IGame *game, int entity) : Controller(game, entity), phase(0), rest(0), tick(0.0f), on(false) {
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

        bool wasOn = on;
        Character *lara = (Character*)game->getLara(origin);

        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;
            if (rest > 0)
                rest--;
            else if (phase > 0)
                phase -= 2;
            else {
                phase = SIDE_FLAME_BURN;
                rest  = level->id == TR::LVL_TR3_RAPIDS ? SIDE_FLAME_REST_RAPIDS : SIDE_FLAME_REST;
            }
            on = rest == 0 && phase > 0;

            if (on)
                spawnPuff();

            if (lara && lara->health > 0.0f && !lara->burn)
                burnLara(lara);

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
    }

    // the reach of the jet this frame (none while it rests), as the original: growing over the first 32 frames of a burst
    int jetLength() const {
        if (rest > 0)
            return 0;
        if (phase < 64)
            return SIDE_FLAME_LENGTH;
        return (SIDE_FLAME_BURN - phase) << 5;
    }

    // M_TR3_SideFlameDetection: Lara in the box along the jet, from 512 behind the emitter, at the height of the flame
    void burnLara(Character *lara) {
        int length = jetLength();
        if (!length)
            return;
        vec3  o      = pos - dir * 512.0f;
        vec3  d      = lara->pos - o;
        float along  = d.x * dir.x + d.z * dir.z;
        float across = d.x * -dir.z + d.z * dir.x;
        if (along < 0.0f || along > float(length) || fabsf(across) > SIDE_FLAME_HALF_WIDTH)
            return;
        Box box = lara->getBoundingBoxLocal();
        if (lara->pos.y + box.min.y > pos.y + 128.0f || lara->pos.y + box.max.y < pos.y - 384.0f)
            return;
        if (phase >= 18)
            Flame::catchFire(game, lara);
        else
            lara->hit(SIDE_FLAME_DAMAGE, this);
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
#define SHOAL_SPRITE        10      // of MISC_SPRITES: two piranhas, a fish in each half, the next one has two tropical fish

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
    bool  hostile;
    bool  on;
    int   leaderAngle, leaderSpeed, angleTime, speedTime;
    int   hitWait;
    float tick;

    PiranhaShoal(IGame *game, int entity) : Controller(game, entity), hostile(true), on(false), hitWait(0), tick(0.0f) {
        hostile    = (getEntity().type == TR::Entity::ENEMY_PIRANHAS);
        anchor     = pos;
        anchorRoom = getRoomIndex();
        // the range comes with the level in the original (SetupShoal); for other TR3 levels derive it from the water pool bounds
        if (level->id == TR::LVL_TR3_JUNGLE) {
            range = vec3(10.0f, 3.0f, 22.0f) * 256.0f;
        } else {
            const TR::Room &r = level->rooms[anchorRoom];
            float minX = float(r.info.x + 1024);
            float maxX = float(r.info.x + (r.xSectors - 1) * 1024);
            float minZ = float(r.info.z + 1024);
            float maxZ = float(r.info.z + (r.zSectors - 1) * 1024);
            for (int i = 0; i < r.portalsCount; i++) {
                const TR::Room &adj = level->rooms[r.portals[i].roomIndex];
                if (!adj.flags.water)
                    continue;
                float aMinX = float(adj.info.x + 1024);
                float aMaxX = float(adj.info.x + (adj.xSectors - 1) * 1024);
                float aMinZ = float(adj.info.z + 1024);
                float aMaxZ = float(adj.info.z + (adj.zSectors - 1) * 1024);
                if (anchor.z >= aMinZ && anchor.z <= aMaxZ) {
                    minX = min(minX, aMinX);
                    maxX = max(maxX, aMaxX);
                }
                if (anchor.x >= aMinX && anchor.x <= aMaxX) {
                    minZ = min(minZ, aMinZ);
                    maxZ = max(maxZ, aMaxZ);
                }
            }
            float rx = clamp(min(anchor.x - minX, maxX - anchor.x), 256.0f, 4096.0f);
            float rz = clamp(min(anchor.z - minZ, maxZ - anchor.z), 256.0f, 4096.0f);
            float ry = clamp((float(r.info.yBottom) - anchor.y) * 0.5f, 256.0f, 1024.0f);
            range = vec3(rx, ry, rz);
        }
    }

    bool inShoalWater(Character *lara) const {
        if (!lara || lara->health <= 0.0f)
            return false;
        int16 r = lara->getRoomIndex();
        if (!level->rooms[r].flags.water) {
            if (lara->stand != Character::STAND_ONWATER && lara->stand != Character::STAND_UNDERWATER)
                return false;
            level->getSector(r, lara->pos + vec3(0.0f, 64.0f, 0.0f));
            if (!level->rooms[r].flags.water)
                return false;
        }
        return isNearRoom(anchorRoom, r);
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
        // Check if a dropped raptor carcass is in the water (Crash Site puzzle, as in original CarcassItem)
        Controller *carcass = NULL;
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.type == TR::Entity::ENEMY_RAPTOR_HUNG && e.controller && ((Controller*)e.controller)->isActive()) {
                int r = ((Controller*)e.controller)->getRoomIndex();
                if (r >= 0 && r < level->roomsCount && level->rooms[r].flags.water) {
                    carcass = (Controller*)e.controller;
                    break;
                }
            }
        }
        bool attack = hostile && (carcass != NULL || inShoalWater(lara));
        vec3 targetPos = carcass ? carcass->pos : (lara ? lara->pos : anchor);

        if (hitWait)
            hitWait--;

        Fish &l = fish[0];
        for (int i = 0; i <= SHOAL_FISH; i++) {
            fish[i].prev      = fish[i].pos;
            fish[i].anglePrev = fish[i].angle;
        }

        if (attack) {
            l.angle     = angleTo(targetPos.x - (anchor.x + l.pos.x), targetPos.z - (anchor.z + l.pos.z));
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
                float dx = p.x - targetPos.x, dz = p.z - targetPos.z, dy = fabsf(p.y - targetPos.y);
                if (dx * dx + dz * dz <= SQR(SHOAL_BITE_RANGE) && dy <= SHOAL_BITE_RANGE) {
                    if (!hitWait) {
                        game->addEntity(TR::Entity::BLOOD, carcass ? carcass->getRoomIndex() : lara->getRoomIndex(), p);
                        hitWait = SHOAL_BLOOD_WAIT;
                    }
                    if (!carcass && lara)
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
                f.destY = attack ? (targetPos.y - anchor.y + float(rnd(0xFF))) : (randf() * range.y);
            f.pos.y += (f.destY - f.pos.y) / 16.0f;
        }
    }

    virtual void update() {
        // TR3 uses the trigger timer (0..7) as the shoal index in SetupShoal, not a deactivation countdown
        if ((flags.active == TR::ACTIVE) == bool(flags.reverse)) {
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

        // both kinds of piranhas swim in a shoal, the tropical fish of a shoal are all of the kind of its number (S_DrawFish)
        int shoal = (timer > 0.0f && timer < 1.0f) ? 1 : int(timer); // a trigger timer of 1 is less than a second here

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
            mesh->addDynSpriteTri(seq.sStart + SHOAL_SPRITE + (hostile ? 0 : 1),
                                  short3(int16(p.x), int16(p.y), int16(p.z)),
                                  short3(int16(back.x), int16(back.y - size), int16(back.z)),
                                  short3(int16(back.x), int16(back.y + size), int16(back.z)),
                                  ((hostile ? i : shoal) & 1) != 0, Color32(c, c, c, 255));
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
#define QUAD_FATAL_FALL     240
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
        // original TR3 (tomb3 quadbike.cpp): IN_ACTION accelerates, IN_JUMP brakes/reverses, IN_SPRINT handbrake
        bool gas   = (input & Character::ACTION) != 0;
        bool brake = (input & Character::JUMP) != 0;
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

        // tomb3 quadbike.cpp:1212-1285: steering only applies while moving (speed > 0 or speed < 0), never in place
        if (speed > 0) {
            if (left)  turn = max(turn - QUAD_TURN, -QUAD_MAX_TURN);
            if (right) turn = min(turn + QUAD_TURN,  QUAD_MAX_TURN);
        } else if (speed < 0) {
            if (right) turn = max(turn - QUAD_TURN, -QUAD_MAX_TURN);
            if (left)  turn = min(turn + QUAD_TURN,  QUAD_MAX_TURN);
        }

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
            if (level->rooms[roomIndex].flags.water || level->rooms[roomIndex].flags.swamp) {
                flags.unused |= FLAG_SUBMERGED;
                speed         = 0;
                stopSounds();
            }
        }

        collide = dead ? 0 : hit;
    }

    void explode() {
        stopSounds();
        flags.unused   |= FLAG_SUBMERGED;
        visibleMask     = 0;
        flags.invisible = true;
        speed           = 0;
        game->shakeCamera(0.8f);
        game->playSound(TR::SND_EXPLOSION, pos, Sound::PAN);
        game->addEntity(TR::Entity::EXPLOSION, getRoomIndex(), pos);
        if (getRoom().flags.water)
            game->addEntity(TR::Entity::WATER_SPLASH, getRoomIndex(), pos);
        deactivate();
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

// TR3 vertical flame emitters:
// - PARTICLE_FIRE_1: continuous tall bonfire / flame column (FLAME_EMITTER_BIG), lights the room
// - PARTICLE_FIRE_3: floor fire jet (FLAME_EMITTER_JET)
// Both burn Lara as the original flame (FLAME_BIG / FLAME_JET): only near the emitter itself, within 600 across and with
// the emitter at the height of her body (Controller::nearPoint, Lara_IsNearItem); the rising flames hurt nothing, so a shelf over the fire is safe
#define FIRE_EMITTER_PUFFS          24
#define FIRE_EMITTER_CYCLE          120     // 60 ticks ON + 60 ticks OFF at 30 Hz (PARTICLE_FIRE_3)
#define FIRE_EMITTER_ON_TIME        60
#define FIRE_EMITTER_LIGHT_RADIUS   4096.0f
#define FIRE_EMITTER_NEAR           600     // M_DAMAGE_PROXIMITY
#define FIRE_EMITTER_IGNITE         450     // she catches fire this close (dist < 202500)
#define FIRE_EMITTER_DAMAGE         5.0f    // M_TOO_NEAR_DAMAGE of TR3, a frame at 30 Hz
#define FIRE_EMITTER_IGNITE_WAIT    100     // frames it leaves her alone once it set her on fire

struct FireEmitter : Controller {

    struct Puff {
        vec3  pos, prev, vel;
        float sizeStart, sizeEnd;
        int   life, lifeMax;
    } puffs[FIRE_EMITTER_PUFFS];

    bool        periodic;
    bool        on;
    int         cycle;
    float       tick;
    int         counter; // frames left before it may burn Lara again
    EffectLight light;

    FireEmitter(IGame *game, int entity) : Controller(game, entity), on(false), cycle(FIRE_EMITTER_CYCLE), tick(0.0f), counter(0) {
        memset(puffs, 0, sizeof(puffs));
        // tomb3 traps.cpp:348-374, 452-472: FLAME_EMITTER3 (PARTICLE_FIRE_3) is continuous flickering floor fire, not periodic
        periodic = false;
    }

    virtual ~FireEmitter() {
        light.off(level, entity);
        Sound::stop(TR::SND_FLAME, &pos);
    }

    void spawnPuff() {
        for (int i = 0; i < FIRE_EMITTER_PUFFS; i++) {
            Puff &p = puffs[i];
            if (p.life > 0)
                continue;
            float spread = periodic ? 32.0f : 64.0f;
            p.pos       = pos + vec3((randf() - 0.5f) * spread * 2.0f, -32.0f - randf() * 32.0f, (randf() - 0.5f) * spread * 2.0f);
            p.prev      = p.pos;
            p.vel       = vec3((randf() - 0.5f) * (periodic ? 12.0f : 16.0f),
                               -(periodic ? (56.0f + randf() * 32.0f) : (24.0f + randf() * 20.0f)),
                               (randf() - 0.5f) * (periodic ? 12.0f : 16.0f));
            p.sizeStart = periodic ? (64.0f + randf() * 24.0f) : (80.0f + randf() * 32.0f);
            p.sizeEnd   = periodic ? (160.0f + randf() * 48.0f) : (144.0f + randf() * 48.0f);
            p.life      = p.lifeMax = periodic ? (18 + (rand() & 7)) : (24 + (rand() & 11));
            return;
        }
    }

    virtual void update() {
        if (!isActive()) {
            if (on) {
                on = false;
                memset(puffs, 0, sizeof(puffs));
                light.off(level, entity);
                Sound::stop(TR::SND_FLAME, &pos);
            }
            return;
        }

        bool wasOn = on;
        Character *lara = (Character*)game->getLara(pos);

        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;
            if (periodic) {
                if (--cycle <= 0)
                    cycle = FIRE_EMITTER_CYCLE;
                on = cycle > (FIRE_EMITTER_CYCLE - FIRE_EMITTER_ON_TIME);
            } else
                on = true;

            if (on)
                spawnPuff();

            if (counter > 0)
                counter--;
            else if (on && lara && lara->health > 0.0f && lara->nearPoint(pos, FIRE_EMITTER_NEAR)) {
                lara->hit(FIRE_EMITTER_DAMAGE, this);
                float dx = lara->pos.x - pos.x, dz = lara->pos.z - pos.z;
                if (dx * dx + dz * dz < float(FIRE_EMITTER_IGNITE * FIRE_EMITTER_IGNITE)) {
                    counter = FIRE_EMITTER_IGNITE_WAIT;
                    Flame::catchFire(game, lara);
                }
            }

            for (int i = 0; i < FIRE_EMITTER_PUFFS; i++) {
                Puff &p = puffs[i];
                if (p.life <= 0)
                    continue;
                p.life--;
                p.prev   = p.pos;
                p.vel.x *= 0.94f;
                p.vel.z *= 0.94f;
                p.vel.y  = p.vel.y * 0.96f - 1.2f;
                p.pos   += p.vel;
            }
        }

        if (on) {
            game->playSound(TR::SND_FLAME, pos, Sound::PAN | Sound::UNIQUE);
            light.set(level, entity, getRoomIndex(), pos - vec3(0.0f, 384.0f, 0.0f), FIRE_LIGHT_COLOR * (0.85f + randf() * 0.2f), FIRE_EMITTER_LIGHT_RADIUS);
        } else if (wasOn) {
            light.off(level, entity);
            Sound::stop(TR::SND_FLAME, &pos);
        }

    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (getEntity().modelIndex >= 0)
            return;

        const TR::SpriteSequence &seq = level->spriteSequences[-(getEntity().modelIndex + 1)];

        for (int i = 0; i < FIRE_EMITTER_PUFFS; i++) {
            Puff &p = puffs[i];
            if (p.life <= 0)
                continue;
            float lived = float(p.lifeMax - p.life) + tick;
            float k     = clamp(lived / float(p.lifeMax), 0.0f, 1.0f);
            vec3  c     = k < 0.35f ? vec3(255.0f, 224.0f, 96.0f).lerp(vec3(255.0f, 104.0f, 20.0f), k / 0.35f)
                                    : vec3(255.0f, 104.0f, 20.0f).lerp(vec3(0.0f), (k - 0.35f) / 0.65f);
            float m = max(c.x, max(c.y, c.z));
            int   f = m < 16.0f ? 3 : (m < 64.0f ? 2 : (m < 96.0f ? 1 : 0));
            vec3  v = p.prev.lerp(p.pos, tick) - Core::viewPos.xyz();
            if (fabsf(v.x) > 30000.0f || fabsf(v.y) > 30000.0f || fabsf(v.z) > 30000.0f)
                continue;
            float s = lerp(p.sizeStart, p.sizeEnd, k) * (k < 0.8f ? 1.0f : max(0.1f, (1.0f - k) / 0.2f));
            Color32 color(uint8(clamp(c.x * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.y * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.z * 0.5f, 0.0f, 255.0f)), 255);
            mesh->addDynSpriteSized(seq.sStart + min(f, int(seq.sCount) - 1), short3(int16(v.x), int16(v.y), int16(v.z)), int16(max(1.0f, s)), color);
        }
    }
};

// TR3 smoke & steam emitters:
// - PARTICLE_SMOKE_1: white smoke plume
// - PARTICLE_SMOKE_2: dark smoke plume (chimneys, engines, wreckage)
// - PARTICLE_SMOKE_3: rising steam cloud
// - PARTICLE_SMOKE_4: a green haze of gas hanging over the floor (ControlGhostGasEmitter)
#define SMOKE_EMITTER_PUFFS 20

struct SmokeEmitter : Controller {

    struct Puff {
        vec3  pos, prev, vel;
        float sizeStart, sizeEnd;
        int   life, lifeMax;
    } puffs[SMOKE_EMITTER_PUFFS];

    bool  steam;
    bool  gas;
    bool  dark;
    int   frame;
    float tick;

    SmokeEmitter(IGame *game, int entity) : Controller(game, entity), frame(rand() & 31), tick(0.0f) {
        memset(puffs, 0, sizeof(puffs));
        TR::Entity::Type t = getEntity().type;
        steam = (t == TR::Entity::PARTICLE_SMOKE_3);
        gas   = (t == TR::Entity::PARTICLE_SMOKE_4);
        dark  = (t == TR::Entity::PARTICLE_SMOKE_2);
    }

    void spawnPuff() {
        for (int i = 0; i < SMOKE_EMITTER_PUFFS; i++) {
            Puff &p = puffs[i];
            if (p.life > 0)
                continue;
            if (gas) {
                p.pos       = pos + vec3((randf() - 0.5f) * 512.0f, -264.0f - randf() * 16.0f, (randf() - 0.5f) * 1024.0f);
                p.vel       = vec3((randf() - 0.5f) * 8.0f, -0.05f, (randf() - 0.5f) * 8.0f);
                p.sizeStart = p.sizeEnd = 200.0f + randf() * 64.0f;
                p.life      = p.lifeMax = 64 + (rand() & 7);
            } else {
                p.pos       = pos + vec3((randf() - 0.5f) * 96.0f, -32.0f, (randf() - 0.5f) * 96.0f);
                p.vel       = vec3((randf() - 0.5f) * 10.0f, -(14.0f + randf() * 14.0f), (randf() - 0.5f) * 10.0f);
                p.sizeStart = 64.0f + randf() * 32.0f;
                p.sizeEnd   = 240.0f + randf() * 96.0f;
                p.life      = p.lifeMax = 40 + (rand() & 15);
                if (steam) {
                    p.vel.y *= 0.5f;
                    p.life   = p.lifeMax = 72 + (rand() & 15);
                }
            }
            p.prev = p.pos;
            return;
        }
    }

    virtual void update() {
        if (!isActive()) {
            memset(puffs, 0, sizeof(puffs));
            return;
        }

        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;
            frame++;
            if (!(frame & (steam ? 7 : 3)))
                spawnPuff();

            for (int i = 0; i < SMOKE_EMITTER_PUFFS; i++) {
                Puff &p = puffs[i];
                if (p.life <= 0)
                    continue;
                p.life--;
                p.prev   = p.pos;
                p.vel.x *= 0.96f;
                p.vel.z *= 0.96f;
                if (!gas)
                    p.vel.y = p.vel.y * 0.98f - (steam ? 0.2f : 0.4f);
                p.pos   += p.vel;
            }
        }
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (getEntity().modelIndex >= 0)
            return;

        const TR::SpriteSequence &seq = level->spriteSequences[-(getEntity().modelIndex + 1)];
        vec3 baseColor = dark ? vec3(76.0f, 76.0f, 84.0f) : vec3(156.0f, 164.0f, 176.0f);
        if (steam)
            baseColor *= 0.75f;
        if (gas)
            baseColor = vec3(58.0f, 156.0f, 8.0f);

        for (int i = 0; i < SMOKE_EMITTER_PUFFS; i++) {
            Puff &p = puffs[i];
            if (p.life <= 0)
                continue;
            float lived = float(p.lifeMax - p.life) + tick;
            float k     = clamp(lived / float(p.lifeMax), 0.0f, 1.0f);
            float alpha = (k < 0.2f ? (k / 0.2f) : (1.0f - (k - 0.2f) / 0.8f));
            vec3  c     = baseColor * alpha;
            int   f     = clamp(int(k * 3.0f), 0, min(3, int(seq.sCount) - 1));
            vec3  v     = p.prev.lerp(p.pos, tick) - Core::viewPos.xyz();
            if (fabsf(v.x) > 30000.0f || fabsf(v.y) > 30000.0f || fabsf(v.z) > 30000.0f)
                continue;
            float s = lerp(p.sizeStart, p.sizeEnd, k);
            Color32 color(uint8(clamp(c.x * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.y * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.z * 0.5f, 0.0f, 255.0f)), 255);
            mesh->addDynSpriteSized(seq.sStart + f, short3(int16(v.x), int16(v.y), int16(v.z)), int16(max(1.0f, s)), color);
        }
    }
};

// TR3 dynamic room lights (objlight.cpp of the original), all but the first have nothing to see but their light:
// - LIGHT_1 (STROBE_LIGHT)    : alarm lamp, turns about, throws its light on the walls around and rings
// - LIGHT_2 (ELECTRICAL_LIGHT): fluorescent tube, flickers on
// - LIGHT_3 (ON_OFF_LIGHT)    : steady white light
// - LIGHT_4 (PULSE_LIGHT)     : amber light growing and shrinking
// - LIGHT_5 (EXTRA_LIGHT1)    : beacon, a short white flash every two seconds
// The originals of the other colours do nothing and no level has them, they stay steady here.
#define SND_TR3_ALARM           208
#define TR3_LIGHT_RADIUS        4096.0f
#define STROBE_TURN             (16.0f * DEG2RAD)       // in a frame
#define STROBE_LIGHT_ANGLE      (123.75f * DEG2RAD)     // of the light to the lamp
#define STROBE_RANGE            8192.0f
#define STROBE_WALL_OFFSET      128.0f                  // of the light from the wall it falls on, to light it up
#define STROBE_RING_FRAMES      32
#define STROBE_ALARM_FRAMES     1800                    // in Area 51 it stops then, till a laser is touched again
#define STROBE_SPOT_ID          0x10000                 // the second light of the lamp
#define BEACON_FRAMES           64
#define BEACON_FLASH            3

struct DynamicLight : Controller {
    float       time;       // since the last frame of the original (30 per second)
    int         frame;      // frames since the light went on
    float       pulse;
    vec3        color;
    float       radius;
    EffectLight light;
    EffectLight spot;

    DynamicLight(IGame *game, int entity) : Controller(game, entity), time(0.0f), frame(0), pulse(0.0f), color(0.0f), radius(TR3_LIGHT_RADIUS) {}

    virtual ~DynamicLight() {
        turnOff();
    }

    void turnOff() {
        light.off(level, entity);
        spot.off(level, entity | STROBE_SPOT_ID);
    }

    static int random(int mask) {
        return rand() & mask;
    }

    void nextFrame() {
        switch (getEntity().type) {
            case TR::Entity::LIGHT_1 :
                if (frame % STROBE_RING_FRAMES == 0)
                    game->playSound(SND_TR3_ALARM, pos, Sound::PAN);
                if (++frame > STROBE_ALARM_FRAMES) {
                    flags.unused = 0;
                    frame = 0;
                }
                break;
            case TR::Entity::LIGHT_2 : {
                int rg, b;
                if (frame < 16) {
                    rg = random(7) << 2;
                    b  = rg + random(3);
                    frame++;
                } else if (frame < 96) {
                    rg = ((frame & 15) && random(7)) ? random(7) : (24 - random(7));
                    b  = rg + random(3);
                    frame++;
                } else if (frame < 160) {
                    rg = 12 - random(3);
                    b  = rg + random(3);
                    if (!random(31) && frame > 128)
                        frame = 160;
                    else
                        frame++;
                } else {
                    rg = 31 - random(3);
                    b  = 31 - random(1);
                }
                color = vec3(float(rg), float(rg), float(b)) * (8.0f / 255.0f);
                break;
            }
            case TR::Entity::LIGHT_4 : {
                pulse += 4.0f * DEG2RAD;
                float size = min(31.0f, fabsf(sinf(pulse)) * 32.0f);
                if (size < 8.0f) {
                    size   = 8.0f;
                    pulse += 11.25f * DEG2RAD;
                }
                pulse  = clampAngle(pulse);
                radius = size * 256.0f;
                color  = vec3(1.0f, 96.0f / 255.0f, 0.0f);
                break;
            }
            case TR::Entity::LIGHT_5 :
                frame = (frame + 1) % BEACON_FRAMES;
                if (frame < BEACON_FLASH) {
                    float rg = float(255 - random(3));
                    color = vec3(rg, rg, float(255 - random(31))) * (1.0f / 255.0f);
                } else
                    color = vec3(0.0f);
                break;
            default :
                color = vec3(1.0f);
        }
    }

    void updateStrobe() {
        angle.y = clampAngle(angle.y + STROBE_TURN * 30.0f * Core::deltaTime);

        float a = angle.y + STROBE_LIGHT_ANGLE;
        vec3 dir(sinf(a), 0.0f, cosf(a));

        TR::Location from, to;
        from.room = getRoomIndex();
        from.pos  = pos - vec3(0.0f, 512.0f, 0.0f);
        level->getSector(from.room, from.pos);
        to.room   = from.room;
        to.pos    = from.pos + dir * STROBE_RANGE;

        // a room shows its first light only: that on the wall goes before that around the lamp
        turnOff();
        if (!trace(from, to))
            spot.set(level, entity | STROBE_SPOT_ID, to.room, to.pos - dir * STROBE_WALL_OFFSET, vec3(1.0f, 64.0f / 255.0f, 0.0f), 2048.0f);
        light.set(level, entity, getRoomIndex(), pos + dir * 256.0f - vec3(0.0f, 768.0f, 0.0f), vec3(1.0f, 96.0f / 255.0f, 0.0f), 1536.0f);
    }

    virtual void update() {
        bool strobe = getEntity().type == TR::Entity::LIGHT_1;

        if (!isActive()) {
            if (!strobe)
                frame = 0;
            turnOff();
            return;
        }

        if (strobe && level->id == TR::LVL_TR3_AREA51 && !flags.unused) { // waits for the lasers
            turnOff();
            return;
        }

        time += 30.0f * Core::deltaTime;
        while (time >= 1.0f) {
            time -= 1.0f;
            nextFrame();
        }

        if (strobe) {
            updateStrobe();
            return;
        }

        light.off(level, entity); // the light of a room only grows
        if (color.x > 0.0f || color.z > 0.0f)
            light.set(level, entity, getRoomIndex(), pos, color, radius);
    }
};

// TR3 generic triggered animated props (ANIMATING_1..6): flags, fans, machinery, shrine props
struct AnimatingObject : Controller {
    AnimatingObject(IGame *game, int entity) : Controller(game, entity) {}

    virtual bool isCollider() {
        return true;
    }

    virtual void update() {
        if (isActive()) {
            updateAnimation(true);
            updateLights(true);
        } else {
            updateLights(false);
        }
    }
};

// TR3 TrapSkeleton (OID 94): in Coastal Village a one-shot springing spiked skeleton/log ambush trap
// (a[0] st=0 -> a[1] st=1 swings out -> a[2] st=0 rests); in Antarctica a looping triggered mechanical trap
// (a[0] st=0 -> a[1] st=1 -> a[2] st=1 loops until deactivated). Deals damage on contact while in state 1.
#define TRAP_SKELETON_DAMAGE    400.0f  // a tick

struct TrapSkeleton : Controller {
    TrapSkeleton(IGame *game, int entity) : Controller(game, entity) {}

    virtual void update() {
        animation.setState(isActive() ? 1 : 0);

        if (state == 1) {
            Character *lara = (Character*)game->getLara(pos);
            if (lara && lara->health > 0.0f && touchLara(this, lara)) {
                lara->hit(TRAP_SKELETON_DAMAGE * 30.0f * Core::deltaTime, this);
                game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), lara->pos - vec3(0.0f, 384.0f, 0.0f));
            }
        }
        updateAnimation(true);
    }
};

// TR3 Crash Site Hanging Raptor Carcass (CARCASS / ENEMY_RAPTOR_HUNG, CarcassControl):
// Falls when triggered, tumbles into water with a splash, and distracts piranha shoals once submerged.
struct Carcass : Controller {
    float fallSpeed;
    float tickAccum;
    bool  landed;

    Carcass(IGame *game, int entity) : Controller(game, entity), fallSpeed(0.0f), tickAccum(0.0f), landed(false) {}

    // any shot of Lara or a blast knocks it down (SmashItem of the original), nothing does it twice
    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (flags.active == TR::ACTIVE)
            return;
        flags.active = TR::ACTIVE;
        activate();
    }

    virtual void update() {
        if (!isActive() || landed)
            return;

        tickAccum += Core::deltaTime * 30.0f;
        while (tickAccum >= 1.0f && !landed) {
            tickAccum -= 1.0f;
            int16 oldRoom = getRoomIndex();
            bool  wasWater = (oldRoom >= 0 && oldRoom < level->roomsCount) && level->rooms[oldRoom].flags.water;

            pos.y += fallSpeed;
            level->getSector(roomIndex, pos); // follows it down through the rooms into the water
            TR::Level::FloorInfo info;
            getFloorInfo(roomIndex, pos, info);

            bool isWater = (roomIndex >= 0 && roomIndex < level->roomsCount) && level->rooms[roomIndex].flags.water;

            float floorH = info.floor - 64.0f;
            if (pos.y >= floorH) {
                pos.y     = floorH;
                fallSpeed = 0.0f;
                angle.z   = 135.0f * DEG2RAD;
                landed    = true;
                break;
            }

            float rotStep = (isWater ? fallSpeed * 8.0f : fallSpeed * 2.0f) * (PI * 2.0f / 65536.0f);
            angle.z = min(135.0f * DEG2RAD, angle.z + rotStep);

            fallSpeed = min(wasWater ? 64.0f : 512.0f, fallSpeed + (isWater ? 1.0f : 8.0f));

            if (isWater && !wasWater) {
                float surf = float(level->rooms[roomIndex].info.yTop);
                game->waterDrop(vec3(pos.x, surf, pos.z), 192.0f, 0.5f);
                game->addEntity(TR::Entity::WATER_SPLASH, roomIndex, vec3(pos.x, surf, pos.z));
                game->playSound(TR::SND_WATER_SPLASH, pos, Sound::PAN);
                fallSpeed = 16.0f;
                pos.y     = surf + 1.0f;
            }
        }
        updateLights();
    }
};

// TR3 Crash Site Raptor Emitter (RAPTOR_EMITTER / RESPAWN_RAPTOR, InitialiseRaptorEmitter / RaptorEmitterControl):
// Sends out the 3 raptors kept for it (marked with AI_MODIFY) again and again, one every 255 ticks while Lara is more than
// 4096 away. The timer of its trigger is the number of raptors to send, it doesn't run with the time.
struct RaptorEmitter : Controller {
    int   raptorIdx[3];
    int   raptorCount;
    bool  scanned;
    float cooldown;

    RaptorEmitter(IGame *game, int entity) : Controller(game, entity), raptorCount(0), scanned(false) {
        raptorIdx[0] = raptorIdx[1] = raptorIdx[2] = -1;
        cooldown = float(96 * (entity & 3)) / 30.0f;
    }

    virtual void update() {
        if (flags.active != TR::ACTIVE || timer <= 0.0f)
            return;

        if (!scanned) {
            scanned = true;
            for (int i = 0; i < level->entitiesBaseCount && raptorCount < 3; i++) {
                const TR::Entity &e = level->entities[i];
                if (e.type != TR::Entity::ENEMY_RAPTOR)
                    continue;
                // Check if co-located with an AI_MODIFY marker
                bool hasModify = false;
                for (int j = 0; j < level->entitiesBaseCount; j++) {
                    const TR::Entity &m = level->entities[j];
                    if (m.type == TR::Entity::AI_MODIFY && m.room == e.room && m.x == e.x && m.z == e.z) {
                        hasModify = true;
                        break;
                    }
                }
                if (hasModify)
                    raptorIdx[raptorCount++] = i;
            }
            return;
        }

        if (raptorCount == 0)
            return;

        // Find a raptor that wasn't sent yet or lies dead
        int slot = -1;
        for (int i = 0; i < raptorCount; i++) {
            Character *c = (Character*)level->entities[raptorIdx[i]].controller;
            if (c && (c->flags.active != TR::ACTIVE || (c->health <= 0.0f && c->flags.state != TR::Entity::asActive))) {
                slot = raptorIdx[i];
                break;
            }
        }
        if (slot < 0)
            return;

        Controller *lara = game->getLara(pos);
        if (lara) {
            float dx = lara->pos.x - pos.x;
            float dz = lara->pos.z - pos.z;
            if (dx * dx + dz * dz < 4096.0f * 4096.0f)
                return;
        }

        if (cooldown > 0.0f) {
            cooldown -= Core::deltaTime;
            return;
        }

        cooldown = 255.0f / 30.0f;
        timer    = max(0.0f, timer - 1.0f);

        Character *r = (Character*)level->entities[slot].controller;
        r->pos       = pos;
        r->angle     = angle;
        r->roomIndex = getRoomIndex();
        r->health    = 90.0f;
        r->flags.active = TR::ACTIVE;
        r->animation.setAnim(0);
        r->deactivate(true);
        r->activate();
    }
};

// TR3 Crash Site Mounted Cannon (BIGGUN / BIG_GUN, BigGunInitialise / BigGunCollision / BigGunControl / FireBigGun):
// Lara mounts with Action (dist^2 <= 30000), aims yaw (+/- 544 * 45 units) & pitch (RotX 0..59, default 30),
// fires rockets (26 tick cooldown) with Action, and dismounts with Roll after returning pitch to 30.
struct BigGun : Controller {

    enum {
        STATE_GETON  = 0,
        STATE_GETOFF = 1,
        STATE_UPDOWN = 2,
        STATE_RECOIL = 3,
    };

    Character *driver;
    int        rotX;       // 0..59, neutral = 30
    int        rotY;       // -544..544 (45 TR units per step)
    int        rotYAdd;
    float      startAngleY;
    float      fireCount;  // seconds remaining on 26-tick cooldown
    int        gunFlags;   // 1 = aiming, 2 = centering to dismount, 4 = dismounting
    float      tickAccum;

    BigGun(IGame *game, int entity) : Controller(game, entity),
        driver(NULL), rotX(30), rotY(0), rotYAdd(0), startAngleY(angle.y), fireCount(0.0f), gunFlags(0), tickAccum(0.0f) {}

    bool canMount(Character *lara) const {
        if (driver || !lara || lara->health <= 0.0f || lara->stand != Character::STAND_GROUND)
            return false;
        float dx = lara->pos.x - pos.x;
        float dz = lara->pos.z - pos.z;
        return (dx * dx + dz * dz) <= 30000.0f && fabsf(lara->pos.y - pos.y) < 512.0f;
    }

    void mount(Character *lara) {
        driver    = lara;
        gunFlags  = 0;
        rotX      = 30;
        rotYAdd   = 0;
        fireCount = 0.0f;
        tickAccum = 0.0f;
        animation.setAnim(0);
        activate();
    }

    void dismount() {
        driver    = NULL;
        gunFlags  = 0;
        rotYAdd   = 0;
        fireCount = 0.0f;
        deactivate();
    }

    void fireRocket() {
        vec3 muzzle = (getModel() && getModel()->mCount > 2) ? (getJoint(2) * vec3(0.0f, 0.0f, 256.0f)) : (pos + getDir() * 256.0f);
        float pitchRad = float(32 - rotX) * DEG2RAD;
        vec3 dir(sinf(angle.y) * cosf(pitchRad), -sinf(pitchRad), cosf(angle.y) * cosf(pitchRad));
        Projectile *rocket = (Projectile*)game->addEntity(TR::Entity::BULLET_ROCKET, getRoomIndex(), muzzle, 0);
        if (rocket) {
            rocket->mounted = true;
            rocket->launch(driver ? (Controller*)driver : (Controller*)this, dir.normal(), 60.0f);
        }
        game->playSound(TR::SND_EXPLOSION, muzzle, Sound::PAN);
        for (int i = 0; i < 4; i++)
            game->addEntity(TR::Entity::SMOKE, getRoomIndex(), muzzle + vec3(randf() * 64.0f - 32.0f, randf() * 64.0f - 32.0f, randf() * 64.0f - 32.0f));
        getRoom().addDynLight(entity, vec4(muzzle, 0.0f), vec4(1.0f, 0.7f, 0.25f, 1.0f / 3072.0f));
    }

    void syncAnim(int index, int frame) {
        if (getModel() && index >= 0)
            animation.setAnim(index, -frame);
    }

    virtual void update() {
        if (!driver) {
            deactivate();
            return;
        }
        updateLights();
    }
};

// TR3 Madubu Gorge Kayak (KAYAK / VEHICLE_KAYAK, KayakInitialise / KayakCollision / KayakControl / KayakToBackground):
// Uses shared Vehicle fixed 30 Hz step dynamics, river current sink forces, paddle propulsion, waterfall landing damage,
// and LARA_UPV (slot 11) animations for mounting, paddling, and dismounting.
#define KAYAK_MAX_VEL       0x380000
#define KAYAK_FRICTION      0x8000
#define KAYAK_ROT_FRICTION  0x50000
#define KAYAK_NO_HEIGHT     (TR::NO_FLOOR * 256)
#define KAYAK_WAKE_HEIGHT   20.0f   // over the water
#define KAYAK_TRAP_DAMAGE   5.0f    // a tick for each trap
#define KAYAK_TRAP_RADIUS   256.0f

struct Kayak : Vehicle {

    enum {
        STATE_BACK      = 0,
        STATE_POSE      = 1,
        STATE_LEFT      = 2,
        STATE_RIGHT     = 3,
        STATE_CLIMBIN   = 4,
        STATE_DEATHIN   = 5,
        STATE_FORWARD   = 6,
        STATE_ROLL      = 7,
        STATE_DROWNIN   = 8,
        STATE_JUMPOUT   = 9,
        STATE_TURNL     = 10,
        STATE_TURNR     = 11,
        STATE_CLIMBINR  = 12,
        STATE_CLIMBOUTL = 13,
        STATE_CLIMBOUTR = 14,
    };

    enum {
        ANIM_BACK      = 2,
        ANIM_SIT_DOWN  = 4,
        ANIM_DEATH     = 5,
        ANIM_JUMPOUT   = 14,
        ANIM_POSE      = 16,
        ANIM_CLIMBIN_R = 3,
        ANIM_CLIMBOUTL = 24,
        ANIM_RAPIDS_DROWN = 25, // Lara without the kayak
        ANIM_TURNL     = 26,
        ANIM_TURNR     = 27,
        ANIM_CLIMBIN_L = 28,
        ANIM_CLIMBOUTR = 32,
    };

    int   vel;
    int   rot;
    int   fallL, fallR, fallF;
    int   waterY;
    bool  trueWater;
    bool  forwardMode;
    bool  turnMode;
    int   curVelX, curVelZ;
    int   rippleTick;
    int   animIndex, animFrame, animPrev;   // the frames of the driver since the last update
    int   strokes;                          // in a row on the same side
    int   exitSide;                         // -1 left, 1 right
    bool  paddle;                           // the driver has taken it, she sits in the hull
    int   turnDir;                          // the paddle held in the water turns the moving kayak

    Kayak(IGame *game, int entity) : Vehicle(game, entity),
        vel(0), rot(0), fallL(0), fallR(0), fallF(0), waterY(0), trueWater(true),
        forwardMode(false), turnMode(false), curVelX(0), curVelZ(0), rippleTick(0),
        animIndex(-1), animFrame(-1), animPrev(-1), strokes(0), exitSide(0), paddle(false), turnDir(0) {
        reset();
    }

    void reset() {
        resetPos();
        speed = fallSpeed = vel = rot = fallL = fallR = fallF = curVelX = curVelZ = 0;
        waterY = y;
    }

    virtual void setSaveData(const SaveEntity &data) {
        Controller::setSaveData(data);
        driver  = NULL;
        control = false;
        reset();
        animation.setAnim(0);
    }

    // a game saved on the river goes on there, the motion is kept with Lara: the speed, the fall and the turn
    void restore(const vec3 &motion) {
        bool water;
        Pos  p = { x, y, z };
        int  height = getSurface(p, water);
        if (height != KAYAK_NO_HEIGHT)
            waterY = water ? height - 5 : height;
        trueWater = water;
        vel       = int(motion.x * 65536.0f);
        rot       = int(motion.z * 65536.0f);
        fallSpeed = fallL = fallR = fallF = int(motion.y);
        paddle    = true;
    }

    vec3 getMotion() const {
        return vec3(float(vel) / 65536.0f, float(fallSpeed), float(rot) / 65536.0f);
    }

    // the only traps that hurt her in the kayak, by the box of the hull (KayakToBaddieCollision)
    void hitTraps() {
        Box hull = getBoundingBoxLocal();
        for (int i = 0; i < level->entitiesCount && driver->health > 0.0f; i++) {
            const TR::Entity &e = level->entities[i];
            Controller *c = (Controller*)e.controller;
            if (!c || c->flags.invisible)
                continue;
            switch (e.type) {
                case TR::Entity::TRAP_SPIKES           :
                case TR::Entity::DART                  :
                case TR::Entity::TRAP_SLAM             : break;
                case TR::Entity::TRAP_WALL_KNIFE_BLADE :
                case TR::Entity::TRAP_BLADE_WALL       : if (c->animation.state == 1) continue; break; // at rest
                case TR::Entity::TRAP_ICICLES          : if (c->animation.state == 3) continue; break; // on the floor
                default : continue;
            }
            vec3 d = vec3(float(x), float(y), float(z)) - c->pos;
            if (fabsf(d.x) >= 2048.0f || fabsf(d.y) >= 2048.0f || fabsf(d.z) >= 2048.0f || !isNearRoom(getRoomIndex(), c->getRoomIndex()))
                continue;
            Box box = c->getBoundingBoxLocal();
            if (d.y + hull.max.y <= box.min.y || d.y + hull.min.y >= box.max.y)
                continue;
            d = d.rotateY(c->angle.y);
            if (d.x < box.min.x - KAYAK_TRAP_RADIUS || d.x > box.max.x + KAYAK_TRAP_RADIUS ||
                d.z < box.min.z - KAYAK_TRAP_RADIUS || d.z > box.max.z + KAYAK_TRAP_RADIUS)
                continue;
            driver->hit(KAYAK_TRAP_DAMAGE, c, TR::HIT_BLADE);
        }
    }

    int canMount(Character *lara) const {
        if (driver || !lara || lara->health <= 0.0f)
            return 0;
        if (lara->stand != Character::STAND_GROUND && lara->stand != Character::STAND_ONWATER)
            return 0;
        float dx = lara->pos.x - pos.x;
        float dz = lara->pos.z - pos.z;
        if (dx * dx + dz * dz > 130000.0f || fabsf(lara->pos.y - pos.y) > 512.0f)
            return 0;
        float relAng = clampAngle(atan2f(pos.x - lara->pos.x, pos.z - lara->pos.z) - angle.y);
        return (relAng >= 0.0f) ? -1 : 1;
    }

    void mount(Character *lara) {
        driver      = lara;
        control     = false;
        forwardMode = false;
        turnMode    = false;
        animIndex   = -1;
        strokes     = 0;
        turnDir     = 0;
        paddle      = false;
        waterY      = y;
        activate();
    }

    void dismount() {
        driver  = NULL;
        control = false;
        vel     = 0;
        rot     = 0;
        speed   = 0;
        deactivate();
    }

    void trackFrame(int index, int frame) {
        if (index != animIndex) {
            animPrev = -1;
            strokes  = 0;
        } else // the strokes go on from the frame 2 again
            animPrev = frame < animFrame ? -1 : animFrame;
        animIndex = index;
        animFrame = frame;
        if (passedFrame(2))
            strokes++;
    }

    bool passedFrame(int frame) const {
        return animPrev < frame && animFrame >= frame;
    }

    void stroke(int side) { // on the left (-1) it turns left, as in the original
        int r = turnMode ? 0x1000000 : (forwardMode ? 0x800000 : 0xC00000);
        int m = (forwardMode || turnMode) ? 0x1000000 : 0xC00000;
        rot = side < 0 ? max(-m, rot - r) : min(m, rot + r);
        if (!turnMode)
            vel += forwardMode ? 0x180000 : 0x100000;
    }

    // the water, or the floor (the rapids) where there is none
    int getSurface(const Pos &p, bool &water) {
        vec3  v    = vec3(float(p.x), float(p.y), float(p.z));
        int16 room = getRoomIndex();
        level->getSector(room, v);
        TR::Room::Sector *ws = level->getWaterLevelSector(room, v);
        water = ws != NULL;
        if (ws)
            return int(level->getWaterSurface(ws, v));
        room = getRoomIndex();
        return getHeight(room, p);
    }

    // the same under a point of the hull
    int testHeight(int xOff, int zOff, Pos &p) {
        int s = tsin(rotY), c = tcos(rotY);
        p.x = x + ((xOff * c + zOff * s) >> 14);
        p.y = y + ((xOff * tsin(rotZ)) >> 14) - ((zOff * tsin(rotX)) >> 14);
        p.z = z + ((zOff * c - xOff * s) >> 14);
        bool water;
        int  height = getSurface(p, water);
        return height == KAYAK_NO_HEIGHT ? height : height - 5;
    }

    // not in a current, nor onto a bank or into a wall (CanGetOut)
    bool canGetOut(int side) {
        Pos p;
        return !curVelX && !curVelZ && y <= testHeight(side * 768, 0, p);
    }

    int kayakDynamics(int h, int fs, int &py) {
        if (h <= py) {
            int kick = (h - py) << 2;
            if (kick < -80) kick = -80;
            fs += (kick - fs) >> 3;
            if (py > h) py = h;
        } else {
            py += fs;
            if (py <= h)
                fs += 6;
            else {
                py = h;
                fs = 0;
            }
        }
        return fs;
    }

    void applyCurrent() {
        // Apply water sink current if Lara/Kayak is over a sink trigger (as in DoCurrent)
        int16 r = getRoomIndex();
        TR::Level::FloorInfo info;
        getFloorInfo(r, vec3(float(x), float(y), float(z)), info);
        if (info.trigCmdCount > 0 && info.trigCmd) {
            for (int i = 0; i < info.trigCmdCount; i++) {
                const TR::FloorData::TriggerCommand &cmd = info.trigCmd[i];
                if (cmd.action == TR::Action::FLOW && cmd.args < level->camerasCount) {
                    const TR::Camera &sink = level->cameras[cmd.args];
                    float dx = float(sink.x - x);
                    float dz = float(sink.z - z);
                    float len = sqrtf(dx * dx + dz * dz);
                    if (len > 1.0f) {
                        float sp = float(sink.room) * 1024.0f; // 4 units a tick for each of its speed
                        int tx = int((dx / len) * sp);
                        int tz = int((dz / len) * sp);
                        curVelX += (tx - curVelX) >> 4;
                        curVelZ += (tz - curVelZ) >> 4;
                    }
                    x += curVelX >> 8;
                    z += curVelZ >> 8;
                    return;
                }
            }
        }
        curVelX -= curVelX >> (abs(curVelX) > 16 ? 4 : (abs(curVelX) > 8 ? 3 : 2));
        curVelZ -= curVelZ >> (abs(curVelZ) > 16 ? 4 : (abs(curVelZ) > 8 ? 3 : 2));
        if (abs(curVelX) < 4) curVelX = 0;
        if (abs(curVelZ) < 4) curVelZ = 0;
        x += curVelX >> 8;
        z += curVelZ >> 8;
    }

    virtual void step() {
        int oldFall = fallSpeed;

        if (turnDir) {
            if (vel >= 0) {
                rot = clamp(rot + turnDir * 0x200000, -0x1000000, 0x1000000);
                vel = max(0, vel - KAYAK_FRICTION);
            } else {
                rot -= turnDir * 0x200000;
                vel = min(0, vel + KAYAK_FRICTION);
            }
        }

        if (vel > 0) {
            vel = max(0, vel - KAYAK_FRICTION);
        } else if (vel < 0) {
            vel = min(0, vel + KAYAK_FRICTION);
        }
        vel   = clamp(vel, -KAYAK_MAX_VEL, KAYAK_MAX_VEL);
        speed = vel >> 16;

        if (rot < 0)
            rot = min(0, rot + KAYAK_ROT_FRICTION);
        else if (rot > 0)
            rot = max(0, rot - KAYAK_ROT_FRICTION);

    // the hull, from the bow to the stern (KayakToBackground)
        static const int hull[8][2] = { { 0, 1024 }, { -96, 512 }, { 96, 512 }, { -128, 128 }, { 128, 128 }, { -128, -320 }, { 128, -320 }, { 0, -640 } };

        Pos old = { x, y, z }, hullOld[8], front, left, right, p;
        for (int i = 0; i < 8; i++) {
            int height = testHeight(hull[i][0], hull[i][1], hullOld[i]);
            hullOld[i].y = min(hullOld[i].y, height);
        }
        int hf = testHeight(   0, 1024, front);
        int hl = testHeight(-128,  128, left);
        int hr = testHeight( 128,  128, right);

        rotY = int16(rotY + (rot >> 16));
        x += (speed * tsin(rotY)) >> 14;
        z += (speed * tcos(rotY)) >> 14;
        applyCurrent();

        fallL     = kayakDynamics(hl, fallL, left.y);
        fallR     = kayakDynamics(hr, fallR, right.y);
        fallF     = kayakDynamics(hf, fallF, front.y);
        fallSpeed = kayakDynamics(waterY, fallSpeed, y);

        rotX = int16(tatan(1024, y - front.y));
        rotZ = int16(tatan(128, ((right.y + left.y) >> 1) - left.y));

        int movedX = x, movedZ = z, shift = 0;
        for (int i = 7; i >= 0; i--)
            if (testHeight(hull[i][0], hull[i][1], p) < hullOld[i].y - 64)
                shift += doShift(p, hullOld[i]);
        rotY = int16(rotY + shift);

        Pos cur = { x, y, z };
        int height = getSurface(cur, trueWater);
        if (height < y - 64) {
            doShift(cur, old);
            cur.x  = x;
            cur.z  = z;
            height = getSurface(cur, trueWater);
        }

        if (height == KAYAK_NO_HEIGHT) { // in a wall, back to where it was
            cur.x  = x = old.x;
            cur.y  = y = old.y;
            cur.z  = z = old.z;
            height = getSurface(cur, trueWater);
        }

        if (getCollisionAnim(movedX, movedZ)) { // a wall takes its speed
            int push = (((x - old.x) * tsin(rotY) + (z - old.z) * tcos(rotY)) >> 14) << 8;
            if ((vel > 0 && push < vel) || (vel < 0 && push > vel))
                vel = push;
            vel = max(vel, -KAYAK_MAX_VEL);
        }

        int16 r = getRoomIndex();
        level->getSector(r, vec3(float(x), float(y), float(z)));

        if (height != KAYAK_NO_HEIGHT)
            waterY = trueWater ? height - 5 : height;

        int damage = oldFall - fallSpeed;
        if (damage > 128 && fallSpeed == 0 && height != KAYAK_NO_HEIGHT) { // onto the rapids too, they are a floor
            if (damage > 160 && driver)
                driver->hit(float((damage - 160) << 3), this);
            if (trueWater)
                game->waterDrop(vec3(float(x), float(waterY), float(z)), 192.0f, 0.5f);
            if (game->getWaterFX())
                game->getWaterFX()->addKayakSplash(vec3(float(x), float(waterY), float(z)), float(damage));
            game->playSound(TR::SND_WATER_SPLASH, pos, Sound::PAN);
        }

        if (r >= 0 && r < level->roomsCount)
            roomIndex = r;

        if (driver)
            hitTraps();

        rippleTick++;
        if (trueWater && (rippleTick & 7) == 0 && (speed != 0 || curVelX != 0 || curVelZ != 0))
            game->waterDrop(vec3(float(x), float(waterY), float(z)), 96.0f, 0.2f);

        WaterFX *waterFX = game->getWaterFX();
        if (waterFX) {
            vec3 p = vec3(float(x), float(y), float(z));
            waterFX->addKayakWake(p, float(rotY) * (PI / 32768.0f), float(waterY) - KAYAK_WAKE_HEIGHT, speed >= 0, speed != 0 || curVelX != 0 || curVelZ != 0, trueWater, rippleTick);
            if (!trueWater && fallSpeed < 20) // over the rapids, they are no water room
                waterFX->addKayakMist(p, quat(vec3(0.0f, 1.0f, 0.0f), float(rotY) * (PI / 32768.0f)) *
                                    quat(vec3(1.0f, 0.0f, 0.0f), float(rotX) * (PI / 32768.0f)) *
                                    quat(vec3(0.0f, 0.0f, 1.0f), float(rotZ) * (PI / 32768.0f)), rippleTick);
        }
    }

    void syncAnim(int index, int frame) {
        if (getModel() && index >= 0)
            animation.setAnim(index, -frame);
    }

    virtual void update() {
        if (!driver) {
            deactivate();
            return;
        }
        updateSteps();
        updateLights();
    }
};

// The mine cart and the propeller of TR3 (rides_tr3.h): Lara runs them, their steps are the ones of the original, 30 a
// second, and they are drawn on the way between two of them
struct Lara;

struct Ride : Vehicle {
    int   animIndex, animFrame, animPrev;   // of the driver since the last step
    bool  hand;                             // she has the hand of her model of the ride (with a tool in it)
    Pos   last;                             // where it was and how it was turned a step before
    int   lastX, lastY, lastZ;
    int32 saved[10];
    bool  hasSave;

    Ride(IGame *game, int entity) : Vehicle(game, entity), animIndex(-1), animFrame(-1), animPrev(-1), hand(false), hasSave(false) {
        settle();
    }

    virtual float getSink() const { return 0.0f; } // it is drawn that much under its place

    void settle() {
        resetPos();
        y -= int(getSink());
        keepLast();
    }

    void keepLast() {
        last.x = x;
        last.y = y;
        last.z = z;
        lastX  = rotX;
        lastY  = rotY;
        lastZ  = rotZ;
    }

    virtual void setSaveData(const SaveEntity &data) {
        Controller::setSaveData(data);
        driver  = NULL;
        control = false;
        hand    = false;
        settle();
        animation.setAnim(0);
        hasSave = data.extraSize == sizeof(data.extra.ride);
        if (hasSave)
            memcpy(saved, data.extra.ride.value, sizeof(saved));
    }

    virtual bool getSaveData(SaveEntity &data) {
        Controller::getSaveData(data);
        if (driver) {
            memset(&data.extra.ride, 0, sizeof(data.extra.ride));
            keep(data.extra.ride.value);
            data.extraSize = sizeof(data.extra.ride);
        }
        return true;
    }

    virtual void keep(int32 *value) const {}
    virtual void restore(const int32 *value) {}

    virtual int  getOn(Lara *lara) = 0; // the animation Lara gets on with, or -1
    virtual void begin(Lara *lara) {}
    virtual void tick(Lara *lara) = 0;
    virtual void follow(Lara *lara) {}  // every frame, once she is moved along

    void mount(Character *lara) {
        driver    = lara;
        animIndex = -1;
        settle();
        activate();
    }

    virtual void dismount() {
        driver = NULL;
        hand   = false;
        speed  = 0;
        deactivate();
    }

    void trackFrame(int index, int frame) {
        animPrev  = (index != animIndex || frame < animFrame) ? -1 : animFrame;
        animIndex = index;
        animFrame = frame;
    }

    bool passed(int frame) const {
        return animPrev < frame && animFrame >= frame;
    }

    void place() {
        float t = clamp(stepTime * 30.0f, 0.0f, 1.0f);
        pos   = vec3(float(last.x), float(last.y), float(last.z)).lerp(vec3(float(x), float(y), float(z)), t);
        pos.y += getSink();
        angle = vec3(lastX + int16(rotX - lastX) * t, lastY + int16(rotY - lastY) * t, lastZ + int16(rotZ - lastZ) * t) * (PI / 32768.0f);
    }

    void moveRoom() {
        int16 room = getRoomIndex();
        level->getSector(room, vec3(float(x), float(y), float(z)));
        roomIndex = room;
    }

    void syncAnim(int index, int frame) {
        if (getModel() && index >= 0)
            animation.setAnim(index, -frame);
    }

    virtual void update() {
        if (!driver)
            deactivate();
        else
            updateLights();
    }
};

// TR3 KILL_ALL_TRIGGERS (KillAllCurrentItems): in Madubu Gorge it lies behind a stretch of the river with no way back, the
// creatures, the flames, the falls and the traps set off there are gone for good, so they don't go on out of sight. The one
// at the door of Puna ends the earthquake too. Coastal Village and Temple Ruins keep theirs
struct KillAllTriggers : Controller {
    KillAllTriggers(IGame *game, int entity) : Controller(game, entity) {}

    virtual void update() {
        if (level->id == TR::LVL_TR3_RAPIDS || level->id == TR::LVL_TR3_TRIBOSS) {
            for (int i = 0; i < level->entitiesBaseCount; i++) {
                const TR::Entity &e = level->entities[i];
                Controller *c = (Controller*)e.controller;
                if (!c || c->flags.active != TR::ACTIVE || c->flags.reverse || c->flags.state != TR::Entity::asActive)
                    continue;
                if (e.isEnemy()) {
                    c->flags.invisible = true;
                    c->deactivate(true);
                } else if (e.type == TR::Entity::WATERFALL || e.type == TR::Entity::TRAP_WALL_KNIFE_BLADE || e.type == TR::Entity::TRAP_DART_EMITTER ||
                           e.type == TR::Entity::EARTHQUAKE || e.type == TR::Entity::TRAP_SPINDLE || e.type == TR::Entity::TRAP_SPIKES_CEILING ||
                           (e.type >= TR::Entity::PARTICLE_FIRE_1 && e.type <= TR::Entity::PARTICLE_FIRE_4))
                    c->flags.active = 0; // they go out by themselves
            }
        }
        flags.active = 0;
        deactivate(true);
    }
};

// TR3 Bat Swarm Emitter (Madubu Gorge, Aldwych, All Hallows): one-shot emitter spawning 32 ambient flapping
// bats that fly along the emitter heading, accelerate and climb, and play SFX_BATS_1 (tomb3 BatEmitterControl).
#define BAT_SWARM_COUNT     32
#define BAT_SWARM_SPRITE    12      // of MISC_SPRITES: the body in a half, a wing in the other
#define SND_TR3_BATS_1      169

struct BatSwarm : Controller {
    struct Bat {
        vec3  pos, prev;
        float angle, anglePrev;
        float speed;
        float wing, wingPrev; // 64 is a full beat
        float life;
        bool  active;
    };

    Bat   bats[BAT_SWARM_COUNT];
    bool  spawned;
    float tick;
    int16 leaderRoom; // the swarm is seen while the room of its first bat is

    BatSwarm(IGame *game, int entity) : Controller(game, entity), spawned(false), tick(0.0f) {
        memset(bats, 0, sizeof(bats));
        leaderRoom = getRoomIndex();
    }

    void spawn() {
        spawned = true;
        float baseAng = angle.y - PI * 0.5f;
        for (int i = 0; i < BAT_SWARM_COUNT; i++) {
            Bat &b = bats[i];
            b.pos    = pos + vec3((randf() - 0.5f) * 512.0f, 1.0f + randf() * 255.0f, (randf() - 0.5f) * 512.0f);
            b.angle  = baseAng + (randf() - 0.5f) * (PI / 16.0f);
            b.speed  = 64.0f + randf() * 31.0f;
            b.wing   = randf() * 64.0f;
            b.life   = 144.0f + randf() * 7.0f;
            b.active = true;
            b.prev      = b.pos;
            b.anglePrev = b.angle;
            b.wingPrev  = b.wing;
        }
    }

    bool step() { // a tick of the original, false when all are gone
        bool anyAlive = false;

        for (int i = 0; i < BAT_SWARM_COUNT; i++) {
            Bat &b = bats[i];
            if (!b.active) continue;

            b.prev      = b.pos;
            b.anglePrev = b.angle;
            b.wingPrev  = b.wing;

            if ((i & 3) == 0 && (rand() & 7) == 0)
                game->playSound(SND_TR3_BATS_1, b.pos, Sound::PAN);

            b.pos.x -= cosf(b.angle) * b.speed * 0.25f;
            b.pos.z += sinf(b.angle) * b.speed * 0.25f;
            b.pos.y -= float(rand() & 3);
            b.wing  += 11.0f;

            if (b.life < 128.0f) {
                b.pos.y -= 4.0f + float(i >> 1);
                if ((rand() & 3) == 0) {
                    b.angle += (randf() - 0.5f) * (PI / 8.0f);
                    b.speed += float(rand() & 3);
                }
            }
            b.speed = min(300.0f, b.speed + 12.0f);
            b.life -= 0.5f;

            if (b.life <= 0.0f)
                b.active = false;
            else
                anyAlive = true;
        }

        if (bats[0].active)
            level->getSector(leaderRoom, bats[0].pos);

        return anyAlive;
    }

    virtual void update() {
        if (!spawned)
            spawn();

        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;
            if (!step()) {
                deactivate();
                return;
            }
        }
    }

    // it has no model, so the level draws it apart from the other items: a body and two beating wings, a triangle each
    void renderBats(MeshBuilder *mesh, const vec3 &viewPos) {
        static const vec3  points[5]     = { vec3(-192, 0, -48), vec3(-192, 0, 48), vec3(96, 0, 0), vec3(-144, 0, -192), vec3(-144, 0, 192) };
        static const uint8 tris[3][3]    = { { 0, 1, 2 }, { 3, 0, 2 }, { 1, 4, 2 } };
        static const uint8 corners[3][3] = { { 0, 2, 3 }, { 1, 0, 2 }, { 0, 1, 2 } };

        if (!spawned || flags.invisible || !level->rooms[leaderRoom].flags.visible)
            return;

        int16 m = level->getModelIndex(TR::Entity::MISC_SPRITES);
        if (m >= 0) return;
        const TR::SpriteSequence &seq = level->spriteSequences[-m - 1];
        if (seq.sCount <= BAT_SWARM_SPRITE)
            return;

        for (int i = 0; i < BAT_SWARM_COUNT; i++) {
            const Bat &b = bats[i];
            if (!b.active) continue;

            vec3 p = b.prev.lerp(b.pos, tick) - viewPos;
            if (fabsf(p.x) > 30000.0f || fabsf(p.y) > 30000.0f || fabsf(p.z) > 30000.0f)
                continue;

            float a    = b.anglePrev + (b.angle - b.anglePrev) * tick;
            float wing = sinf((b.wingPrev + (b.wing - b.wingPrev) * tick) * (PI * 2.0f / 64.0f));
            float c = cosf(a), s = sinf(a);

            short3 v[5];
            for (int j = 0; j < 5; j++) { // the body goes against the wings
                float y = (j < 3 ? wing * -16.0f : wing * 256.0f) - 512.0f;
                v[j] = short3(int16(p.x + points[j].x * c + points[j].z * s), int16(p.y + y), int16(p.z + points[j].z * c - points[j].x * s));
            }

            for (int j = 0; j < 3; j++) {
                short3 t[3] = { v[tris[j][0]], v[tris[j][1]], v[tris[j][2]] };
                mesh->addDynSpriteTri(seq.sStart + BAT_SWARM_SPRITE, t, corners[j], Color32(48, 80, 124, 255));
            }
        }
    }
};

// TR3 Electric Fence (Nevada Desert, City): invisible emitter spanning a thin lethal AABB along its facing
// with random cyan sparks and instant electrocution on contact (tomb3 ControlElectricFence).
struct ElectricFence : Controller {
    EffectLight light;
    float sparkTimer;

    ElectricFence(IGame *game, int entity) : Controller(game, entity), sparkTimer(0.0f) {
        flags.invisible = true;
    }

    virtual ~ElectricFence() {
        light.off(level, entity);
    }

    virtual void update() {
        if (flags.active != TR::ACTIVE) {
            light.off(level, entity);
            return;
        }

        Character *lara = (Character*)game->getLara(pos);
        if (!lara) return;
        if (fabsf(lara->pos.x - pos.x) > 20480.0f || fabsf(lara->pos.z - pos.z) > 20480.0f) {
            light.off(level, entity);
            return;
        }

        // Compute fence AABB & spark line from 90-degree orientation
        int dir = ((int(floorf((angle.y * RAD2DEG + 45.0f) / 90.0f)) % 4) + 4) % 4;
        float cx, cz, hx, hz, ex, ez, xa, za;
        switch (dir) {
            case 0 : cx = pos.x + 512.0f; cz = pos.z + 512.0f; hx = 1056.0f; hz =  128.0f; ex = cx - 992.0f; ez = cz;          xa = 1024.0f; za = 0.0f;    break;
            case 1 : cx = pos.x + 512.0f; cz = pos.z - 512.0f; hx =  128.0f; hz = 1056.0f; ex = cx;          ez = cz - 992.0f; xa = 0.0f;    za = 1024.0f; break;
            case 2 : cx = pos.x - 512.0f; cz = pos.z - 512.0f; hx = 1056.0f; hz =  128.0f; ex = cx - 992.0f; ez = cz;          xa = 1024.0f; za = 0.0f;    break;
            default: cx = pos.x - 512.0f; cz = pos.z + 512.0f; hx =  128.0f; hz = 1056.0f; ex = cx;          ez = cz - 992.0f; xa = 0.0f;    za = 1024.0f; break;
        }

        sparkTimer -= Core::deltaTime;
        if (sparkTimer <= 0.0f) {
            sparkTimer = 0.4f + randf() * 1.0f;
            vec3 sp(ex + randf() * xa * 2.0f, pos.y - randf() * 2560.0f, ez + randf() * za * 2.0f);
            if (level->id == TR::LVL_TR3_OFFICE)
                sp.y = pos.y - randf() * 32.0f;
            game->addEntity(TR::Entity::SPARKLES, getRoomIndex(), sp);
            light.set(level, entity, getRoomIndex(), sp, vec3(0.0f, 0.85f, 1.0f), 1536.0f);
        } else if (sparkTimer < 0.25f) {
            light.off(level, entity);
        }

        if (level->id != TR::LVL_TR3_OFFICE && lara->health > 0.0f) {
            if (lara->pos.x >= cx - hx && lara->pos.x <= cx + hx &&
                lara->pos.z >= cz - hz && lara->pos.z <= cz + hz &&
                lara->pos.y >= pos.y - 3072.0f && lara->pos.y <= pos.y + 32.0f) {
                lara->hit(1001.0f, this, TR::HIT_ELECTRIC);
                for (int i = 0; i < 6; i++) {
                    vec3 sp = lara->pos + vec3((randf() - 0.5f) * 512.0f, -randf() * 768.0f, (randf() - 0.5f) * 512.0f);
                    game->addEntity(TR::Entity::SPARKLES, lara->getRoomIndex(), sp);
                }
            }
        }
    }
};

// TR3 Security Laser Beams (High Security Compound, Area 51):
//   TRIPWIRE        (SECURITY_LASER_ALARM)  -> green,  0 dmg, alerts turrets & alarms
//   ELECTRIC_WIRE   (SECURITY_LASER_DEADLY) -> yellow, 10 HP/frame + blood + alerts
//   KILLER_TRIPWIRE (SECURITY_LASER_KILLER) -> orange-red, instant kill + blood + alerts
// (tomb3 LaserControl / S_DrawLaser).
struct SecurityLaser : Controller {
    enum { SHADES = 33 }; // the most of the points along a beam

    int   beamCount;
    float shades[SHADES]; // the flicker along the beams, 0..1
    float shadeTimer;
    EffectLight light;

    SecurityLaser(IGame *game, int entity) : Controller(game, entity), beamCount(1), shadeTimer(0.0f) {
        memset(shades, 0, sizeof(shades));
        blockBoxes(false);
    }

    virtual ~SecurityLaser() {
        light.off(level, entity);
    }

    static void triggerSecurityAlarm(IGame *game) {
        for (Controller *c = Controller::first; c; c = c->next) {
            TR::Entity::Type t = c->getEntity().type;
            if (t == TR::Entity::GUN_TURRET && c->flags.active == TR::ACTIVE) {
                c->flags.unused = 1; // really_active = 1
                c->activate();
            } else if (t == TR::Entity::LIGHT_1 && c->flags.active == TR::ACTIVE)
                c->flags.unused = 1; // the alarm lamps
        }
    }

    // the creatures keep out of the boxes it shines through (LaserSplitterToggle)
    void blockBoxes(bool block) {
        vec3  step = -getBeamOffset().normal() * 1024.0f;
        vec3  p    = pos;
        int16 room = getRoomIndex();
        for (int i = 0; i < 32; i++, p += step) {
            TR::Room::Sector *s = level->getSector(room, p);
            if (!s || s->boxIndex == TR::NO_BOX || !level->boxes[s->boxIndex].overlap.blockable)
                break;
            TR::Box &box = level->boxes[s->boxIndex];
            if (!i && bool(box.overlap.block) == block)
                break;
            box.overlap.block = block;
        }
    }

    vec3 getBeamOffset() const {
        int dir = ((int(floorf((angle.y * RAD2DEG + 45.0f) / 90.0f)) % 4) + 4) % 4;
        switch (dir) {
            case 0 : return vec3(   0.0f, 0.0f,  511.0f);
            case 1 : return vec3( 511.0f, 0.0f,    0.0f);
            case 2 : return vec3(   0.0f, 0.0f, -511.0f);
            default: return vec3(-511.0f, 0.0f,    0.0f);
        }
    }

    // a beam goes on along the floor at its very height, only under it it ends (zLOS and xLOS of the original): some
    // of them lie on the floor, or on the one of a step they meet, as the two of room 75 of Area 51
    bool isBeamBlocked(int16 &room, const vec3 &p) {
        TR::Room::Sector *sector = level->getSector(room, p);
        const TR::Room::Info &info = level->rooms[room].info;
        if (p.y < info.yTop || p.y > info.yBottom)
            return true;
        return p.y > level->getFloor(sector, p) || p.y < level->getCeiling(sector, p);
    }

    // to the wall, not to the last whole step before it
    vec3 traceBeamEnd(const vec3 &start, const vec3 &stepDir, int16 &room) {
        vec3  cur  = start;
        float step = 128.0f;
        room = getRoomIndex();
        for (int s = 0; s < 136 && step >= 4.0f; s++) { // up to 33 * 511 as the original
            int16 r    = room;
            vec3  next = cur + stepDir * step;
            if (isBeamBlocked(r, next))
                step *= 0.5f;
            else {
                cur  = next;
                room = r;
            }
        }
        return cur;
    }

    // the beam from s to e, true if it goes through Lara: it ends at her then. As LaraOnLOS of the original it has no
    // width, and one at the floor does not touch her as long as her feet are above it
    bool getBeam(int index, vec3 &s, vec3 &e, int16 &room) {
        vec3 off     = getBeamOffset();
        vec3 stepDir = -off.normal();
        s = pos + off - vec3(0.0f, float(index) * 256.0f, 0.0f);
        e = traceBeamEnd(s, stepDir, room);

        Controller *lara = game->getLara(pos);
        if (!lara)
            return false;

        Box box = lara->getBoundingBoxLocal();
        if (angleQuadrant(lara->angle.y, 0.25f) & 1) { // the sides of the box are swapped as she turns, not rotated
            swap(box.min.x, box.min.z);
            swap(box.max.x, box.max.z);
        }
        box.min += lara->pos;
        box.max += lara->pos;

        if (s.y <= box.min.y || s.y >= box.max.y ||
            max(s.x, e.x) < box.min.x || min(s.x, e.x) > box.max.x ||
            max(s.z, e.z) < box.min.z || min(s.z, e.z) > box.max.z)
            return false;

        if (stepDir.x != 0.0f)
            e.x = clamp(lara->pos.x, min(s.x, e.x), max(s.x, e.x));
        else
            e.z = clamp(lara->pos.z, min(s.z, e.z), max(s.z, e.z));
        return true;
    }

    void updateShades() {
        shadeTimer += Core::deltaTime;
        if (shadeTimer < 1.0f / 30.0f)
            return;
        shadeTimer = min(shadeTimer - 1.0f / 30.0f, 1.0f / 30.0f);
        for (int i = 0; i < SHADES; i++) {
            float r = randf();
            if (r < 0.03f)
                shades[i] += 0.13f;
            else if (r < 0.23f)
                shades[i] += randf() * 0.04f;
            else
                shades[i] -= shades[i] * 0.125f;
            shades[i] = clamp(shades[i], 0.0f, 1.0f);
        }
    }

    virtual void update() {
        blockBoxes(flags.active == TR::ACTIVE);
        if (flags.active != TR::ACTIVE) {
            light.off(level, entity);
            return;
        }
        if (timer > 0.0f) { // the time of its trigger is the number of the beams
            flags.unused = int(timer) & 7;
            timer = 0.0f;
        }
        beamCount = max(1, int(flags.unused));
        updateShades();

        Character *lara = (Character*)game->getLara(pos);
        if (!lara || lara->health <= 0.0f)
            return;

        bool hitLara = false;

        for (int b = 0; b < beamCount; b++) {
            vec3  s, e;
            int16 room;
            if (getBeam(b, s, e, room)) {
                hitLara = true;
                TR::Entity::Type t = getEntity().type;
                if (t == TR::Entity::KILLER_TRIPWIRE) {
                    lara->hit(1001.0f, this, TR::HIT_LIGHTNING);
                    game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), vec3(lara->pos.x, s.y, lara->pos.z));
                } else if (t == TR::Entity::ELECTRIC_WIRE) {
                    lara->hit(10.0f * Core::deltaTime * 30.0f, this);
                    game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), vec3(lara->pos.x, s.y, lara->pos.z));
                }
            }
        }

        if (hitLara)
            triggerSecurityAlarm(game);
    }

    static Color32 getShade(const vec3 &color, float k) { // the shader doubles it
        vec3 c = color * k;
        return Color32(uint8(clamp(c.x, 0.0f, 1.0f) * 127.0f), uint8(clamp(c.y, 0.0f, 1.0f) * 127.0f), uint8(clamp(c.z, 0.0f, 1.0f) * 127.0f), 255);
    }

    // a piece of a beam from a to b, na and nb - its half width there; the soft one is dark at the edges
    static void addStrip(MeshBuilder *mesh, const vec3 &a, const vec3 &b, const vec3 &na, const vec3 &nb, const Color32 &ca, const Color32 &cb, bool soft) {
        Color32 dark(0, 0, 0, 255);
        for (int side = -1; side <= 1; side += 2) {
            vec3   v[4] = { a, a + na * float(side), b + nb * float(side), b };
            short3 q[4];
            for (int i = 0; i < 4; i++) {
                if (fabsf(v[i].x) > 30000.0f || fabsf(v[i].y) > 30000.0f || fabsf(v[i].z) > 30000.0f)
                    return;
                q[i] = short3(int16(v[i].x), int16(v[i].y), int16(v[i].z));
            }
            Color32 c[4] = { ca, soft ? dark : ca, soft ? dark : cb, cb };
            mesh->addDynQuadFX(q, c);
        }
    }

    // some have a model, a black arrow that marks them for the editor
    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {}

    // the level draws the beams apart from the items: a thin core in a dim glow, added to the view.
    // brighter than the lines of the original, that are hardly seen
    void renderBeams(MeshBuilder *mesh, const vec3 &viewPos) {
        if (flags.active != TR::ACTIVE || flags.invisible)
            return;

        vec3 color;
        switch (getEntity().type) {
            case TR::Entity::TRIPWIRE      : color = vec3(0.05f, 1.00f, 0.10f); break;
            case TR::Entity::ELECTRIC_WIRE : color = vec3(1.00f, 0.85f, 0.00f); break;
            default                        : color = vec3(1.00f, 0.20f, 0.02f);
        }
        vec3 core = color * 0.8f + vec3(0.25f);

        vec3 stepDir = -getBeamOffset().normal();

        for (int b = 0; b < beamCount; b++) {
            vec3  s, e;
            int16 room;
            getBeam(b, s, e, room);
            if (!level->rooms[getRoomIndex()].flags.visible && !level->rooms[room].flags.visible)
                continue;

            int   segs = clamp(int((e - s).length() / 512.0f), 8, SHADES - 1);
            vec3  pv, pn;
            float pd = 0.0f, ps = 0.0f;
            for (int i = 0; i <= segs; i++) {
                vec3  v = s.lerp(e, float(i) / float(segs)) - viewPos;
                vec3  n = stepDir.cross(v).normal();
                float d = v.length();
                float k = 0.19f + shades[(i + b * 7) % SHADES] * 0.37f;
                if (i) { // no thinner than about a pixel far away
                    addStrip(mesh, pv, v, pn * max(28.0f, pd * 0.0060f), n * max(28.0f, d * 0.0060f), getShade(color, ps * 0.45f), getShade(color, k * 0.45f), true);
                    addStrip(mesh, pv, v, pn * max( 4.0f, pd * 0.0014f), n * max( 4.0f, d * 0.0014f), getShade(core,  ps),         getShade(core,  k),         false);
                }
                pv = v;
                pn = n;
                pd = d;
                ps = k;
            }
        }
    }
};

// TR3 Area 51 Sweeping Laser (AREA51_LASER): patrols +/-2560 units along initial heading with smooth accel/decel
// and 32-tick endpoint pause, flickers meshes 2 & 4, emits red light, deals 25 HP/tick on contact (tomb3 ControlArea51Laser).
struct LaserSweeper : Controller {
    vec3  origin;
    vec3  target;
    float dir;
    float vel;
    float pauseTimer;
    EffectLight light;

    LaserSweeper(IGame *game, int entity) : Controller(game, entity), origin(pos), dir(1.0f), vel(0.0f), pauseTimer(0.0f) {
        vec3 fwd(sinf(angle.y), 0.0f, cosf(angle.y));
        target = origin + fwd * 2560.0f;
    }

    virtual ~LaserSweeper() {
        light.off(level, entity);
    }

    virtual void update() {
        if (flags.active != TR::ACTIVE) {
            light.off(level, entity);
            return;
        }

        float dt = Core::deltaTime * 30.0f;
        vec3 fwd(sinf(angle.y), 0.0f, cosf(angle.y));

        if (fabsf(pos.x - target.x) < 768.0f && fabsf(pos.z - target.z) < 768.0f && pauseTimer <= 0.0f) {
            pauseTimer = 32.0f;
            target = origin - fwd * (2560.0f * dir);
        }

        if (pauseTimer > 0.0f) {
            vel *= powf(0.75f, dt);
            if (fabsf(vel) <= 4.0f) {
                vel = 0.0f;
                pauseTimer -= dt;
                if (pauseTimer <= 0.0f) {
                    pauseTimer = 0.0f;
                    dir = -dir;
                }
            }
        } else {
            vel = clamp(vel + 5.0f * dir * dt, -512.0f, 512.0f);
        }

        pos += fwd * (vel * 0.25f * dt);
        updateRoom();
        updateAnimation(true);

        // Flicker beam meshes 2 and 4
        visibleMask = 0xFFFFFFFFu ^ uint32(rand() & 0x14);
        light.set(level, entity, getRoomIndex(), pos - vec3(0.0f, 64.0f, 0.0f), vec3(0.85f, 0.08f, 0.02f), 2048.0f);

        Character *lara = (Character*)game->getLara(pos);
        if (lara && lara->health > 0.0f) {
            if (touchLara(this, lara, false)) {
                lara->hit(25.0f * dt, this);
                for (int i = 0; i < 3; i++)
                    game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), vec3(lara->pos.x, pos.y - 32.0f - randf() * 255.0f, lara->pos.z));
            }
        }
        updateLights();
    }
};

// TR3 Area 51 Swinging Hook (HOOK): animated swinging trap dealing 50 HP + blood on contact (tomb3 HookControl).
struct SwingingHook : Controller {
    SwingingHook(IGame *game, int entity) : Controller(game, entity) {}

    virtual void update() {
        if (flags.active != TR::ACTIVE) return;
        updateAnimation(true);
        updateLights();

        Character *lara = (Character*)game->getLara(pos);
        if (lara && lara->health > 0.0f && touchLara(this, lara)) {
            lara->hit(50.0f * Core::deltaTime * 30.0f, this);
            game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), lara->pos - vec3(0.0f, 512.0f, 0.0f));
        }
    }
};

// TR3 Fan / Small Fan (FAN, SMALL_FAN): spins when active (state 0), stops when deactivated (state 1),
// deals instant kill in Thames Wharf or 200 HP/tick elsewhere on blade contact (tomb3 PropellerControl).
#define SND_TR3_UW_FAN_ON    227
#define SND_TR3_UW_FAN_STOP  228
#define SND_TR3_SMALL_FAN_ON 229

#define FAN_TR3_BLADES 6

struct TR3Fan : Controller {
    bool wasSpinning;

    TR3Fan(IGame *game, int entity) : Controller(game, entity), wasSpinning(false) {}

    // the fan of Aldwych is a diver sitting on a ledge, "slowing down" it dives off. The animation ends in the air (the
    // level has no more of it) and the diver hung there for good, so it is gone with the last frame
    void hideDiver() {
        if (level->id == TR::LVL_TR3_TOWER && getEntity().type == TR::Entity::TR3_FAN &&
            animation.index == 1 && animation.frameIndex >= animation.framesCount - 2)
            flags.invisible = true;
    }

    virtual void setSaveData(const SaveEntity &data) {
        Controller::setSaveData(data);
        hideDiver(); // a game saved with it in the air
    }

    virtual void update() {
        bool isLarge = (getEntity().type == TR::Entity::TR3_FAN);
    // a one-shot trigger spends it, it slows down for good and is harmless (as in the original, IFL_INVISIBLE is that flag there)
        bool active  = (flags.active == TR::ACTIVE) && !flags.once;

        if (active) {
            animation.setState(0);
            wasSpinning = true;
        } else {
            if (wasSpinning && isLarge)
                game->playSound(SND_TR3_UW_FAN_STOP, pos, Sound::PAN);
            wasSpinning = false;
            animation.setState(1);
        }

        updateAnimation(true);
        hideDiver();
        updateLights();

        if (!active) return;

        Character *lara = (Character*)game->getLara(pos);
        bool hitLara = false;
        if (lara && lara->health > 0.0f && (touchLara(this, lara) & FAN_TR3_BLADES)) {
            hitLara = true;
            if (level->id == TR::LVL_TR3_ROOFS)
                lara->hit(1001.0f, this, TR::HIT_BLADE);
            else
                lara->hit(200.0f * Core::deltaTime * 30.0f, this, TR::HIT_BLADE);
            game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), lara->pos - vec3(0.0f, 512.0f, 0.0f));
        }

        if (!hitLara)
            game->playSound(isLarge ? SND_TR3_UW_FAN_ON : SND_TR3_SMALL_FAN_ON, pos, Sound::PAN | Sound::UNIQUE);
    }
};

// TR3 Area 51 Rocket Launch Struts (SPECIAL_FX3 / MOVABLE_BOOM): falls away when Area51Rocket lifts off (tomb3 ControlArea51Struts).
struct Area51Struts : Controller {
    bool falling;

    Area51Struts(IGame *game, int entity) : Controller(game, entity), falling(false) {}

    void triggerFall() {
        if (!falling) {
            falling = true;
            animation.setState(2);
            activate();
        }
    }

    virtual void update() {
        if (!falling && flags.active != TR::ACTIVE) return;
        updateAnimation(true);
        updateLights();
    }
};

// TR3 Area 51 Rocket (SPECIAL_FX1 / BIG_MISSILE, SPECIAL_FX2 / TR3_SPECIAL_FX2): 4-phase launch sequence
// (pre-ignition smoke -> ignition blast -> liftoff + struts release -> fadeout) with lethal blast zone (tomb3 51rocket.cpp).
#define SND_TR3_FLARE_BURN  24
#define SND_TR3_EXPLOSION2  118
#define SND_TR3_ROCKET_HUGE 269

struct Area51Rocket : Controller {
    float reqTimer;
    float blastRad;
    float fallSpeed;
    bool  postLaunch;
    bool  strutsReleased;
    int   smokeTick;
    EffectLight light;

    Area51Rocket(IGame *game, int entity)
        : Controller(game, entity), reqTimer(0.0f), blastRad(0.0f), fallSpeed(0.0f),
          postLaunch(false), strutsReleased(false), smokeTick(0) {
        if (getEntity().type == TR::Entity::TR3_SPECIAL_FX2)
            flags.invisible = true;
    }

    virtual ~Area51Rocket() {
        light.off(level, entity);
    }

    // how far the launch is, or a game saved in the middle of it lights the engines anew up in the air
    virtual bool getSaveData(SaveEntity &data) {
        Controller::getSaveData(data);
        if (reqTimer > 0.0f) {
            memset(&data.extra.ride, 0, sizeof(data.extra.ride));
            data.extra.ride.value[0] = int32(reqTimer);
            data.extra.ride.value[1] = int32(blastRad);
            data.extra.ride.value[2] = int32(fallSpeed);
            data.extra.ride.value[3] = postLaunch;
            data.extra.ride.value[4] = strutsReleased;
            data.extraSize = sizeof(data.extra.ride);
        }
        return true;
    }

    virtual void setSaveData(const SaveEntity &data) {
        Controller::setSaveData(data);
        if (data.extraSize == sizeof(data.extra.ride)) {
            reqTimer       = float(data.extra.ride.value[0]);
            blastRad       = float(data.extra.ride.value[1]);
            fallSpeed      = float(data.extra.ride.value[2]);
            postLaunch     = data.extra.ride.value[3] != 0;
            strutsReleased = data.extra.ride.value[4] != 0;
        }
        if (flags.active == TR::ACTIVE && flags.state != TR::Entity::asActive)
            flags.invisible = true; // launched in a game saved before it was hidden
    }

    virtual void update() {
        if (flags.active != TR::ACTIVE) {
            light.off(level, entity);
            return;
        }

        float dt = Core::deltaTime * 30.0f;
        bool isMainRocket = (getEntity().type == TR::Entity::BIG_MISSILE);

        if (isMainRocket) {
            if (!postLaunch) {
                if (reqTimer < 512.0f) {
                    reqTimer += 8.0f * dt;
                    game->playSound(SND_TR3_FLARE_BURN, pos, Sound::UNIQUE);
                    if (reqTimer >= 512.0f) {
                        reqTimer += 2048.0f;
                        blastRad = 64.0f;
                        game->playSound(SND_TR3_EXPLOSION2, pos);
                    }
                } else if (reqTimer < 4608.0f) {
                    reqTimer += 32.0f * dt;
                    blastRad = min(1024.0f, blastRad + 80.0f * dt);
                    if (blastRad > 768.0f)
                        game->playSound(SND_TR3_ROCKET_HUGE, pos, Sound::UNIQUE);
                } else {
                    game->playSound(SND_TR3_ROCKET_HUGE, pos, Sound::UNIQUE);
                    reqTimer = min(12288.0f, reqTimer + 32.0f * dt);
                    blastRad += 80.0f * dt;
                    fallSpeed = max(-1024.0f, fallSpeed - 1.0f * dt);
                    pos.y += fallSpeed * 0.25f * dt;
                    updateRoom();

                    if (!strutsReleased && fallSpeed < -72.0f) {
                        strutsReleased = true;
                        for (Controller *c = Controller::first; c; c = c->next) {
                            if (c->getEntity().type == TR::Entity::MOVABLE_BOOM)
                                ((Area51Struts*)c)->triggerFall();
                        }
                    }

                    if (blastRad > 22528.0f) {
                        postLaunch = true;
                        game->addEntity(TR::Entity::EXPLOSION, getRoomIndex(), pos);
                    }
                }

                // Lethal blast zone during ignition/liftoff: behind the rocket along x, as the original (no bound across)
                if (reqTimer >= 512.0f) {
                    float rad = min(blastRad, 8192.0f);
                    Character *lara = (Character*)game->getLara(pos);
                    if (lara && lara->health > 0.0f && !lara->burn && lara->pos.x > pos.x - rad - 1536.0f)
                        lara->hit(1001.0f, this, TR::HIT_LAVA);
                }
            } else {
                game->playSound(SND_TR3_ROCKET_HUGE, pos, Sound::UNIQUE);
                reqTimer += 32.0f * dt;
                if (reqTimer > 16000.0f) {
                    light.off(level, entity);
                    flags.invisible = true; // it is gone (KillItem of the original), not hanging over the launch pad
                    deactivate();
                    return;
                }
            }

            // Camera shake
            float shake = (reqTimer < 8192.0f) ? (reqTimer / 8192.0f) : max(0.0f, (16384.0f - reqTimer) / 8192.0f);
            game->shakeCamera(shake * 0.6f);
        }

        // Exhaust smoke / fire light
        smokeTick++;
        if (blastRad > 0.0f) {
            float fade = postLaunch ? max(0.0f, (16000.0f - reqTimer) / 4000.0f) : 1.0f;
            light.set(level, entity, getRoomIndex(), pos - vec3(512.0f, -64.0f, 512.0f), vec3(1.0f, 0.5f, 0.1f) * fade, 7168.0f);
            if ((smokeTick & 3) == 0 && !postLaunch)
                game->addEntity(TR::Entity::EXPLOSION, getRoomIndex(), pos - vec3(512.0f, -64.0f, 512.0f));
        }

        if (isMainRocket)
            updateLights();
    }
};

#endif
