#ifndef H_BOSSES_TR3
#define H_BOSSES_TR3

// the bosses of London (Sophia Leigh) and Antarctica (Willard as a spider) and the fuse box one of them dies by

#include "creature_tr3.h"

#define MAX_BOSS_RINGS  10
#define MAX_BOSS_BALLS  24
#define BOSS_RING_PARTS 32

// what the bosses of the original have in common (bossdata): rings of light, balls of plasma and the end in explosions
struct BossTR3 : CreatureTR3 {

    struct GlowRing {
        vec3  pos, color;
        float radius, speed, accel, tiltX, tiltZ;
        int   life, lifeMax;
    } rings[MAX_BOSS_RINGS];

    enum { BALL_SPLASH, BALL_HARMLESS, BALL_SEEKER, BALL_DROP, BALL_BURST, BALL_BOLT };

    struct Ball {
        int   type;
        bool  active;
        vec3  pos, prev;
        float yaw, pitch, speed, fall;
        int   room;
    } balls[MAX_BOSS_BALLS];

    int   fxFrame;
    int   explodeCount, ringCount;
    bool  exploded;
    float fxTick;

    BossTR3(IGame *game, int entity, float health, int radius, float length) : CreatureTR3(game, entity, health, radius, length),
        fxFrame(0), explodeCount(0), ringCount(0), exploded(false), fxTick(0.0f) {
        memset(rings, 0, sizeof(rings));
        memset(balls, 0, sizeof(balls));
    }

    static float tilt() {
        return ((rnd() & 0x1FF) - 256) * 16 * TR3_ANGLE;
    }

    static vec3 plasma() { // the green of it
        return vec3(float(rnd() & 63), float(224 + (rnd() & 31)), float(160 + (rnd() & 31)));
    }

    void addRing(int index, const vec3 &pos, float radius, float speed, float accel, int life, const vec3 &color, bool tilted) {
        GlowRing &r = rings[index];
        r.pos    = pos;
        r.color  = color;
        r.radius = radius;
        r.speed  = speed;
        r.accel  = accel;
        r.tiltX  = tilted ? tilt() : 0.0f;
        r.tiltZ  = tilted ? tilt() : 0.0f;
        r.life   = r.lifeMax = life;
    }

    Ball* addBall(int type, const vec3 &pos, float yaw) {
        for (int i = 0; i < MAX_BOSS_BALLS; i++) {
            Ball &b = balls[i];
            if (b.active)
                continue;
            b.active = true;
            b.type   = type;
            b.pos    = b.prev = pos;
            b.yaw    = yaw;
            b.pitch  = 0.0f;
            b.fall   = 0.0f;
            b.room   = getRoomIndex();
            b.speed  = float((rnd() & 31) + 16);
            switch (type) {
                case BALL_SPLASH   :
                case BALL_HARMLESS :
                    b.yaw  += (rnd() + 0x4000) * TR3_ANGLE;
                    b.pitch = 0x2000 * TR3_ANGLE;
                    b.speed = float((rnd() & 31) + 64);
                    break;
                case BALL_DROP     : b.fall = -16.0f; break;
                case BALL_BURST    : b.fall = -64.0f; break;
                default            : ;
            }
            return &b;
        }
        return NULL;
    }

    static vec3 dirTo(float yaw, float pitch) {
        return vec3(sinf(yaw) * cosf(pitch), -sinf(pitch), cosf(yaw) * cosf(pitch));
    }

    static void aimAt(const vec3 &from, const vec3 &to, float &yaw, float &pitch) {
        vec3 d = to - from;
        yaw   = atan2f(d.x, d.z);
        pitch = atan2f(-d.y, sqrtf(d.x * d.x + d.z * d.z));
    }

    // out of the level
    bool isBlocked(int &room, const vec3 &p) {
        int16 r = int16(room);
        TR::Room::Sector *s = level->getSector(r, p);
        room = r;
        return !s || p.y >= level->getFloor(s, p) || p.y < level->getCeiling(s, p);
    }

    void burst(const vec3 &p, int count, float speed, float size) {
        for (int i = 0; i < count; i++) {
            vec3 v = dirTo(randf() * PI2, (randf() - 0.3f) * PI) * (speed * (0.3f + randf() * 0.7f));
            puffs.add(p, v, vec3(160.0f, 255.0f, 200.0f), vec3(16.0f, 160.0f, 96.0f), size * 0.5f, size * 1.6f, 12 + (rand() & 15), 0.0f, 0.06f);
        }
    }

    virtual void burnLara(Character *lara) {}
    virtual void onBoltHit(Character *lara) {}
    virtual vec3 ballColor() { return vec3(24.0f, 160.0f, 96.0f); }

    static bool isBigBall(int type) {
        return type == BALL_SEEKER || type == BALL_BOLT;
    }

    void shatter(const vec3 &p, int count) {
        while (count--) {
            Ball *b = addBall(BALL_HARMLESS, p, rnd() * 2 * TR3_ANGLE);
            if (b)
                b->speed = float((rnd() & 15) + 16);
        }
    }

    void stepBalls() {
        Character *lara = getLara();
        for (int i = 0; i < MAX_BOSS_BALLS; i++) {
            Ball &b = balls[i];
            if (!b.active)
                continue;
            b.prev = b.pos;
            switch (b.type) {
                case BALL_SPLASH   :
                case BALL_HARMLESS :
                    b.fall += 1.0f;
                    if (b.speed > 8.0f)
                        b.speed -= 2.0f;
                    b.pitch = max(-15360 * TR3_ANGLE, b.pitch - 256 * TR3_ANGLE);
                    break;
                case BALL_SEEKER   :
                    aimAt(b.pos, lara->pos - vec3(0.0f, 256.0f, 0.0f), b.yaw, b.pitch);
                    if (b.speed < 512.0f)
                        b.speed += floorf(b.speed / 16.0f) + 4.0f;
                    break;
                case BALL_BOLT     :
                    if (b.speed < 384.0f)
                        b.speed += floorf(b.speed / 8.0f) + 4.0f;
                    break;
                default            :
                    b.fall += b.type == BALL_DROP ? 1.0f : 2.0f;
                    if (!(fxFrame & 12) && b.speed > 0.0f)
                        b.speed -= 1.0f;
            }
            vec3 v = dirTo(b.yaw, b.pitch) * b.speed + vec3(0.0f, b.fall, 0.0f);
            b.pos += v;
            if (isBigBall(b.type) || !(fxFrame & 3))
                puffs.add(b.prev, v * 0.1f, ballColor() * 1.5f, ballColor(), 48.0f, 24.0f, isBigBall(b.type) ? 10 : 6);

            if (isBlocked(b.room, b.pos)) {
                if (b.type == BALL_SEEKER)
                    for (int n = (rnd() & 3) + 2; n > 0; n--)
                        addBall(BALL_DROP, b.prev, b.yaw + ((rnd() & 0x3FFF) + 0x6000) * TR3_ANGLE);
                if (b.type == BALL_BOLT)
                    shatter(b.prev, (rnd() & 3) + 5);
                b.active = false;
                continue;
            }
            if (level->rooms[b.room].flags.water && (b.type <= BALL_HARMLESS || b.type == BALL_BOLT)) {
                b.active = false;
                continue;
            }
            if ((b.type == BALL_SPLASH || isBigBall(b.type)) && lara->health > 0.0f && lara->nearPoint(b.pos, 200.0f)) {
                b.active = false;
                if (b.type == BALL_SPLASH)
                    lara->hit(25.0f, this);
                else if (b.type == BALL_BOLT) {
                    shatter(b.pos, (rnd() & 1) + 3);
                    onBoltHit(lara);
                } else
                    burnLara(lara);
            }
        }
    }

    void stepRings() {
        for (int i = 0; i < MAX_BOSS_RINGS; i++) {
            GlowRing &r = rings[i];
            if (r.life <= 0)
                continue;
            r.life--;
            r.radius += r.speed;
            r.speed  += r.speed < 0.0f && r.accel > 0.0f ? -1.0f : r.accel;
            if (r.radius <= 0.0f)
                r.life = 0;
        }
    }

    // a tick of the end: six rings of it, one after the other
    virtual void onBlast() {}
    virtual void onExploded() {}

    virtual void deactivate(bool removeFromList = false) {
        if (!removeFromList && health <= 0.0f && !exploded)
            return; // ignore ANIM_CMD_KILL until the 6-ring explosion finishes (tomb3 LondonBossDie)
        Enemy::deactivate(removeFromList);
    }

    void explode() {
        if (exploded)
            return;
        if (!explodeCount) {
            visibleMask = 0;
            memset(rings, 0, sizeof(rings));
            ringCount = 0;
        }
        explodeCount++;
        if (explodeCount == 1 || (explodeCount >= 15 && explodeCount <= 55 && explodeCount % 10 == 5)) {
            vec3 p = pos + vec3(float(rnd() & 1023) - 512.0f, -float(rnd() & 1023) - 256.0f, float(rnd() & 1023) - 512.0f);
            addRing(ringCount, p, 512.0f, 128.0f + ringCount * 32.0f, 2.0f, 32, plasma(), true);
            ringCount++;
            burst(p, 16, 90.0f, 256.0f);
            game->playSound(76, pos, Sound::PAN); // BLAST_CIRCLE
            onBlast();
        }
        if (explodeCount > 128) {
            exploded = true;
            memset(rings, 0, sizeof(rings));
            memset(balls, 0, sizeof(balls));
            onExploded();
            flags.invisible = true;
            Enemy::deactivate(true);
        }
    }

    virtual void tick() {}

    virtual void update() {
        CreatureTR3::update();
        if (burnout)
            return;
        fxTick += Core::deltaTime * 30.0f;
        while (fxTick >= 1.0f) {
            fxTick -= 1.0f;
            fxFrame++;
            tick();
            stepRings();
            stepBalls();
        }
    }

    virtual void setSaveData(const SaveEntity &data) {
        CreatureTR3::setSaveData(data);
        memset(rings, 0, sizeof(rings));
        memset(balls, 0, sizeof(balls));
        explodeCount = ringCount = 0;
        exploded     = health <= 0.0f && flags.invisible;
        visibleMask  = exploded ? 0 : 0xFFFFFFFF;
    }

    virtual bool hasPuffs() const {
        if (puffs.count)
            return true;
        for (int i = 0; i < MAX_BOSS_RINGS; i++)
            if (rings[i].life > 0)
                return true;
        for (int i = 0; i < MAX_BOSS_BALLS; i++)
            if (balls[i].active)
                return true;
        return false;
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (type == Shader::SPRITE || visibleMask) // nothing is left of it once it blows up
            CreatureTR3::render(frustum, mesh, type, caustics);
    }

    virtual void renderPuffs(MeshBuilder *mesh) {
        CreatureTR3::renderPuffs(mesh);
        for (int i = 0; i < MAX_BOSS_BALLS; i++) {
            const Ball &b = balls[i];
            if (!b.active)
                continue;
            vec3  p    = b.prev.lerp(b.pos, fxTick);
            float size = isBigBall(b.type) ? 128.0f : 56.0f;
            Puffs::draw(level, mesh, puffs.seq, p, size * 1.6f, ballColor());
            Puffs::draw(level, mesh, puffs.seq, p, size * 0.8f, vec3(200.0f, 255.0f, 224.0f));
        }
        for (int i = 0; i < MAX_BOSS_RINGS; i++) {
            const GlowRing &r = rings[i];
            if (r.life <= 0)
                continue;
            float lived = float(r.lifeMax - r.life);
            float k     = min(1.0f, min((lived + 1.0f) / 8.0f, r.life / 16.0f));
            quat  q     = quat(vec3(1.0f, 0.0f, 0.0f), r.tiltX) * quat(vec3(0.0f, 0.0f, 1.0f), r.tiltZ);
            float size  = clamp(r.radius * PI2 / BOSS_RING_PARTS, 48.0f, 320.0f);
            for (int j = 0; j < BOSS_RING_PARTS; j++) {
                float a = (j + (fxFrame & 63) / 8.0f) * PI2 / BOSS_RING_PARTS;
                Puffs::draw(level, mesh, puffs.seq, r.pos + q * vec3(sinf(a) * r.radius, 0.0f, cosf(a) * r.radius), size, r.color * k);
            }
        }
    }
};

// Sophia Leigh (LondonBossControl): she climbs the roof ahead of Lara from one marker to the next, shoots laser bolts from
// the staff, throws Lara off when she comes near and is safe from any gun. The fuse box under the last roof kills her
#define SOPHIA_HP           300.0f
#define SOPHIA_TOP          -11776.0f   // the last roof
#define SOPHIA_CHARGE       600         // ticks of small bolts between two of the big ones
#define SOPHIA_MESH_STAFF   10
#define SOPHIA_THROW_DIST   2816.0f
#define SOPHIA_THROW_DAMAGE 200.0f
#define MAX_SOPHIA_BOLTS    12

struct Sophia : BossTR3 {

    enum {
        STATE_STAND = 1, STATE_WALK, STATE_RUN, STATE_SUMMON, STATE_BIG_ZAP, STATE_DEATH, STATE_LAUGH, STATE_ZAP,
        STATE_VAULT_2, STATE_VAULT_3, STATE_VAULT_4, STATE_GO_DOWN
    };

    enum {
        ANIM_SUMMON = 1, ANIM_SUMMON_LOOP = 2, ANIM_VAULT_2 = 9, ANIM_VAULT_4 = 15, ANIM_DEATH = 17, ANIM_VAULT_3 = 18, ANIM_GO_DOWN = 21
    };

    enum { SND_FIRE = 351, SND_SUMMON = 352, SND_TAKE_HIT = 353, SND_SUMMON_NOT = 355 };

    enum { RING_SUMMON = 0, RING_THROW = 7 }; // 6 of the summoning or the end, 3 that throw Lara

    struct Bolt {
        bool  active, big, harmless;
        vec3  pos, prev;
        float yaw, pitch, speed;
        int   age, room;
    } bolts[MAX_SOPHIA_BOLTS];

    bool  fused, charged, throwing;
    int   timer;

    Sophia(IGame *game, int entity) : BossTR3(game, entity, SOPHIA_HP, 102, 50.0f), fused(false), charged(false), throwing(false), timer(0) {
        memset(bolts, 0, sizeof(bolts));
        stepHeight =  1024;
        dropHeight = -768;
        setHuman(7, 14);
    }

    virtual uint16 saveValue() {
        return uint16(timer | (charged ? 0x4000 : 0) | (fused ? 0x8000 : 0));
    }

    virtual void loadValue(uint16 value) {
        timer   = value & 0x3FFF;
        charged = (value & 0x4000) != 0;
        fused   = (value & 0x8000) != 0;
        memset(bolts, 0, sizeof(bolts));
        // the way it went so far: a marker further on for every one it reached
    }

    virtual bool getSaveData(SaveEntity &data) {
        BossTR3::getSaveData(data);
        data.extra.monkey.ai |= (aiTag >> 13) << 13; // the marker it is on its way to
        return true;
    }

    virtual void setSaveData(const SaveEntity &data) {
        BossTR3::setSaveData(data);
        if (data.extraSize >= sizeof(data.extra.monkey))
            aiTag = data.extra.monkey.ai & 0xE000;
    }

    // no gun does her any harm, she only stops what she was at
    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        wound = true;
    }

    void blowFuse() {
        if (fused)
            return;
        fused  = true;
        health = 0.0f;
    }

    void nextMarker(bool keep) {
        if (!reachedGoal)
            return;
        reachedGoal = false;
        aiBits      = keep ? (aiBits | BIT_AMBUSH) : BIT_AMBUSH;
        aiTag       = (aiTag + 0x2000) & 0xFFFF;
    }

    vec3 staff(int point) {
        static const vec3 points[] = { vec3(16.0f, 56.0f, 356.0f), vec3(-28.0f, 48.0f, 304.0f), vec3(-72.0f, 48.0f, 356.0f) };
        return getJoint(SOPHIA_MESH_STAFF) * points[point];
    }

    void addBolt(const vec3 &from, float yaw, bool big, bool harmless) {
        for (int i = 0; i < MAX_SOPHIA_BOLTS; i++) {
            Bolt &b = bolts[i];
            if (b.active)
                continue;
            b.active   = true;
            b.big      = big;
            b.harmless = harmless;
            b.pos      = b.prev = from;
            b.speed    = big ? 24.0f : 16.0f;
            b.age      = 0;
            b.room     = getRoomIndex();
            if (harmless) { // out of the air around her as she summons her power
                float y  = float((rnd() & 0x1FF) - 256);
                b.pos.y += y - 384.0f;
                b.prev   = b.pos;
                b.pitch  = -y * 32.0f * TR3_ANGLE;
                b.yaw    = rnd() * 2 * TR3_ANGLE;
            } else {
                float a;
                aimAt(from, getLara()->pos - vec3(0.0f, 256.0f, 0.0f), a, b.pitch);
                b.yaw = yaw;
            }
            return;
        }
    }

    void zap(bool big) {
        float a = 512 * TR3_ANGLE;
        addBolt(staff(0), angle.y + a, false, false);
        if (big)
            addBolt(staff(1), angle.y, true, false);
        addBolt(staff(2), angle.y - a, false, false);
    }

    void stepBolts() {
        Character *lara = getLara();
        for (int i = 0; i < MAX_SOPHIA_BOLTS; i++) {
            Bolt &b = bolts[i];
            if (!b.active)
                continue;
            b.prev = b.pos;
            b.pos += dirTo(b.yaw, b.pitch) * b.speed;
            if (b.speed < 384.0f)
                b.speed += floorf(b.speed / 8.0f) + 2.0f;
            if (b.harmless) {
                if (b.speed > 192.0f && ++b.age >= 16)
                    b.active = false;
                continue;
            }
            bool blocked = isBlocked(b.room, b.pos);
            bool reached = lara->nearPoint(b.pos, 400.0f);
            if (!blocked && !reached)
                continue;

            b.active = false;
            game->playSound(TR::SND_EXPLOSION, b.pos, Sound::PAN);
            burst(b.prev, b.big ? 16 : 10, b.big ? 90.0f : 60.0f, b.big ? 256.0f : 160.0f);
            for (int n = b.big ? 4 : 3; n > 0; n--)
                addBall(BALL_SPLASH, b.prev, b.yaw);

            if (lara->health <= 0.0f)
                continue;
            if (reached)
                lara->hit(b.big ? 542.0f : 30.0f, this);
            else {
                float d = (lara->pos - vec3(0.0f, 256.0f, 0.0f) - b.pos).length();
                if (d < 1024.0f)
                    lara->hit(floorf((1024.0f - d) / (b.big ? 16.0f : 64.0f)), this);
            }
        }
    }

    // the rings that throw Lara back
    void stepThrow() {
        Character *lara = getLara();
        if (throwing) {
            GlowRing &r = rings[RING_THROW + 1];
            vec3 d = lara->pos - r.pos;
            if (r.life > 0 && r.speed >= 0.0f && distTR3(d) < SQR(r.radius)) {
                for (int i = 0; i < 3; i++)
                    rings[RING_THROW + i].speed *= -0.25f;
                lara->hit(SOPHIA_THROW_DAMAGE, this);
                lara->knockBack(r.pos);
                burst(lara->pos, 12, 60.0f, 160.0f);
                for (int i = 0; i < 3; i++)
                    addBall(BALL_HARMLESS, lara->pos, rnd() * 2 * TR3_ANGLE);
            }
            if (rings[RING_THROW].life <= 0 && rings[RING_THROW + 1].life <= 0 && rings[RING_THROW + 2].life <= 0)
                throwing = false;
            return;
        }
        if (health <= 0.0f || lara->health <= 0.0f || flags.state != TR::Entity::asActive)
            return;
        if ((lara->pos - vec3(0.0f, 256.0f, 0.0f) - pos).length() >= SOPHIA_THROW_DIST)
            return;
        throwing = true;
        for (int i = 0; i < 3; i++) {
            bool mid = i == 1;
            addRing(RING_THROW + i, pos + vec3(0.0f, i * 128.0f - 512.0f, 0.0f), mid ? 768.0f : 512.0f, mid ? 32.0f : 16.0f, mid ? 3.0f : 2.0f, 32, plasma(), false);
        }
    }

    virtual void tick() {
        stepBolts();
        stepThrow();
    }

    virtual void control() {
        int   laraAngle;
        float laraDist;
        getLaraInfo(laraAngle, laraDist);
        Character *lara = getLara();
        bool under = lara->pos.y < pos.y;   // Lara is over her

        if (hitNow || laraDist < TR3_NEAR || under || seesLara(laraAngle, laraDist))
            alerted = true;
        if (under)
            hurtByLara = true;
        if (timer > 0)
            timer--;

        int turnStep = clamp(laraAngle, -728, 728);

        switch (state) {
            case STATE_LAUGH :
                face = turnStep * TR3_ANGLE;
                if (alerted) {
                    goal = STATE_STAND;
                    break;
                }
                // fall through
            case STATE_STAND : {
                bool top = pos.y <= SOPHIA_TOP;
                maxTurn = 0;
                headY   = laraAngle;
                nextMarker(true);
                if (aiBits & BIT_GUARD) {
                    if ((laraAngle < -0x3000 || laraAngle > 0x3000) && !top) {
                        goal    = STATE_WALK;
                        maxTurn = 728;
                    }
                } else if ((top || pos.y < lara->pos.y) && !(rnd() & 15) && !charged && timer)
                    goal = STATE_LAUGH;
                else if (lara->pos.y > pos.y || top)
                    goal = charged ? STATE_BIG_ZAP : (timer ? STATE_ZAP : STATE_SUMMON);
                else if (aiBits & BIT_PATROL)
                    goal = STATE_WALK;
                else if (mood == MOOD_ESCAPE || pos.y > lara->pos.y)
                    goal = STATE_RUN;
                else if (mood == MOOD_SLEEP || ((aiBits & BIT_FOLLOW) && laraDist > TR3_MID))
                    goal = required ? required : (info.ahead ? STATE_STAND : STATE_RUN);
                else
                    goal = info.bite && info.dist < TR3_NEAR ? STATE_WALK : STATE_RUN;
                break;
            }
            case STATE_WALK :
                headY   = laraAngle;
                maxTurn = 728;
                if ((aiBits & BIT_GUARD) || (reachedGoal && !(aiBits & BIT_FOLLOW)))
                    goal = STATE_STAND;
                else if (aiBits & BIT_PATROL) {
                    goal  = STATE_WALK;
                    headY = 0;
                } else if (mood == MOOD_ESCAPE)
                    goal = STATE_RUN;
                else if (mood == MOOD_SLEEP) {
                    if (rnd() < 256) {
                        required = STATE_LAUGH;
                        goal     = STATE_STAND;
                    }
                } else if (info.dist > TR3_NEAR)
                    goal = STATE_RUN;
                break;
            case STATE_RUN :
                if (info.ahead)
                    headY = info.angle;
                maxTurn = 1274;
                tiltY   = turned / 2;
                if ((aiBits & BIT_GUARD) || (reachedGoal && !(aiBits & BIT_FOLLOW)))
                    goal = STATE_STAND;
                else if (mood != MOOD_ESCAPE) {
                    if ((aiBits & BIT_FOLLOW) && (reachedGoal || laraDist > TR3_MID))
                        goal = STATE_STAND;
                    else if (mood == MOOD_SLEEP || (info.ahead && info.dist < TR3_NEAR))
                        goal = STATE_WALK;
                }
                break;
            case STATE_SUMMON : {
                int anim = animation.index;
                headY   = laraAngle;
                maxTurn = 0;
                face    = turnStep * TR3_ANGLE;
                nextMarker(false);
                if (anim == ANIM_SUMMON) {
                    if (onFrame(0))
                        timer = SOPHIA_CHARGE;
                    else if (hitNow && goal != STATE_STAND) {
                        Sound::stop(SND_SUMMON);
                        game->playSound(SND_TAKE_HIT, pos, Sound::PAN);
                        game->playSound(SND_SUMMON_NOT, pos, Sound::PAN);
                        goal = STATE_STAND;
                    }
                } else if (anim == ANIM_SUMMON_LOOP && animation.frameIndex >= animation.framesCount - 3)
                    charged = true;

                if (!(fxFrame & 7)) {
                    addBolt(pos, 0.0f, false, true);
                    for (int i = 0; i < 6; i++)
                        if (rings[i].life <= 0) {
                            int r = rnd() & 0x3FF;
                            addRing(i, pos + vec3(0.0f, 128.0f - r, 0.0f), float(2048 - abs(r - 512)), -float((rnd() & 15) + 16), 0.0f, 64, plasma(), true);
                            break;
                        }
                }
                break;
            }
            case STATE_BIG_ZAP :
            case STATE_ZAP     :
                nextMarker(false);
                maxTurn = 0;
                face    = turnStep * TR3_ANGLE;
                torsoX  = info.xAngle;
                torsoY  = laraAngle;
                if (state == STATE_BIG_ZAP) {
                    charged = false;
                    if (onFrame(36))
                        zap(true);
                } else if (onFrame(14))
                    zap(false);
                break;
        }
    }

    virtual int deathState() { return STATE_DEATH; }

    virtual void die() {
        setAnimation(ANIM_DEATH);
    }

    virtual void onExploded() {
        memset(bolts, 0, sizeof(bolts));
    }

    virtual void dying() {
        if (animation.frameIndex < 152) { // lightning all over her
            vec3 p = getJoint(rand() % getModel()->mCount).pos;
            for (int i = 0; i < 3; i++)
                puffs.add(p, dirTo(randf() * PI2, (randf() - 0.5f) * PI) * 24.0f, vec3(192.0f, 224.0f, 255.0f), vec3(32.0f, 96.0f, 255.0f), 48.0f, 16.0f, 6 + (rand() & 3));
            return;
        }
        if (!explodeCount)
            dropCarried();
        explode();
    }

    virtual void move() {
        if (state >= STATE_VAULT_2 || state == STATE_DEATH) {
            maxTurn = 0;
            Enemy::updatePosition();
        } else
            vault(ANIM_VAULT_4, ANIM_VAULT_2, ANIM_VAULT_3, ANIM_GO_DOWN, 96);
    }

    virtual void updateLight() {
        if (exploded || flags.state != TR::Entity::asActive) {
            light.off(level, entity);
            return;
        }
        if (fused) {
            light.set(level, entity, getRoomIndex(), pos - vec3(0.0f, 512.0f, 0.0f), vec3(0.0f, 0.25f + randf() * 0.25f, 0.5f + randf() * 0.25f), 2560.0f);
            return;
        }
        float g = min(1.0f, fabsf(sinf(fxFrame * PI2 / 64.0f)) + randf() * 0.2f);
        light.set(level, entity, getRoomIndex(), staff(1), vec3(0.0f, g * 0.5f, g * 0.25f), 2560.0f);
    }

    virtual bool hasPuffs() const {
        for (int i = 0; i < MAX_SOPHIA_BOLTS; i++)
            if (bolts[i].active)
                return true;
        return BossTR3::hasPuffs();
    }

    virtual void renderPuffs(MeshBuilder *mesh) {
        BossTR3::renderPuffs(mesh);
        for (int i = 0; i < MAX_SOPHIA_BOLTS; i++) {
            const Bolt &b = bolts[i];
            if (!b.active)
                continue;
            vec3  p    = b.prev.lerp(b.pos, fxTick);
            vec3  d    = dirTo(b.yaw, b.pitch);
            float k    = b.harmless ? 1.0f - b.age / 16.0f : 1.0f;
            float size = b.big ? 96.0f : 48.0f;
            for (int j = 0; j < 12; j++) {
                float f = 1.0f - j / 12.0f;
                Puffs::draw(level, mesh, puffs.seq, p - d * (j * size * 0.6f), size * (0.4f + 0.6f * f), vec3(96.0f * f, 255.0f, 160.0f) * (f * k));
            }
        }
    }
};

// Willard as a spider (WillBossControl): he runs round the pit of the meteorite after Lara, knocks and bites her, and his
// plasma burns her to death once she is in one of the four caves with an artefact. Without all four of them he only
// gets knocked out for a while
#define WILLARD_HP          200.0f
#define WILLARD_STEPS       16
#define WILLARD_CAVES       4
#define WILLARD_KNOCKOUT    280     // ticks
#define WILLARD_CLAWS       0x900000

struct Willard : BossTR3 {

    enum {
        STATE_STOP, STATE_WALK, STATE_LUNGE, STATE_KILL, STATE_STUNNED, STATE_KNOCKOUT, STATE_GET_UP, STATE_WALK_HIT_1,
        STATE_WALK_HIT_2, STATE_TURN, STATE_SHOOT
    };

    enum { ANIM_KILL = 6, ANIM_STUNNED = 7 };

    enum { MESH_CLAW_L = 20, MESH_CLAW_R = 23 };

    int   way[WILLARD_STEPS], wayCount;     // the markers of his way round
    int   caves[WILLARD_CAVES], cavesCount;
    int   step, laraStep;                   // the markers next to him and to Lara
    int   direction, wanted;                // round the pit
    bool  down, mortal, bitten, falling;
    int   outTime;

    Willard(IGame *game, int entity) : BossTR3(game, entity, WILLARD_HP, 102, 50.0f), wayCount(0), cavesCount(0), step(-1), laraStep(-1),
        direction(1), wanted(1), down(false), mortal(false), bitten(false), falling(false), outTime(0) {
        stepHeight =  1024;
        dropHeight = -1024;
        // the original has the last one of a level first
        for (int i = level->entitiesBaseCount - 1; i >= 0; i--) {
            const TR::Entity &e = level->entities[i];
            if (e.room != getEntity().room)
                continue;
            if (e.type == TR::Entity::AI_PATH && wayCount < WILLARD_STEPS)
                way[wayCount++] = i;
            if (e.type == TR::Entity::AI_CHECK && cavesCount < WILLARD_CAVES)
                caves[cavesCount++] = i;
        }
    }

    virtual uint16 saveValue() {
        return uint16((direction < 0 ? 1 : 0) | (wanted < 0 ? 2 : 0) | (down ? 4 : 0) | (mortal ? 8 : 0) | (outTime << 4));
    }

    virtual void loadValue(uint16 value) {
        direction = (value & 1) ? -1 : 1;
        wanted    = (value & 2) ? -1 : 1;
        down      = (value & 4) != 0;
        mortal    = (value & 8) != 0;
        outTime   = value >> 4;
        step      = laraStep = -1;
    }

    virtual bool isActiveTarget() {
        return !down && BossTR3::isActiveTarget();
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (down || health <= 0.0f)
            return;
        if (damage < health) {
            BossTR3::hit(damage, enemy, hitType);
            return;
        }
        health = 1.0f;  // down but not dead
        down   = true;
        wound  = true;
    }

    int artefacts() {
        int count = 0;
        for (int i = 0; i < 4; i++) {
            int *items = game->invCount(TR::Entity::Type(TR::Entity::STONE_ITEM_1 + i));
            if (items && *items > 0)
                count++;
        }
        return count;
    }

    float distTo(int marker, const vec3 &p) {
        const TR::Entity &e = level->entities[marker];
        return distTR3(vec3(float(e.x), 0.0f, float(e.z)) - p);
    }

    // the marker of the way nearest to a point, one of the next ones once known
    int nearestStep(int last, const vec3 &p) {
        int   best = -1;
        float dist = 0.0f;
        for (int i = last < 0 ? 0 : last - 1; i < (last < 0 ? wayCount : last + 2); i++) {
            int   n = (i + wayCount) % wayCount;
            float d = distTo(way[n], p);
            if (best < 0 || d < dist) {
                best = n;
                dist = d;
            }
        }
        return best;
    }

    void headFor(const vec3 &p) {
        waypoint = p;
    }

    // a hit that may be her last: he has her in his claws then
    void hurtLara(float damage, bool blood) {
        Character *lara = getLara();
        if (lara->health <= 0.0f)
            return;
        bool last = lara->health <= damage;
        if (blood) {
            game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), getJoint(MESH_CLAW_L) * vec3(19.0f, -13.0f, 3.0f));
            game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), getJoint(MESH_CLAW_R) * vec3(19.0f, -13.0f, 3.0f));
        }
        lara->hit(damage, this, last ? TR::HIT_YETI : TR::HIT_DEFAULT);
        if (last) {
            setAnimation(ANIM_KILL);
            maxTurn = 0;
        }
    }

    virtual void burnLara(Character *lara) {
        for (int i = 0; i < 15; i += 2)
            addBall(BALL_DROP, lara->getJoint(i).pos, rnd() * 2 * TR3_ANGLE);
        burst(lara->pos - vec3(0.0f, 512.0f, 0.0f), 16, 40.0f, 200.0f);
        Flame::catchFire(game, lara);
        lara->hit(lara->health + 1.0f, this);
    }

    // he falls for the last time, true once he lies there
    bool fallen() {
        if (!falling) {
            falling = true;
            setAnimation(ANIM_STUNNED);
        }
        return state != STATE_STUNNED || animation.frameIndex >= animation.framesCount - 4;
    }

    void knockedOut() {
        bool all = artefacts() == 4;
        maxTurn = 0;
        if (all && mortal) {
            if (fallen()) {
                health = 0.0f;
                explode();
            }
            return;
        }
        switch (state) {
            case STATE_STOP     : goal    = STATE_STUNNED;    break;
            case STATE_STUNNED  : outTime = WILLARD_KNOCKOUT; break;
            case STATE_KNOCKOUT :
                if (--outTime < 0) {
                    outTime = 0;
                    goal    = STATE_GET_UP;
                }
                break;
            case STATE_GET_UP   :
                health  = WILLARD_HP;
                down    = false;
                mortal  = all;
                maxTurn = 364;
                break;
            default             : goal = STATE_STOP;
        }
    }

    // the end goes on with no health left
    virtual int deathState() { return state; }

    virtual void dying() {
        if (explodeCount || fallen())
            explode();
    }

    virtual void onBlast() {
        for (int i = 0; i < 24; i += 3)
            addBall(BALL_BURST, getJoint(i).pos, rnd() * 2 * TR3_ANGLE);
    }

    virtual void control() {
        if (down) {
            headFor(pos + getDir() * 1024.0f);
            knockedOut();
            return;
        }
        if (!wayCount || !cavesCount)
            return;

        Character *lara = getLara();
        step     = nearestStep(step, pos);
        laraStep = nearestStep(laraStep, lara->pos);

        int cave = 0;
        for (int i = 1; i < cavesCount; i++)
            if (distTo(caves[i], lara->pos) < distTo(caves[cave], lara->pos))
                cave = i;

        bool alive = lara->health > 0.0f;
        bool fire  = distTo(caves[cave], lara->pos) < distTo(way[laraStep], lara->pos) || pos.y > lara->pos.y + 2048.0f;
        bool reach = distTo(caves[cave], pos) < 0x1000000;

        if (alive && touching()) {
            hurtLara(10.0f, false);
            if (lara->health <= 0.0f)
                return;
        }

        int d = laraStep - step;
        if (direction < 0 && ((d < 0 && d > -6) || d > 10))
            wanted = 1;
        else if (direction > 0 && ((d > 0 && d < 6) || d < -10))
            wanted = -1;

        const TR::Entity &e = level->entities[way[step]];
        float a = e.rotation;
        headFor(vec3(float(e.x), pos.y, float(e.z)) + vec3(sinf(a), 0.0f, cosf(a)) * (1024.0f * direction));

        switch (state) {
            case STATE_STOP :
                maxTurn = 0;
                bitten  = false;
                if (direction != wanted)
                    goal = STATE_TURN;
                else if (fire && info.ahead && reach && alive)
                    goal = STATE_SHOOT;
                else
                    goal = info.bite && info.dist < TR3_MID ? STATE_LUNGE : STATE_WALK;
                break;
            case STATE_WALK :
                maxTurn = 910;
                bitten  = false;
                if (direction != wanted || (fire && info.ahead && reach))
                    goal = STATE_STOP;
                else if (info.bite && info.dist < 0x240000) {
                    if ((rnd() & 3) == 1)
                        goal = STATE_STOP;
                    else
                        goal = animation.frameIndex >= 30 ? STATE_WALK_HIT_1 : STATE_WALK_HIT_2;
                }
                break;
            case STATE_LUNGE :
                headFor(lara->pos);
                maxTurn = 364;
                if (!bitten && (touching() & WILLARD_CLAWS)) {
                    bitten = true;
                    hurtLara(440.0f, true);
                }
                break;
            case STATE_KILL :
                maxTurn = 0;
                if (onFrame(0) || onFrame(43) || onFrame(95) || onFrame(105))
                    game->addEntity(TR::Entity::BLOOD, getRoomIndex(), getJoint(MESH_CLAW_L) * vec3(19.0f, -13.0f, 3.0f));
                if (onFrame(61) || onFrame(91) || onFrame(101))
                    game->addEntity(TR::Entity::BLOOD, getRoomIndex(), getJoint(MESH_CLAW_R) * vec3(19.0f, -13.0f, 3.0f));
                break;
            case STATE_WALK_HIT_1 :
            case STATE_WALK_HIT_2 :
                if (!bitten && (touching() & WILLARD_CLAWS)) {
                    bitten = true;
                    hurtLara(220.0f, true);
                    if (lara->health <= 0.0f)
                        return;
                }
                if (fire && info.bite && reach)
                    goal = STATE_WALK;
                else if (info.bite && info.dist < 0x240000)
                    goal = state == STATE_WALK_HIT_1 ? STATE_WALK_HIT_2 : STATE_WALK_HIT_1;
                else
                    goal = STATE_WALK;
                break;
            case STATE_TURN :
                maxTurn = 0;
                bitten  = false;
                if (onFrame(51)) {
                    angle.y   = clampAngle(angle.y + PI);
                    direction = -direction;
                }
                break;
            case STATE_SHOOT :
                headFor(lara->pos);
                maxTurn = 364;
                if (onFrame(40) && alive) {
                    addBall(BALL_SEEKER, getJoint(MESH_CLAW_L) * vec3(-64.0f, 410.0f, 0.0f), angle.y - 4096 * TR3_ANGLE);
                    addBall(BALL_SEEKER, getJoint(MESH_CLAW_R) * vec3( 64.0f, 410.0f, 0.0f), angle.y + 4096 * TR3_ANGLE);
                }
                for (int i = 0; i < 2; i++) {
                    vec3  p = getJoint(i ? MESH_CLAW_R : MESH_CLAW_L) * vec3(i ? 64.0f : -64.0f, 410.0f, 0.0f);
                    float s = min(animation.frameIndex, min(16, animation.framesCount - animation.frameIndex)) * 6.0f + 8.0f;
                    puffs.add(p, vec3(0.0f, -8.0f, 0.0f), vec3(160.0f, 255.0f, 200.0f), vec3(32.0f, 192.0f, 128.0f), s, s * 0.4f, 6);
                }
                break;
        }
    }

    virtual void updateLight() {
        const Ball *ball = NULL;
        for (int i = 0; i < MAX_BOSS_BALLS; i++)
            if (balls[i].active && (!ball || balls[i].type == BALL_SEEKER))
                ball = &balls[i];
        if (!exploded && state == STATE_SHOOT && !down) {
            float f = clamp(min(animation.frameIndex, animation.framesCount - animation.frameIndex) / 16.0f, 0.0f, 1.0f);
            light.set(level, entity, getRoomIndex(), getJoint(17).pos, vec3(0.1f, 0.9f, 0.7f) * f, 3072.0f);
        } else if (ball)
            light.set(level, entity, ball->room, ball->pos, vec3(0.1f, 0.9f, 0.7f), ball->type == BALL_SEEKER ? 3328.0f : 1792.0f);
        else
            light.off(level, entity);
    }
};

// the fuse box behind the glass over the last roof of London: a shot blows it, the lightning kills Sophia (ControlFusebox)
struct FuseBox : Controller {
    bool blown;

    FuseBox(IGame *game, int entity) : Controller(game, entity), blown(false) {}

    virtual void setSaveData(const SaveEntity &data) {
        Controller::setSaveData(data);
        blown = flags.active == TR::ACTIVE;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (flags.active == TR::ACTIVE)
            return;
        flags.active = TR::ACTIVE;
        activate();
    }

    void blow() {
        blown = true;
        animation.setAnim(1);
        vec3 p = pos - getDir() * 420.0f - vec3(0.0f, 768.0f, 0.0f);
        game->addEntity(TR::Entity::EXPLOSION, getRoomIndex(), p);
        game->addEntity(TR::Entity::SMOKE, getRoomIndex(), p);
        game->playSound(TR::SND_EXPLOSION, p, Sound::PAN);
        game->checkTrigger(this, true);
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.type == TR::Entity::ENEMY_SOPHIA && e.controller)
                ((Sophia*)e.controller)->blowFuse();
        }
    }

    virtual void update() {
        if (isActive() && !blown)
            blow();
        updateAnimation(true);
        updateLights();
    }
};

#endif
