#ifndef H_CREATURE_TR3
#define H_CREATURE_TR3

// what the creatures of Tomb Raider 3 have in common: the AI markers a level puts under them, what they know of their
// enemy, the moods, the joints that aim, the shots and the climbing. They think 30 times a second as in the original,
// their code speaks its units: 65536 angles in a circle, squared distances

#include "enemy.h"

#define TR3_ANGLE           (PI / 32768.0f)
#define TR3_SHOT_RANGE      0x4000000       // 8 blocks, squared
#define TR3_NEAR            0x100000        // a block, squared
#define TR3_MID             0x400000        // 2 blocks, squared
#define TR3_FAR             0x900000        // 3 blocks, squared
#define TR3_JOINT_STEP      910             // a joint turns 5 degrees a tick
#define TR3_JOINT_MAX       0x3000
#define TR3_MARKER_REACH    768.0f
#define TR3_VAULT_SHIFT     260
#define MAX_PUFFS_TR3       96

inline int angleTR3(float a) {
    return int16(int(a / TR3_ANGLE));
}

inline float distTR3(const vec3 &d) {
    return d.x * d.x + d.z * d.z;
}

// fire, smoke, gas and sparks of a creature, drawn with the four puffs a level has for all its fire and smoke
struct Puffs {
    struct Puff {
        vec3  pos, prev, vel, colorA, colorB;
        float sizeA, sizeB, gravity, friction;
        int   life, lifeMax;
    } items[MAX_PUFFS_TR3];

    int   seq;
    int   count;
    float tick;

    Puffs() : seq(-1), count(0), tick(0.0f) {}

    void init(TR::Level *level) {
        int16 m = level->getModelIndex(TR::Entity::MISC_SPRITES);
        if (m < 0)
            seq = -(m + 1);
    }

    void add(const vec3 &pos, const vec3 &vel, const vec3 &colorA, const vec3 &colorB, float sizeA, float sizeB, int life, float gravity = 0.0f, float friction = 0.0f) {
        Puff &p = items[count < MAX_PUFFS_TR3 ? count++ : rand() % MAX_PUFFS_TR3];
        p.pos      = p.prev = pos;
        p.vel      = vel;
        p.colorA   = colorA;
        p.colorB   = colorB;
        p.sizeA    = sizeA;
        p.sizeB    = sizeB;
        p.gravity  = gravity;
        p.friction = friction;
        p.life     = p.lifeMax = max(1, life);
    }

    // a lick of fire
    void addFire(const vec3 &pos, const vec3 &vel, float sizeA, float sizeB, int life, float gravity = 0.0f) {
        add(pos, vel, vec3(255.0f, float(160 + (rand() & 63)), 64.0f), vec3(float(192 + (rand() & 63)), float(64 + (rand() & 63)), 16.0f), sizeA, sizeB, life, gravity);
    }

    // a tick
    void step() {
        for (int i = 0; i < count; i++) {
            Puff &p = items[i];
            if (--p.life <= 0) {
                p = items[--count];
                i--;
                continue;
            }
            p.prev   = p.pos;
            p.vel   *= 1.0f - p.friction;
            p.vel.y += p.gravity;
            p.pos   += p.vel;
        }
    }

    void update() {
        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;
            step();
        }
    }

    static void draw(TR::Level *level, MeshBuilder *mesh, int seq, const vec3 &pos, float size, const vec3 &c) {
        vec3 v = pos - Core::viewPos.xyz();
        if (seq < 0 || fabsf(v.x) > 30000.0f || fabsf(v.y) > 30000.0f || fabsf(v.z) > 30000.0f)
            return;
        const TR::SpriteSequence &s = level->spriteSequences[seq];
        float m = max(c.x, max(c.y, c.z));
        int   f = m < 16.0f ? 3 : (m < 64.0f ? 2 : (m < 96.0f ? 1 : 0)); // the darker the later puff
        Color32 color(uint8(clamp(c.x * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.y * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.z * 0.5f, 0.0f, 255.0f)), 255);
        mesh->addDynSpriteSized(s.sStart + min(f, int(s.sCount) - 1), short3(int16(v.x), int16(v.y), int16(v.z)), int16(max(1.0f, size)), color);
    }

    void render(TR::Level *level, MeshBuilder *mesh) {
        for (int i = 0; i < count; i++) {
            Puff &p = items[i];
            float k = clamp((float(p.lifeMax - p.life) + tick) / float(p.lifeMax), 0.0f, 1.0f);
            vec3  c = p.colorA.lerp(p.colorB, min(1.0f, k * 2.0f));
            if (k > 0.6f)
                c = c * ((1.0f - k) / 0.4f);
            draw(level, mesh, seq, p.prev.lerp(p.pos, tick), lerp(p.sizeA, p.sizeB, k), c);
        }
    }
};

// the fire of a flamethrower or a breath of gas: clouds that fly on for 20 ticks and get at Lara near them
#define MAX_JET_CLOUDS  24
#define JET_LIFE        20
#define JET_REACH       350.0f

struct Jet {
    struct Cloud {
        vec3 pos, vel;
        int  life;
    } clouds[MAX_JET_CLOUDS];

    bool gas;

    Jet() : gas(false) {
        memset(clouds, 0, sizeof(clouds));
    }

    // speed as the original gives it, a quarter of the way of a tick
    void breathe(const vec3 &from, const vec3 &to, float speed, Puffs &puffs) {
        vec3 dir = (to - from).normal();
        for (int i = 0; i < MAX_JET_CLOUDS; i++) {
            Cloud &c = clouds[i];
            if (c.life > 0)
                continue;
            c.pos  = from;
            c.vel  = dir * (speed * 4.0f);
            c.life = JET_LIFE;
            break;
        }
        for (int i = 0; i < 3; i++) {
            vec3 v = dir * (i < 2 ? 32.0f + randf() * speed * 4.0f : speed * 4.0f);
            v += vec3(randf() - 0.5f, randf() - 0.5f, randf() - 0.5f) * 12.0f;
            float size = 64.0f + (rand() & 31);
            if (gas)
                puffs.add(from, v, vec3(64.0f, 192.0f, 48.0f), vec3(24.0f, 96.0f, 16.0f), size * 0.5f, size * 3.0f, 16 + (rand() & 7));
            else
                puffs.add(from, v, vec3(255.0f, 224.0f, 112.0f), vec3(224.0f, 96.0f, 24.0f), size * 0.5f, size * 3.0f, 12 + (rand() & 7), -1.0f);
        }
    }

    // a tick (ControlFlameThrower)
    void step(IGame *game, Controller *owner, Puffs &puffs) {
        TR::Level *level = game->getLevel();
        for (int i = 0; i < MAX_JET_CLOUDS; i++) {
            Cloud &c = clouds[i];
            if (c.life <= 0 || --c.life == 0)
                continue;
            c.pos += c.vel;
            int16 room = owner->getRoomIndex();
            TR::Room::Sector *s = level->getSector(room, c.pos);
            if (!s || c.pos.y >= level->getFloor(s, c.pos) || c.pos.y <= level->getCeiling(s, c.pos) || (!gas && level->rooms[room].flags.water)) {
                if (!gas)
                    puffs.addFire(c.pos - c.vel, vec3(0.0f, -8.0f, 0.0f), 96.0f, 160.0f, 12);
                c.life = 0;
                continue;
            }
            Character *lara = (Character*)game->getLara(c.pos);
            if (lara->health <= 0.0f || !lara->nearPoint(c.pos, JET_REACH))
                continue;
            if (gas)
                lara->addPoison(4.0f);
            else {
                lara->hit(3.0f, owner);
                Flame::catchFire(game, lara);
            }
        }
    }
};

struct CreatureTR3 : Enemy {

    enum {
        BIT_GUARD  = 1,
        BIT_AMBUSH = 2,
        BIT_PATROL = 4,
        BIT_MODIFY = 8,
        BIT_FOLLOW = 16,
        BIT_ALL    = 31,
        // kept with them in a save
        BIT_HURT    = 32,
        BIT_PATROL2 = 64,
        BIT_ALERTED = 128,
        BIT_REACHED = 256,
    };

    enum { AXIS_X, AXIS_Y, AXIS_Z };

    struct Info {           // of its enemy
        int   zone, enemyZone;
        float dist;         // squared
        int   angle, xAngle, facing;
        bool  ahead, bite;
    } info;

    struct Joint {          // a mesh turned on top of its animation
        int mesh, axis, value;
    } joints[4];
    int jointsCount;

    int   aiBits;
    int   aiTag;            // the angle of its marker, the markers of its way have the same
    bool  patrol2, alerted, hurtByLara, reachedGoal;
    bool  hitNow;           // hit since the last tick
    bool  headLeft, headRight;
    int   marker;           // it is on its way to, -1 for none
    vec3  markerPos;
    int   markerBox;
    Character *foe;         // Lara, another creature or none

    int   goal, required;   // states
    int   lastState;
    int   lastAnim, lastFrame, fromFrame;
    int   maxTurn;          // a tick
    int   turned;           // the last turn a tick, for the tilt
    float face;             // radians to turn on the spot in this tick
    int   headY, torsoX, torsoY, tiltY;
    float deadTick;

    Puffs       puffs;
    bool        burnout;    // a body come to rest, updated only until the last of its puffs is gone
    EffectLight light;
    float       lightTime;

    CreatureTR3(IGame *game, int entity, float health, int radius, float length = 0.0f) : Enemy(game, entity, health, radius, length, 1.0f),
        jointsCount(0), aiBits(0), aiTag(0), patrol2(false), alerted(false), hurtByLara(false), reachedGoal(false), hitNow(false),
        headLeft(false), headRight(false), marker(-1), markerBox(TR::NO_BOX), foe(NULL), goal(state), required(0), lastState(state),
        lastAnim(-1), lastFrame(0), fromFrame(0), maxTurn(182), turned(0), face(0.0f), headY(0), torsoX(0), torsoY(0), tiltY(0), deadTick(0.0f), lightTime(0.0f), burnout(false) {
        memset(&info, 0, sizeof(info));
        ai         = AI_FIXED;  // the moods are the ones of getMoodFixed()
        stepHeight =  256;
        dropHeight = -512;
        puffs.init(level);

        const TR::Entity &me = getEntity();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            int bit = markerBit(e.type);
            if (!bit || e.room != me.room || e.x != me.x || e.z != me.z)
                continue;
            aiBits |= bit;
            aiTag   = e.rotation.value;
        }
    }

    virtual ~CreatureTR3() {
        light.off(level, entity);
    }

    static int markerBit(TR::Entity::Type type) {
        switch (type) {
            case TR::Entity::AI_GUARD    : return BIT_GUARD;
            case TR::Entity::AI_AMBUSH   : return BIT_AMBUSH;
            case TR::Entity::AI_PATROL_1 : return BIT_PATROL;
            case TR::Entity::AI_MODIFY   : return BIT_MODIFY;
            case TR::Entity::AI_FOLLOW   : return BIT_FOLLOW;
            default                      : return 0;
        }
    }

    virtual bool getSaveData(SaveEntity &data) {
        Enemy::getSaveData(data);
        data.extraSize = sizeof(data.extra.monkey);
        data.extra.monkey.held = saveValue();
        data.extra.monkey.ai   = uint16(aiBits | (hurtByLara ? BIT_HURT : 0) | (patrol2 ? BIT_PATROL2 : 0) | (alerted ? BIT_ALERTED : 0) | (reachedGoal ? BIT_REACHED : 0));
        return true;
    }

    virtual void setSaveData(const SaveEntity &data) {
        Enemy::setSaveData(data);
        goal = lastState = state;
        required = 0;
        if (data.extraSize < sizeof(data.extra.monkey)) // a save from before it kept these
            return;
        loadValue(data.extra.monkey.held);
        int bits = data.extra.monkey.ai;
        aiBits      = bits & BIT_ALL;
        hurtByLara  = (bits & BIT_HURT)    != 0;
        patrol2     = (bits & BIT_PATROL2) != 0;
        alerted     = (bits & BIT_ALERTED) != 0;
        reachedGoal = (bits & BIT_REACHED) != 0;
        marker      = -1;
    }

    // a number of its own to keep in a save
    virtual uint16 saveValue()             { return 0; }
    virtual void   loadValue(uint16 value) {}

    virtual void onAlert(bool hurtByLaraFlag = false) {
        alerted = true;
        if (hurtByLaraFlag)
            hurtByLara = true;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (enemy && enemy->getEntity().isLara())
            hurtByLara = true;
        Enemy::hit(damage, enemy, hitType);
    }

    Character* getLara() {
        return (Character*)game->getLara(pos);
    }

    bool isLaraFoe() const {
        return marker < 0 && foe && foe->getEntity().isLara();
    }

    // Lara has it in her sights
    bool isAimedAt() {
        Character *lara = getLara();
        return lara->viewTarget == this && lara->hasWeaponDrawn();
    }

    static int rnd() {
        return randControl();
    }

// the enemy

    // Lara, unless a creature has more to choose from
    virtual Character* chooseFoe() { return getLara(); }
    // after a look at it: it may be none after all
    virtual void       checkFoe()  {}
    virtual bool       usesMarkers() { return aiBits != 0; }

    virtual bool crossesCorners() { return true; }

    int boxAt(const TR::Entity &e) {
        int dx, dz;
        return level->getSector(e.room, e.x, e.z, dx, dz).boxIndex;
    }

    // a marker under a creature is gone once it told it what to do, but for the starts of the ways in Nevada (GetAIPickups)
    bool isTaken(const TR::Entity &marker) const {
        if (marker.type == TR::Entity::AI_PATROL_2)
            return false;
        if (marker.type == TR::Entity::AI_PATROL_1 && (level->id == TR::LVL_TR3_AREA51 || level->id == TR::LVL_TR3_COMPOUND))
            return false;
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.isEnemy() && e.room == marker.room && e.x == marker.x && e.z == marker.z)
                return true;
        }
        return false;
    }

    bool findMarker(TR::Entity::Type type) {
        uint16 *zones = getZones();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.type != type || e.rotation.value != aiTag || isTaken(e))
                continue;
            int b = boxAt(e);
            if (b == TR::NO_BOX || (!isFlyer() && zones[b] != zone))
                continue;
            marker    = i;
            markerPos = vec3(float(e.x), float(e.y), float(e.z));
            markerBox = b;
            return true;
        }
        return false;
    }

    bool isFlyer() const {
        return flying || stand == STAND_UNDERWATER;
    }

    TR::Entity::Type markerType() const {
        return marker < 0 ? TR::Entity::NONE : level->entities[marker].type;
    }

    bool atMarker() {
        vec3 d = markerPos - pos;
        return fabsf(d.x) < TR3_MARKER_REACH && fabsf(d.y) < TR3_MARKER_REACH && fabsf(d.z) < TR3_MARKER_REACH;
    }

    // the triggers under the marker it got to
    void triggerMarker() {
        vec3 p = pos;
        int16 r = roomIndex;
        pos       = markerPos;
        roomIndex = level->entities[marker].room;
        game->checkTrigger(this, true);
        pos       = p;
        roomIndex = r;
    }

    // who the markers send it after (GetAITarget)
    void updateMarkers() {
        if (aiBits & BIT_GUARD) {
            marker = -1;
            foe    = getLara();
            if (alerted) {
                aiBits &= ~BIT_GUARD;
                if (aiBits & BIT_AMBUSH)
                    aiBits |= BIT_MODIFY;
            }
        } else if (aiBits & BIT_PATROL) {
            TR::Entity::Type type = patrol2 ? TR::Entity::AI_PATROL_2 : TR::Entity::AI_PATROL_1;
            if (alerted || hurtByLara) {
                aiBits &= ~BIT_PATROL;
                if (aiBits & BIT_AMBUSH)
                    aiBits |= BIT_MODIFY;
            } else if (markerType() != type) {
                findMarker(type);
            } else if (atMarker()) {
                triggerMarker();
                patrol2 = !patrol2;
            }
        } else if (aiBits & BIT_AMBUSH) {
            if ((aiBits & BIT_MODIFY) || hurtByLara) {
                if (markerType() != TR::Entity::AI_AMBUSH)
                    findMarker(TR::Entity::AI_AMBUSH);
                else if (atMarker()) {
                    triggerMarker();
                    reachedGoal = true;
                    marker      = -1;
                    foe         = getLara();
                    aiBits     &= ~(BIT_AMBUSH | BIT_MODIFY);
                    aiBits     |= BIT_GUARD;
                    alerted     = false;
                }
            } else {
                marker = -1;
                foe    = getLara();
            }
        } else if (aiBits & BIT_FOLLOW) {
            if (hurtByLara) {
                marker  = -1;
                foe     = getLara();
                alerted = true;
                aiBits &= ~BIT_FOLLOW;
            } else if (hitNow)
                aiBits &= ~BIT_FOLLOW;
            else if (markerType() != TR::Entity::AI_FOLLOW)
                findMarker(TR::Entity::AI_FOLLOW);
            else if (atMarker()) {
                reachedGoal = true;
                aiBits     &= ~BIT_FOLLOW;
            }
        }
    }

    virtual Character* chooseTarget() {
        hitNow = wound;
        foe    = NULL;
        if (usesMarkers()) {
            updateMarkers();
        } else {
            marker = -1;
            foe    = chooseFoe();
        }
        if (foe && !foe->getEntity().isLara() && foe->health <= 0.0f && marker < 0)
            foe = NULL;
        if (!foe && marker < 0)
            foe = getLara();
        updateInfo();
        checkFoe();
        return foe ? foe : getLara();
    }

    virtual bool hasEnemy() {
        return marker >= 0 || foe;
    }

    virtual vec3 goalPos() {
        return marker >= 0 ? markerPos : target->pos;
    }

    virtual int goalBox() {
        return marker >= 0 ? markerBox : target->box;
    }

    // CreatureAIInfo of the original, Lara for an enemy of none
    void updateInfo() {
        Character *lara  = getLara();
        Character *enemy = foe ? foe : lara;

        vec3  to    = marker >= 0 ? markerPos : enemy->pos;
        int   b     = marker >= 0 ? markerBox : enemy->box;
        float yaw   = marker >= 0 ? level->entities[marker].rotation.value * TR3_ANGLE : enemy->angle.y;
        bool  alive = marker < 0 && enemy->health > 0.0f;

        if (isFlyer()) {
            info.zone = info.enemyZone = 0;
        } else {
            info.zone      = zone;
            info.enemyZone = b == TR::NO_BOX ? -1 : getZones()[b];
        }
        if (b == TR::NO_BOX || level->boxes[b].overlap.block || (b == failBox && failTimer > 0.0f))
            info.enemyZone = -1;

        vec3 d = to - pos;
        if (marker < 0)
            d += vec3(enemy->velocity.x, 0.0f, enemy->velocity.z) * 14.0f; // where it will be
        d -= vec3(sinf(angle.y), 0.0f, cosf(angle.y)) * length;

        float a     = atan2f(d.x, d.z);
        info.dist   = (fabsf(d.x) > 32000.0f || fabsf(d.z) > 32000.0f) ? float(0x7FFFFFFF) : distTR3(d);
        info.angle  = angleTR3(clampAngle(a - angle.y));
        info.facing = angleTR3(clampAngle(a - yaw + PI));

        float up = pos.y - to.y;
        if (marker < 0 && enemy == lara && lara->getBoundingBoxLocal().min.y > -500.0f)
            up -= 384.0f; // she ducks or crawls
        d.x = fabsf(d.x);
        d.z = fabsf(d.z);
        info.xAngle = angleTR3(atan2f(up, d.x > d.z ? d.x + d.z * 0.5f : d.z + d.x * 0.5f));

        info.ahead = info.angle > -0x4000 && info.angle < 0x4000;
        info.bite  = info.ahead && alive && fabsf(to.y - pos.y) <= 512.0f;
    }

    // to Lara, whoever it goes for
    void getLaraInfo(int &laraAngle, float &laraDist) {
        if (isLaraFoe()) {
            laraAngle = info.angle;
            laraDist  = info.dist;
            return;
        }
        vec3 d    = getLara()->pos - pos;
        laraAngle = angleTR3(clampAngle(atan2f(d.x, d.z) - angle.y));
        laraDist  = distTR3(d);
    }

    // it goes straight for its enemy or takes its time
    virtual bool isViolent()              { return true; }
    virtual Mood adjustMood(Mood newMood) { return newMood; }

    virtual Mood getMoodFixed() {
        bool inZone = info.zone == info.enemyZone;
        Mood m      = mood;

        if (!hasEnemy())
            return MOOD_SLEEP;

        if (isViolent()) {
            switch (mood) {
                case MOOD_SLEEP  :
                case MOOD_STALK  : m = inZone ? MOOD_ATTACK : (hitNow ? MOOD_ESCAPE : mood); break;
                case MOOD_ATTACK : m = inZone ? MOOD_ATTACK : MOOD_SLEEP; break;
                case MOOD_ESCAPE : m = inZone ? MOOD_ATTACK : mood; break;
            }
        } else {
            switch (mood) {
                case MOOD_SLEEP  :
                case MOOD_STALK  :
                    if (alerted && !inZone)
                        m = info.dist > 3072 ? MOOD_STALK : MOOD_SLEEP;
                    else if (inZone)
                        m = (info.dist < TR3_FAR || (mood == MOOD_STALK && targetBox == TR::NO_BOX)) ? MOOD_ATTACK : MOOD_STALK;
                    break;
                case MOOD_ATTACK :
                    if (hitNow && (rnd() < 2048 || !inZone))
                        m = MOOD_STALK;
                    else if (!inZone && info.dist > 6144)
                        m = MOOD_SLEEP;
                    break;
                case MOOD_ESCAPE :
                    if (inZone && rnd() < 256)
                        m = MOOD_STALK;
                    break;
            }
        }
        return adjustMood(m);
    }

// the sight and the shots

    float headHeight(Controller *c) {
        Box b = c->getBoundingBoxLocal();
        return (b.min.y * 3.0f + b.max.y) * 0.25f;
    }

    bool seesPoint(float fromY, const vec3 &to) {
        TR::Location a, b;
        a.room = b.room = getRoomIndex();
        a.box  = b.box  = TR::NO_BOX;
        a.pos  = vec3(pos.x, fromY, pos.z);
        b.pos  = to;
        return trace(a, b);
    }

    // its enemy is ahead in the range of a gun with nothing between
    bool targetable() {
        if (marker >= 0 || !foe || foe->health <= 0.0f || !info.ahead || info.dist >= TR3_SHOT_RANGE)
            return false;
        return seesPoint(pos.y + headHeight(this), foe->pos + vec3(0.0f, headHeight(foe), 0.0f));
    }

    // Lara comes in the sight of its eyes, they turn with the head
    bool seesLara(int laraAngle, float laraDist) {
        Character *lara = getLara();
        int a = laraAngle - (jointsCount > 2 ? joints[2].value : 0);
        if (lara->health <= 0.0f || a <= -0x4000 || a >= 0x4000 || laraDist >= TR3_SHOT_RANGE)
            return false;
        return seesPoint(pos.y - 768.0f, lara->pos + vec3(0.0f, headHeight(lara), 0.0f));
    }

    // a shot, false if it can't see its enemy (it is ready for something else then). From 88% close up down to 25% at 8
    // blocks, hardly at all at her side while she runs across (the 32-bit overflow of the original is part of it)
    bool shoot(int mesh, const vec3 &offset, float damage) {
        bool can = targetable();
        bool hit = false;
        if (can) {
            vec3  dir   = foe->getDir();
            int32 speed = int32(foe->velocity.x * dir.x + foe->velocity.z * dir.z);
            int32 side  = int32(speed * sinf(info.facing * TR3_ANGLE));
            int32 lead  = int32(uint32(side) * uint32(TR3_SHOT_RANGE)) / 300;
            int32 dist  = int32(uint32(int32(info.dist)) + uint32(lead) * uint32(lead));
            hit = dist <= TR3_SHOT_RANGE && rnd() < (TR3_SHOT_RANGE - int32(info.dist)) / 0xCCC + 0x2000;
        }

        lightTime = 0.1f;
        game->addMuzzleFlash(this, mesh, vec3(offset.x, -offset.z, offset.y - 180.0f), -1);

        if (damage <= 0.0f || !can)
            return can;

        if (foe->getEntity().isLara()) {
            if (hit) {
                foe->hit(damage, this);
                game->addEntity(TR::Entity::BLOOD, foe->getRoomIndex(), foe->getJoint(rand() % foe->getModel()->mCount).pos);
                game->playSound(50, foe->pos, Sound::PAN); // LARA_BULLETHIT
            } else {
                TR::Level::FloorInfo floor;
                getFloorInfo(foe->getRoomIndex(), foe->pos, floor);
                vec3 p(foe->pos.x + (randf() - 0.5f) * 512.0f, floor.floor, foe->pos.z + (randf() - 0.5f) * 512.0f);
                game->addEntity(TR::Entity::RICOCHET, foe->getRoomIndex(), p);
                game->playSound(TR::SND_RICOCHET, p, Sound::PAN);
            }
        } else if (hit) {
            foe->hit(floorf(damage / 10.0f), this);
            game->addEntity(TR::Entity::BLOOD, foe->getRoomIndex(), foe->getJoint(rand() % foe->getModel()->mCount).pos);
        }
        return can;
    }

    // hits what it fights with its meshes: Lara once they touch her, another creature close to it
    bool strike(int mask, int mesh, const vec3 &offset, float damage, float damageOther) {
        if (marker >= 0 || !foe)
            return false;
        bool isLara = foe->getEntity().isLara();
        if (isLara) {
            if (!(touching() & mask))
                return false;
        } else {
            vec3 d = foe->pos - pos;
            if (damageOther <= 0.0f || fabsf(d.x) >= 256.0f || fabsf(d.y) > 256.0f || fabsf(d.z) >= 256.0f)
                return false;
        }
        foe->hit(isLara ? damage : damageOther, this);
        game->addEntity(TR::Entity::BLOOD, foe->getRoomIndex(), getJoint(mesh) * offset);
        game->playSound(70, pos, Sound::PAN); // LARA_THUD
        return true;
    }

    // a low wall between it and Lara to duck behind
    bool hasCover(int laraAngle, float laraDist) {
        if (laraDist <= TR3_NEAR)
            return false;
        float a = angle.y + laraAngle * TR3_ANGLE;
        TR::Level::FloorInfo floor;
        getFloorInfo(getRoomIndex(), pos + vec3(sinf(a), 0.0f, cosf(a)) * 1024.0f, floor);
        return pos.y > floor.floor + 384.0f && pos.y < floor.floor + 1152.0f;
    }

    // a guard looks around
    int lookAround() {
        if (aiBits & BIT_MODIFY)
            return 0;
        int r = rnd();
        if (r < 256)
            headLeft = headRight = true;
        else if (r < 384) {
            headLeft  = true;
            headRight = false;
        } else if (r < 512) {
            headLeft  = false;
            headRight = true;
        }
        if (headLeft == headRight)
            return 0;
        return headLeft ? -0x4000 : 0x4000;
    }

    // it saw Lara, and so do the others of its kind
    void alertGuards(int sound) {
        if (!alerted)
            game->playSound(sound, pos, Sound::PAN);
        alerted = true;
        Character::alertAllGuards(getEntity().type);
    }

// the states

    void aim() { // the chest at its enemy
        if (info.ahead) {
            torsoX = info.xAngle;
            torsoY = info.angle;
        }
    }

    void faceEnemy(int step) {
        face = clamp(info.angle, -step, step) * TR3_ANGLE;
    }

    void setAnimation(int anim) {
        animation.setAnim(anim);
        goal      = lastState = state;
        required  = 0;
        lastAnim  = anim;
        lastFrame = fromFrame = animation.frameIndex;
    }

    // the animation went over the frame since the last tick
    bool onFrame(int frame) const {
        return frame >= fromFrame && frame <= animation.frameIndex;
    }

    void updateFrame() {
        if (animation.index != lastAnim || animation.frameIndex < lastFrame)
            fromFrame = max(0, animation.frameIndex - int(Core::deltaTime * 30.0f));
        lastAnim  = animation.index;
        lastFrame = animation.frameIndex;
    }

    virtual void onFlamed() {}  // in the fire of a flamethrower

    virtual void control() {}   // a tick alive
    virtual void die()     {}   // the first tick dead, the animation of its death
    virtual void dying()   {}   // the ticks after it
    virtual int  deathState()   { return -1; }

    int think30() {
        if (state != lastState) {
            goal = lastState = state;
            if (state == required)
                required = 0;
        }
        if (animation.index != lastAnim)
            thinkTime = 1.0f / 30.0f; // no animation goes by unseen, some last a frame
        updateFrame();

        if (health <= 0.0f) {
            deadTick += Core::deltaTime * 30.0f;
            if (state != deathState()) {
                headY = torsoX = torsoY = tiltY = maxTurn = 0;
                face  = 0.0f;
                die();
                goal = lastState = state;
            } else if (deadTick >= 1.0f) {
                deadTick -= floorf(deadTick);
                headY = torsoX = torsoY = tiltY = 0;
                chooseTarget();
                target = foe ? foe : getLara();
                dying();
                updateJoints();
                fromFrame = animation.frameIndex + 1;
            }
            return goal;
        }

        if (!think(false))
            return goal;

        headY = torsoX = torsoY = tiltY = 0;
        face  = 0.0f;
        control();
        torsoY = clamp(torsoY, -0x2000, 0x2000);
        updateJoints();
        fromFrame = animation.frameIndex + 1;
        return goal;
    }

    virtual int getStateGround()     { return think30(); }
    virtual int getStateAir()        { return think30(); }
    virtual int getStateUnderwater() { return think30(); }
    virtual int getStateDeath()      { return think30(); }

// the body

    void addJoint(int mesh, int axis) {
        Joint &j = joints[jointsCount++];
        j.mesh  = mesh;
        j.axis  = axis;
        j.value = 0;
    }

    // the chest turns and leans to its enemy, the head turns
    void setHuman(int chest, int head) {
        addJoint(chest, AXIS_Y);
        addJoint(chest, AXIS_X);
        addJoint(head,  AXIS_Y);
        jointChest = chest;
        jointHead  = head;
    }

    void turnJoint(int index, int value) {
        if (index >= jointsCount)
            return;
        Joint &j = joints[index];
        j.value = clamp(j.value + clamp(value - j.value, -TR3_JOINT_STEP, TR3_JOINT_STEP), -TR3_JOINT_MAX, TR3_JOINT_MAX);
    }

    virtual void updateJoints() {
        turnJoint(0, torsoY);
        turnJoint(1, torsoX);
        turnJoint(2, headY);
    }

    void applyJoints() {
        animation.overrideMask = 0;
        for (int i = 0; i < jointsCount; i++) {
            const Joint &j = joints[i];
            float a = j.value * TR3_ANGLE;
            quat  q = rotYXZ(vec3(j.axis == AXIS_X ? a : 0.0f, j.axis == AXIS_Y ? a : 0.0f, j.axis == AXIS_Z ? a : 0.0f));
            if (!(animation.overrideMask & (1 << j.mesh))) {
                animation.overrides[j.mesh] = animation.getJointRot(j.mesh);
                animation.overrideMask |= 1 << j.mesh;
            }
            animation.overrides[j.mesh] = animation.overrides[j.mesh] * q;
        }
    }

    // to the point it heads for (CreatureTurn), also on the spot
    void turnBody() {
        float ticks = Core::deltaTime * 30.0f;
        int   w     = maxTurn;
        turned = 0;
        if (w && target) {
            vec3 d = waypoint - pos;
            int  a = angleTR3(clampAngle(atan2f(d.x, d.z) - angle.y));
            if ((a > 0x4000 || a < -0x4000) && distTR3(d) < SQR(animation.getSpeed() * 16384.0f / w))
                w /= 2;
            turned   = clamp(a, -w, w);
            angle.y += turned * TR3_ANGLE * min(ticks, 1.0f);
        }
        angle.y = clampAngle(angle.y + face * ticks);
        angle.z = lerp(angle.z, (health > 0.0f ? tiltY * 4 : 0) * TR3_ANGLE, min(1.0f, 4.0f * Core::deltaTime));
    }

    // the walls it climbs and the blocks it jumps down, 0 for none (CreatureVault)
    int vault(int anim4, int anim2, int anim3, int animDown, int shift = TR3_VAULT_SHIFT) {
        vec3 old = pos;
        TR::Level::FloorInfo floor;
        getFloorInfo(getRoomIndex(), old, floor);
        old.y = floor.floor;

        Enemy::updatePosition();

        getFloorInfo(getRoomIndex(), pos, floor);
        int clicks = int(floorf((old.y - floor.floor) / 256.0f + 0.5f));
        if (!((clicks >= 2 && clicks <= 4) || clicks == -4) || !vaultTo(old, shift))
            return 0;
        maxTurn = 0;
        setAnimation(clicks == 2 ? anim2 : (clicks == 3 ? anim3 : (clicks == 4 ? anim4 : animDown)));
        return clicks;
    }

    // the water is deadly for the ones that don't swim
    void checkDrown() {
        if (health <= 0.0f || stand == STAND_UNDERWATER || stand == STAND_ONWATER)
            return;
        int16 room = getRoomIndex();
        level->getSector(room, pos - vec3(0.0f, 512.0f, 0.0f));
        if (level->rooms[room].flags.water)
            hit(health);
    }

    virtual void move() {
        Enemy::updatePosition();
    }

    virtual void updatePosition() {
        turnBody();
        move();
        checkDrown();
        applyJoints();
    }

    virtual void update() {
        if (burnout) {
            puffs.update();
            if (!puffs.count) {
                burnout = false;
                deactivate();
            }
            return;
        }

        Enemy::update();
        puffs.update();

        if (flags.state == TR::Entity::asActive) {
            updateLight();
            return;
        }

    // its last update: nothing would take the light and the puffs away any more
        light.off(level, entity);
        if (health <= 0.0f && flags.state == TR::Entity::asInactive && puffs.count) {
            burnout = true;
            flags.state = TR::Entity::asActive;
        }
    }

    virtual void updateLight() {
        if (lightTime > 0.0f) {
            lightTime -= Core::deltaTime;
            light.set(level, entity, getRoomIndex(), pos + getDir() * 512.0f - vec3(0.0f, 512.0f, 0.0f), vec3(0.75f, 0.5f, 0.12f), 2560.0f);
        } else
            light.off(level, entity);
    }

    virtual bool hasPuffs() const { return puffs.count > 0; }

    virtual void renderPuffs(MeshBuilder *mesh) {
        puffs.render(level, mesh);
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (type == Shader::SPRITE)
            renderPuffs(mesh);
        else
            Enemy::render(frustum, mesh, type, caustics);
    }
};

#endif
