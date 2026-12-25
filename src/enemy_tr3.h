#ifndef H_ENEMY_TR3
#define H_ENEMY_TR3

// Tomb Raider III enemies

#include "enemy.h"
#include "creature_tr3.h"

// TR3 monkeys of India: they sit about, eat and scratch, and leave Lara alone till she hurts one. That one comes at
// her from then on with a low or a high bite or a jump, it climbs up to a block and drops from one.
// One with nothing to do goes for a small medipack it can reach, takes it to an ambush marker and leaves it there, the
// one of the key marker takes the key and keeps it till it dies. The patrol markers send one to and fro between them
#define MONKEY_DAMAGE         40
#define MONKEY_DAMAGE_JUMP    50
#define MONKEY_TOUCH          0x2400
#define MONKEY_DIST_ROLL      1024
#define MONKEY_WALK_TURN      (DEG2RAD * 7 * 30)
#define MONKEY_RUN_TURN       (DEG2RAD * 11 * 30)
#define MONKEY_VAULT_SHIFT    128
#define MONKEY_DIST_ATTACK    341
#define MONKEY_DIST_JUMP      682
#define MONKEY_DIST_CALM      1024
#define MONKEY_SIT_CHANCE     0x100
#define MONKEY_MARKER_REACH   768
#define MONKEY_PICKUP_FRAME   12
#define MONKEY_SWAP_KEY       0x9090    // the meshes of the one of the key
#define MONKEY_SWAP_HELD      0x0100    // the head with the thing it took

struct Monkey : Enemy {

    enum {
        ANIM_DEATH   = 14,
        ANIM_CLIMB_4 = 17,
        ANIM_CLIMB_3 = 18,
        ANIM_CLIMB_2 = 19,
        ANIM_FALL_4  = 20,
        ANIM_FALL_3  = 21,
        ANIM_FALL_2  = 22,
    };

    enum {
        STATE_EMPTY,
        STATE_STOP,
        STATE_WALK,
        STATE_STAND,
        STATE_RUN,
        STATE_PICKUP,
        STATE_SIT,
        STATE_EAT,
        STATE_SCRATCH,
        STATE_ROLL,
        STATE_ANGRY,
        STATE_DEATH,
        STATE_ATTACK_LOW,
        STATE_ATTACK_HIGH,
        STATE_ATTACK_JUMP,
        STATE_CLIMB_4,
        STATE_CLIMB_3,
        STATE_CLIMB_2,
        STATE_FALL_4,
        STATE_FALL_3,
        STATE_FALL_2,
    };

    enum { // the markers of the level on its place
        BIT_GUARD  = 1,
        BIT_AMBUSH = 2,
        BIT_PATROL = 4,
        BIT_MODIFY = 8,
        BIT_FOLLOW = 16,
    };

    bool   friendly;    // peaceful until hurt only in levels with tigers (Jungle), hostile on sight in Temple/Ganges (as in original MonkeyControl)
    bool   hurtByLara;  // it is at peace with her till then when friendly
    int    aiBits;
    uint16 aiTag;       // the facing of its marker, the markers it goes to have the same
    bool   patrol2;     // on its way to the second patrol marker
    int    goal;        // the entity it goes to, -1 for none (Lara, once she hurt it)
    vec3   goalP;
    int    goalB;
    int    held;        // the pickup it carries, -1 for none

    Monkey(IGame *game, int entity) : Enemy(game, entity, 8, 102, 0.0f, 1.0f), friendly(false), hurtByLara(false), aiBits(0), aiTag(0), patrol2(false), goal(-1), goalB(TR::NO_BOX), held(-1) {
        ai         = AI_FIXED; // it goes for what it is after wherever it can reach it
        friendly   = level->getModelIndex(TR::Entity::ENEMY_TIGER) > 0; // original TR3: objects[TIGER].loaded (Jungle only)
        stepHeight =  1024;
        dropHeight = -1024;
        jointChest = -1;
        jointHead  = -1;

        const TR::Entity &me = getEntity();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            int bit = markerBit(e.type);
            if (!bit || (aiBits & bit) || e.room != me.room || e.x != me.x || e.z != me.z)
                continue;
            aiBits |= bit;
            aiTag   = e.rotation.value;
        }
        updateSwap();
    }

    static int markerBit(TR::Entity::Type type) {
        switch (type) {
            case TR::Entity::AI_GUARD    : return BIT_GUARD;
            case TR::Entity::AI_AMBUSH   : return BIT_AMBUSH;
            case TR::Entity::AI_PATROL_1 : return BIT_PATROL;
            case TR::Entity::AI_MODIFY   : return BIT_MODIFY;
            case TR::Entity::AI_FOLLOW   : return BIT_FOLLOW;
            default : return 0;
        }
    }

    // a marker on the place of a creature is its own and nowhere to go to
    bool markerSpent(const TR::Entity &m) {
        if (!markerBit(m.type))
            return false;
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.isEnemy() && e.room == m.room && e.x == m.x && e.z == m.z)
                return true;
        }
        return false;
    }

    int boxAt(int room, const vec3 &p) {
        int dx, dz;
        return level->getSector(room, int(p.x), int(p.z), dx, dz).boxIndex;
    }

    // the first thing of the type it can reach: a marker of its tag (any for an ambush one) or a pickup on the floor
    // no monkey left there
    bool findGoal(TR::Entity::Type type, bool tagged) {
        uint16 *zones = getZones();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.type != type)
                continue;
            vec3 p;
            int  room;
            if (e.isPickup()) {
                Controller *c = (Controller*)e.controller;
                if (!c || c->flags.invisible || c->flags.unused)
                    continue;
                p    = c->pos;
                room = c->getRoomIndex();
            } else {
                if ((tagged && e.rotation.value != aiTag) || markerSpent(e))
                    continue;
                p    = vec3(float(e.x), float(e.y), float(e.z));
                room = e.room;
            }
            int b = boxAt(room, p);
            if (b == TR::NO_BOX || zones[b] != zone)
                continue;
            goal  = i;
            goalP = p;
            goalB = b;
            return true;
        }
        return false;
    }

    TR::Entity::Type goalType() {
        return goal < 0 ? TR::Entity::NONE : level->entities[goal].type;
    }

    bool goalIsPickup() {
        return goal >= 0 && level->entities[goal].isPickup();
    }

    bool goalReached() {
        return fabsf(goalP.x - pos.x) < MONKEY_MARKER_REACH && fabsf(goalP.y - pos.y) < MONKEY_MARKER_REACH && fabsf(goalP.z - pos.z) < MONKEY_MARKER_REACH;
    }

    void updateGoal() {
        if (goalIsPickup()) { // Lara or another monkey was first
            Controller *c = (Controller*)level->entities[goal].controller;
            if (!c || c->flags.invisible)
                goal = -1;
            else
                goalP = c->pos;
        }

        if (aiBits & BIT_GUARD) {
            goal = -1;
            if (isHostile())
                aiBits &= ~BIT_GUARD;
        } else if (aiBits & BIT_PATROL) {
            TR::Entity::Type want = patrol2 ? TR::Entity::AI_PATROL_2 : TR::Entity::AI_PATROL_1;
            if (isHostile()) {
                aiBits &= ~BIT_PATROL;
                goal = -1;
            } else if (goalType() != want)
                findGoal(want, true);
            else if (goalReached()) {
                game->checkTrigger(this, true); // tomb3 box.cpp:1625-1631: reaching patrol marker fires heavy trigger
                patrol2 = !patrol2;
            }
        } else if (aiBits & BIT_AMBUSH) {
            if ((aiBits & BIT_MODIFY) || hurtByLara) {
                if (goalType() != TR::Entity::AI_AMBUSH)
                    findGoal(TR::Entity::AI_AMBUSH, false);
                else if (goalReached()) {
                    game->checkTrigger(this, true); // tomb3 box.cpp:1653-1663: reaching ambush marker fires heavy trigger
                    aiBits &= ~BIT_AMBUSH;
                    goal = -1;
                }
            } else
                goal = -1;
        } else if (aiBits & BIT_FOLLOW) {
            if (hurtByLara) {
                aiBits &= ~BIT_FOLLOW;
                goal = -1;
            } else if (goalType() != TR::Entity::AI_FOLLOW) {
                findGoal(TR::Entity::AI_FOLLOW, false);
            } else if (goalReached()) {
                aiBits &= ~BIT_FOLLOW;
                goal = -1;
            }
        } else if (held < 0) {
            if (hurtByLara)
                goal = -1; // she comes first
            else if (aiBits == BIT_MODIFY) {
                if (goalType() != TR::Entity::KEY_ITEM_4)
                    findGoal(TR::Entity::KEY_ITEM_4, false);
            } else if (goalType() != TR::Entity::MEDIKIT_SMALL)
                findGoal(TR::Entity::MEDIKIT_SMALL, false);
        } else if (goalIsPickup())
            goal = -1;
    }

    // the one of the key has meshes of its own, the head of both shows the thing they took
    void updateSwap() {
        bool   key  = aiBits == BIT_MODIFY;
        uint32 mask = (key ? MONKEY_SWAP_KEY : 0) | (held >= 0 ? MONKEY_SWAP_HELD : 0);
        int16  swap = int16(level->getModelIndex(key ? TR::Entity::MONKEY_KEY : TR::Entity::MONKEY_MEDIPACK) - 1);
        if (mask && swap > -1)
            meshSwap(1, swap, mask);
        else if (layers)
            layers[1].mask = 0;
    }

    void take() {
        Controller *c = (Controller*)level->entities[goal].controller;
        if (c && !c->flags.invisible) {
            c->flags.invisible = true;
            held = goal;
            if (aiBits != BIT_MODIFY)
                aiBits |= BIT_AMBUSH | BIT_MODIFY; // off to an ambush marker with it
        }
        goal = -1;
        updateSwap();
    }

    // at the marker the next monkey leaves it alone, the one of a dead monkey is free for all
    void leave(bool guarded) {
        if (held < 0)
            return;
        Controller *c = (Controller*)level->entities[held].controller;
        if (c && c->flags.state != TR::Entity::asInactive) { // do not re-drop an item Lara already collected
            TR::Level::FloorInfo info;
            getFloorInfo(getRoomIndex(), pos, info);
            c->pos       = vec3(pos.x, info.floor, pos.z);
            c->roomIndex = getRoomIndex();
            c->updateRoom();
            c->flags.invisible = false;
            c->flags.unused    = guarded;
        }
        held = -1;
        updateSwap();
    }

    bool isHostile() const {
        return hurtByLara || !friendly;
    }

    virtual bool hasEnemy() {
        return isHostile() || goal >= 0;
    }

    virtual Mood getMoodFixed() {
        if (target && target->inVehicle())
            return MOOD_ESCAPE; // flee from Lara on quadbike, as in original MonkeyControl
        return Enemy::getMoodFixed();
    }

    virtual vec3 goalPos() {
        return goal >= 0 ? goalP : target->pos;
    }

    virtual int goalBox() {
        return goal >= 0 ? goalB : target->box;
    }

    virtual bool getSaveData(SaveEntity &data) {
        Enemy::getSaveData(data);
        data.extraSize = sizeof(data.extra.monkey);
        data.extra.monkey.held = uint16(held + 1);
        data.extra.monkey.ai   = uint16(aiBits | (hurtByLara ? 0x20 : 0) | (patrol2 ? 0x40 : 0));
        return true;
    }

    virtual void setSaveData(const SaveEntity &data) {
        Enemy::setSaveData(data);
        if (data.extraSize < sizeof(data.extra.monkey)) // a save from before it kept these
            return;
        held       = int(data.extra.monkey.held) - 1;
        aiBits     = data.extra.monkey.ai & 0x1F;
        hurtByLara = (data.extra.monkey.ai & 0x20) != 0;
        patrol2    = (data.extra.monkey.ai & 0x40) != 0;
        goal       = -1;
        updateSwap();
    }

    virtual void onAlert(bool hurtByLaraFlag = false) {
        if (hurtByLaraFlag)
            hurtByLara = true;
        aiBits &= ~(BIT_GUARD | BIT_PATROL);
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (enemy && enemy->getEntity().isLara() && damage > 0.0f) {
            bool wasFriendly = !hurtByLara;
            hurtByLara = true;
            if (wasFriendly)
                Character::alertAllGuards(TR::Entity::ENEMY_MONKEY, true); // tomb3 monkey.cpp:105-106
        }
        Enemy::hit(damage, enemy, hitType);
        if (health <= 0.0f)
            leave(false);
    }

    void swipe(float damage) {
        if (flags.unused || !(touching() & MONKEY_TOUCH))
            return;
        bite(13, vec3(10.0f, 10.0f, 11.0f), damage);
        flags.unused = 1;
    }

    void face() { // it turns to what it is at without a step
        float w = DEG2RAD * 7.0f;
        angle.y += clamp(targetAngle, -w, w);
    }

    virtual int getStateGround() {
        updateGoal();

        if (!think(true))
            return state;

        bool toLara  = goal < 0 && isHostile();
        bool bored   = !hasEnemy() || mood == MOOD_SLEEP;
        bool escape  = (toLara || (target && target->inVehicle())) && mood == MOOD_ESCAPE;
        bool canBite = toLara && !escape && targetCanAttack;
        bool patrol  = (aiBits & BIT_PATROL) != 0;
        bool guard   = (aiBits & BIT_GUARD) != 0;
        // near enough to a pickup or an ambush marker to bend down for it
        bool atGoal  = goal >= 0 && !patrol && targetDist < MONKEY_DIST_JUMP && fabsf(goalP.y - pos.y) < 256.0f;
        // a calm one has no target, so it doesn't walk into her on its way
        bool nearLara = !hasEnemy() && target && (target->pos - pos).length2() < SQR(float(MONKEY_DIST_CALM));

        if (state != STATE_WALK)
            nextState = STATE_EMPTY;

        switch (state) {
            case STATE_SIT :
                flags.unused = 0;
                if (guard) {
                    if (!(randControl() & 0xF)) return (randControl() & 1) ? STATE_SCRATCH : STATE_EAT;
                    break;
                }
                if (patrol)
                    return STATE_WALK;
                if (escape)
                    return STATE_STAND;
                if (bored) {
                    if (!(randControl() & 0xF) && !nearLara) return STATE_WALK;
                    if (!(randControl() & 0xF)) return (randControl() & 1) ? STATE_SCRATCH : STATE_EAT;
                    break;
                }
                return STATE_STAND;
            case STATE_WALK :
                if (patrol)
                    break;
                if (escape)
                    return STATE_RUN;
                if (bored) {
                    if (nearLara || randControl() < MONKEY_SIT_CHANCE)
                        nextState = STATE_SIT; // it sits down at the end of the step
                    if (nextState == STATE_SIT)
                        return STATE_SIT;
                    break;
                }
                return STATE_STAND;
            case STATE_STAND :
                flags.unused = 0;
                if (guard) {
                    if (!(randControl() & 0xF)) return (randControl() & 1) ? STATE_ANGRY : STATE_SIT;
                    break;
                }
                if (patrol)
                    return STATE_WALK;
                if (escape)
                    return STATE_RUN;
                if (bored) {
                    if (!(randControl() & 0xF) && !nearLara) return STATE_WALK;
                    if (!(randControl() & 0xF)) return (randControl() & 1) ? STATE_ANGRY : STATE_SIT;
                    break;
                }
                if (canBite && targetDist < MONKEY_DIST_ATTACK)
                    return (target->pos.y < pos.y) ? STATE_ATTACK_HIGH : STATE_ATTACK_LOW;
                if (canBite && targetDist < MONKEY_DIST_JUMP)
                    return STATE_ATTACK_JUMP;
                if (atGoal)
                    return STATE_PICKUP;
                if (canBite && targetDist < MONKEY_DIST_ROLL)
                    return STATE_ROLL;
                return STATE_RUN;
            case STATE_RUN :
                if (guard)
                    return STATE_STAND;
                if (escape)
                    break;
                if (bored)
                    return STATE_ROLL;
                if (targetDist < MONKEY_DIST_JUMP)
                    return STATE_STAND;
                if (canBite && targetDist < MONKEY_DIST_ROLL)
                    return STATE_ROLL;
                break;
            case STATE_PICKUP :
                if (goal < 0)
                    break;
                if (!flags.unused && animation.frameIndex >= MONKEY_PICKUP_FRAME) {
                    flags.unused = 1;
                    if (goalIsPickup())
                        take();
                    else if (goalType() == TR::Entity::AI_AMBUSH && held >= 0) {
                        leave(true);
                        aiBits = 0;
                        goal   = -1;
                    }
                } else
                    face();
                break;
            case STATE_ATTACK_LOW  :
            case STATE_ATTACK_HIGH : face(); swipe(MONKEY_DAMAGE);      break;
            case STATE_ATTACK_JUMP : face(); swipe(MONKEY_DAMAGE_JUMP); break;
        }
        return state;
    }

    virtual int getStateDeath() {
        if (state == STATE_DEATH)
            return state;
        return animation.setAnim(ANIM_DEATH);
    }

    virtual void updatePosition() {
        if (state == STATE_DEATH) {
            animation.overrideMask = 0;
            return;
        }

        bool vaulting = state >= STATE_CLIMB_4;

        if (!vaulting) {
            float w = 0.0f;
            if (state == STATE_WALK) w = MONKEY_WALK_TURN;
            if (state == STATE_RUN || state == STATE_ROLL || state == STATE_ATTACK_JUMP) w = MONKEY_RUN_TURN;
            turn(state == STATE_RUN, w);
        }

        vec3 old = pos;
        TR::Level::FloorInfo infoA, infoB;
        getFloorInfo(getRoomIndex(), old, infoA);
        old.y = infoA.floor;

        Enemy::updatePosition();

        if (!vaulting) {
            getFloorInfo(getRoomIndex(), pos, infoB);
            int clicks = int(floorf((old.y - infoB.floor) / 256.0f + 0.5f));
            if (((clicks >= 2 && clicks <= 4) || (clicks <= -2 && clicks >= -4)) && vaultTo(old, MONKEY_VAULT_SHIFT)) {
                switch (clicks) {
                    case  2 : animation.setAnim(ANIM_CLIMB_2); break;
                    case  3 : animation.setAnim(ANIM_CLIMB_3); break;
                    case  4 : animation.setAnim(ANIM_CLIMB_4); break;
                    case -2 : animation.setAnim(ANIM_FALL_2);  break;
                    case -3 : animation.setAnim(ANIM_FALL_3);  break;
                    default : animation.setAnim(ANIM_FALL_4);
                }
            }
        }
    }
};

// TR3 cobra (India/South Pacific/Nevada): starts coiled at ANIM_SLEEP frame 45 and untargetable (DONT_TARGET)
// until Lara enters alert_radius (1.5 sectors in India/South Pacific, 1.25 sectors from London/Nevada onward).
// Returns to sleep past forget_radius (3.0 / 2.5 sectors). Strikes when ahead within attack_radius (1.0 / 2/3
// sector), when hit, or when Lara moves faster than walking (speed > 15), dealing 80 damage and 256 poison
// (as in original InitialiseCobra / CobraControl).
// Death anim [4] shares state 0 with wakeup, so death is tested by animation.index == ANIM_DEATH
#define COBRA_DAMAGE            80.0f
#define COBRA_POISON            256.0f
#define COBRA_ALERT_INDIA       1536.0f                     // sqrt(0x240000), 1.5 sectors
#define COBRA_FORGET_INDIA      3072.0f                     // sqrt(0x900000), 3.0 sectors
#define COBRA_ATTACK_INDIA      1024.0f                     // sqrt(0x100000), 1.0 sector
#define COBRA_ALERT_LATE        1280.0f                     // sqrt(0x190000), 1.25 sectors
#define COBRA_FORGET_LATE       2560.0f                     // sqrt(0x640000), 2.5 sectors
#define COBRA_ATTACK_LATE       682.0f                      // sqrt(0x718E4), 2/3 sector
#define COBRA_SLEEP_FRAME       45
#define COBRA_ANGLE_OFFSET      (3072.0f * PI / 32768.0f)   // ~16.875 deg hood alignment offset
#define COBRA_TURN              (1820.0f * PI / 32768.0f * 30.0f) // ~10 deg/tick (300 deg/s)
#define COBRA_HEAD_JOINT        13
#define COBRA_TOUCH             0x2000

struct Cobra : Enemy {

    enum {
        ANIM_AWAKE  = 0,
        ANIM_WAKEUP = 1,
        ANIM_SLEEP  = 2,
        ANIM_BITE   = 3,
        ANIM_DEATH  = 4,
    };

    enum {
        STATE_WAKEUP = 0,
        STATE_AWAKE  = 1,
        STATE_BITE   = 2,
        STATE_SLEEP  = 3,
    };

    Cobra(IGame *game, int entity) : Enemy(game, entity, 8, 102, 0.0f, 1.0f) {
        jointChest = -1;
        jointHead  = -1;
        animation.setAnim(ANIM_SLEEP, -COBRA_SLEEP_FRAME);
    }

    // Coiled cobras have DONT_TARGET in original TR3 until they awaken (InitialiseCobra / CobraControl)
    virtual bool isActiveTarget() {
        return Enemy::isActiveTarget() && state != STATE_SLEEP && animation.index != ANIM_DEATH;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (state == STATE_SLEEP || animation.index == ANIM_DEATH)
            return;
        Enemy::hit(damage, enemy, hitType);
    }

    virtual int getStateGround() {
        target    = chooseTarget();
        touchNow  = touchBits;
        touchBits = 0;

        bool  hitNow = wound;
        wound        = false;

        bool  india       = level->id < TR::LVL_TR3_ROOFS;
        float alertRange  = india ? COBRA_ALERT_INDIA  : COBRA_ALERT_LATE;
        float forgetRange = india ? COBRA_FORGET_INDIA : COBRA_FORGET_LATE;
        float attackRange = india ? COBRA_ATTACK_INDIA : COBRA_ATTACK_LATE;

        bool  alive     = target && target->health > 0.0f;
        vec3  d         = target ? (target->pos - pos) : vec3(0.0f);
        float dist      = sqrtf(d.x * d.x + d.z * d.z);
        float ang       = target ? shortAngle(angle.y, atan2f(d.x, d.z)) : 0.0f;
        bool  ahead     = fabsf(ang) < PI * 0.5f;
        float laraSpeed = target ? sqrtf(SQR(target->velocity.x) + SQR(target->velocity.z)) : 0.0f;
        bool  clear     = alive && !walledFrom(target);

        switch (state) {
            case STATE_SLEEP :
                flags.unused = 0;
                if (clear && dist < alertRange)
                    return STATE_WAKEUP;
                break;

            case STATE_WAKEUP :
                break;

            case STATE_AWAKE :
                flags.unused = 0;
                if (!alive || dist > forgetRange)
                    return STATE_SLEEP;
                if (clear && ((ahead && dist < attackRange) || hitNow || laraSpeed > 15.0f))
                    return STATE_BITE;
                break;

            case STATE_BITE :
                if (!flags.unused && clear &&
                    ((touching() & COBRA_TOUCH) ||
                     (animation.frameIndex >= 14 && animation.frameIndex <= 22 && dist < attackRange && ahead))) {
                    bite(COBRA_HEAD_JOINT, vec3(0.0f), COBRA_DAMAGE);
                    target->addPoison(COBRA_POISON);
                    flags.unused = 1;
                }
                break;
        }
        return state;
    }

    virtual int getStateDeath() {
        if (animation.index == ANIM_DEATH)
            return state;
        return animation.setAnim(ANIM_DEATH);
    }

    virtual void updatePosition() {
        if (animation.index == ANIM_DEATH || state == STATE_SLEEP)
            return;
        if (target && target->health > 0.0f) {
            vec3  d   = target->pos - pos;
            float ang = shortAngle(angle.y, atan2f(d.x, d.z) + COBRA_ANGLE_OFFSET);
            float w   = COBRA_TURN * Core::deltaTime;
            angle.y   = clampAngle(angle.y + clamp(ang, -w, w));
        }
    }
};

// TR3 Shiva statue warrior (Temple Ruins): awakens progressively from SHIVA_STATUE meshes, raises its crossed blades
// when shot and holds guard while tracking Lara until 3 seconds pass without gunfire, attacks with slash/chop combos,
// and progressively turns back into stone on death (hiding the dropped left scimitar mesh, as in DrawShiva).
#define SHIVA_HP            100.0f
#define SHIVA_RADIUS        341
#define SHIVA_SLASH_DAMAGE  150.0f
#define SHIVA_CHOP_DAMAGE   180.0f
#define SHIVA_WALK_TURN     (DEG2RAD * 4.0f * 30.0f)
#define SHIVA_GUARD_TIME    3.0f
#define SHIVA_ATTACK_RANGE  1280.0f // sqrt(0x190000) in original ShivaControl
#define SHIVA_CHOP_RANGE    1365.0f // sqrt(0x1C6E39) in original ShivaControl
#define SHIVA_TOUCH_L       ((1 << 10) | (1 << 13))   // 0x2400 (tomb3 shiva.cpp:17)
#define SHIVA_TOUCH_R       ((1 << 22) | (1 << 25))   // 0x2400000 (tomb3 shiva.cpp:18)
#define SHIVA_JOINT_L       10
#define SHIVA_JOINT_R       22
#define SHIVA_STATUE_MASK   0x07FFFFFF

struct Shiva : Enemy {

    enum {
        ANIM_WAIT       = 0,
        ANIM_STATUE     = 14,
        ANIM_KILL       = 18,
        ANIM_DEATH      = 22,
    };

    enum {
        STATE_WAIT      = 0,
        STATE_WALK      = 1,
        STATE_WAIT_DEF  = 2,
        STATE_WALK_DEF  = 3,
        STATE_STATUE    = 4,
        STATE_ATTACK_R  = 5,
        STATE_ATTACK_L  = 6,
        STATE_CHOP      = 7,
        STATE_WALK_BACK = 8,
        STATE_DEATH     = 9,
        STATE_KILL      = 10,
    };

    float  maxTurn;
    int    goalState;  // persists across frames until animation reaches its transition window
    float  guardTimer;   // seconds remaining in guard stance (reset to SHIVA_GUARD_TIME on any shot)
    bool   turnToTarget; // turn toward attacker when shot while stationary
    bool   hitDealt;     // melee damage already applied in current swing
    uint32 meshBits;   // alive meshes: 0 = full statue, SHIVA_STATUE_MASK = full Shiva
    float  meshTick;   // 30Hz step for awakening / death petrification
    bool   petrifying; // turning back to stone after ANIM_DEATH ends
    bool   hadCarried; // carried a scimitar pickup (hide joint 10 when petrified)

    Shiva(IGame *game, int entity) : Enemy(game, entity, SHIVA_HP, SHIVA_RADIUS, 0.0f, 1.0f),
        maxTurn(0.0f), goalState(STATE_STATUE), guardTimer(0.0f), turnToTarget(false), hitDealt(false),
        meshBits(0), meshTick(0.0f), petrifying(false), hadCarried(false) {
        ai         = AI_FIXED;
        jointChest = 7;
        jointHead  = 26;
        flags.invisible = false;
        animation.setAnim(ANIM_STATUE);
        initMeshOverrides();
        meshSwap(1, int16(level->getModelIndex(TR::Entity::SHIVA_STATUE) - 1));
        updateMeshes();
    }

    void updateMeshes() {
        if (!layers)
            return;
        uint32 baseMask   = 0xFFFFFFFF;
        uint32 statueMask = ~meshBits & SHIVA_STATUE_MASK;
        if (petrifying && hadCarried && !(meshBits & (1u << SHIVA_JOINT_L))) {
            baseMask   &= ~(1u << SHIVA_JOINT_L);
            statueMask &= ~(1u << SHIVA_JOINT_L);
        }
        layers[0].mask = baseMask;
        if (layers[1].model >= 0)
            layers[1].mask = statueMask;
    }

    virtual bool isActiveTarget() {
        return state != STATE_STATUE && Enemy::isActiveTarget();
    }

    virtual void deactivate(bool removeFromList = false) {
        if (health <= 0.0f && meshBits != 0 && !removeFromList) {
            if (carriedCount > 0)
                hadCarried = true;
            petrifying = true;
            meshTick   = 0.0f;
            return;
        }
        Enemy::deactivate(removeFromList);
    }

    virtual void setSaveData(const SaveEntity &data) {
        Enemy::setSaveData(data);
        goalState    = state;
        guardTimer   = (state == STATE_WAIT_DEF || state == STATE_WALK_DEF) ? SHIVA_GUARD_TIME : 0.0f;
        turnToTarget = false;
        hitDealt     = false;
        meshTick   = 0.0f;
        if (health <= 0.0f) {
            petrifying = (flags.state != TR::Entity::asActive);
            meshBits   = petrifying ? 0 : SHIVA_STATUE_MASK;
        } else {
            petrifying = false;
            meshBits   = (state == STATE_STATUE) ? 0 : SHIVA_STATUE_MASK;
        }
        updateMeshes();
    }

    virtual bool deflectsShot(Controller *attacker, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (state == STATE_STATUE)
            return true;
        if (health > 0.0f && (state == STATE_WAIT_DEF || state == STATE_WALK_DEF) && hitType == TR::HIT_DEFAULT && attacker) {
            vec3 d = attacker->pos - pos;
            if (d.x * sinf(angle.y) + d.z * cosf(angle.y) > 0.0f) {
                guardTimer = SHIVA_GUARD_TIME;
                return true;
            }
        }
        return false;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (state == STATE_STATUE)
            return;

        if (deflectsShot(enemy, hitType)) {
            game->playSound(TR::SND_RICOCHET, pos, Sound::PAN);
            vec3 p = getJoint(jointChest).pos + getDir() * 128.0f;
            Sprite *spark = (Sprite*)game->addEntity(TR::Entity::RICOCHET, getRoomIndex(), p);
            if (spark && enemy)
                spark->velocity = (enemy->pos - pos).normal();
            return;
        }

        if (carriedCount > 0)
            hadCarried = true;
        if (hitType == TR::HIT_DEFAULT) {
            guardTimer   = SHIVA_GUARD_TIME;
            turnToTarget = true;
        }
        Enemy::hit(damage, enemy, hitType);
    }

    void slash(float damage, int joint) {
        if (hitDealt || !(touching() & (SHIVA_TOUCH_L | SHIVA_TOUCH_R)))
            return;
        bite(joint, vec3(0.0f), damage);
        hitDealt = true;
    }

    virtual int getStateGround() {
        if (state == STATE_STATUE) {
            maxTurn = 0.0f;
            return (meshBits == SHIVA_STATUE_MASK) ? (goalState = STATE_WAIT) : STATE_STATUE;
        }

        if (!think(true))
            return goalState;

        bool alive    = target && target->health > 0.0f;
        bool guarding = alive && guardTimer > 0.0f;

        switch (state) {
            case STATE_WAIT :
                hitDealt = false;
                maxTurn  = 0.0f;
                if (!alive)
                    goalState = STATE_WAIT;
                else if (targetCanAttack && targetDist < SHIVA_ATTACK_RANGE)
                    goalState = STATE_ATTACK_R;
                else if (targetCanAttack && targetDist < SHIVA_CHOP_RANGE)
                    goalState = STATE_CHOP;
                else if (guarding)
                    goalState = STATE_WAIT_DEF;
                else if (mood == MOOD_ESCAPE) {
                    if (targetInView && targetDist < 1024.0f)
                        goalState = STATE_WALK_BACK; // tomb3 shiva.cpp:221-233
                    else if (randControl() < 1024)
                        goalState = STATE_WALK;
                } else if (mood == MOOD_SLEEP) {
                    if (randControl() < 1024)
                        goalState = STATE_WALK;
                } else
                    goalState = STATE_WALK;
                break;

            case STATE_WALK :
                hitDealt = false;
                maxTurn  = SHIVA_WALK_TURN;
                if (!alive || mood == MOOD_ESCAPE || mood == MOOD_SLEEP)
                    goalState = STATE_WAIT;
                else if (targetCanAttack && targetDist < SHIVA_CHOP_RANGE)
                    goalState = STATE_WAIT;
                else if (guarding)
                    goalState = STATE_WALK_DEF;
                else
                    goalState = STATE_WALK;
                break;

            case STATE_WAIT_DEF :
                maxTurn = 0.0f;
                if (!alive || (targetCanAttack && targetDist < SHIVA_CHOP_RANGE) || !guarding)
                    goalState = STATE_WAIT;
                else
                    goalState = STATE_WAIT_DEF;
                break;

            case STATE_WALK_DEF :
                hitDealt = false;
                maxTurn  = SHIVA_WALK_TURN;
                if (!alive || mood == MOOD_ESCAPE || mood == MOOD_SLEEP || (targetCanAttack && targetDist < SHIVA_ATTACK_RANGE) || !guarding)
                    goalState = STATE_WALK;
                else
                    goalState = STATE_WALK_DEF;
                break;

            case STATE_ATTACK_R :
                maxTurn = SHIVA_WALK_TURN;
                slash(SHIVA_SLASH_DAMAGE, SHIVA_JOINT_R);
                if (target && target->health <= 0.0f && hitDealt)
                    return animation.setAnim(ANIM_KILL); // tomb3 shiva.cpp:374-388
                break;

            case STATE_ATTACK_L :
                maxTurn = SHIVA_WALK_TURN;
                slash(SHIVA_SLASH_DAMAGE, SHIVA_JOINT_L);
                if (target && target->health <= 0.0f && hitDealt)
                    return animation.setAnim(ANIM_KILL);
                break;

            case STATE_CHOP :
                maxTurn = SHIVA_WALK_TURN;
                slash(SHIVA_CHOP_DAMAGE, SHIVA_JOINT_L);
                if (target && target->health <= 0.0f && hitDealt)
                    return animation.setAnim(ANIM_KILL);
                break;

            case STATE_KILL :
                maxTurn = 0.0f;
                if (target && (animation.frameIndex == 10 || animation.frameIndex == 21 || animation.frameIndex == 33))
                    game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), target->pos - vec3(0.0f, 384.0f, 0.0f));
                break;

            case STATE_WALK_BACK :
                maxTurn = SHIVA_WALK_TURN;
                if (guarding || (targetInView && targetDist < SHIVA_CHOP_RANGE))
                    goalState = STATE_WAIT;
                break;
        }
        return goalState;
    }

    virtual int getStateDeath() {
        if (carriedCount > 0)
            hadCarried = true;
        if (state == STATE_DEATH)
            return state;
        return animation.setAnim(ANIM_DEATH);
    }

    virtual void updatePosition() {
        if (guardTimer > 0.0f)
            guardTimer = max(0.0f, guardTimer - Core::deltaTime);

        if (state == STATE_STATUE && meshBits != SHIVA_STATUE_MASK) {
            meshTick += Core::deltaTime * 30.0f;
            while (meshTick >= 1.0f && meshBits != SHIVA_STATUE_MASK) {
                meshTick -= 1.0f;
                meshBits = ((meshBits << 1) | 1u) & SHIVA_STATUE_MASK;
            }
            updateMeshes();
        } else if (petrifying) {
            meshTick += Core::deltaTime * 30.0f;
            while (meshTick >= 1.0f && meshBits != 0) {
                meshTick -= 1.0f;
                meshBits >>= 1;
            }
            updateMeshes();
            if (meshBits == 0) {
                animation.overrideMask = 0;
                Enemy::deactivate();
                return;
            }
        } else if (state != STATE_STATUE && state != STATE_DEATH && meshBits != SHIVA_STATUE_MASK) {
            meshBits = SHIVA_STATUE_MASK;
            updateMeshes();
        }

        if (state == STATE_DEATH || state == STATE_STATUE) {
            animation.overrideMask = 0;
            return;
        }

        if (turnToTarget && target && (state == STATE_WAIT || state == STATE_WAIT_DEF)) {
            vec3  d    = target->pos - pos;
            float a    = clampAngle(atan2f(d.x, d.z) - angle.y);
            float step = SHIVA_WALK_TURN * 1.5f * Core::deltaTime;
            if (fabsf(a) <= step) {
                angle.y     += a;
                turnToTarget = false;
            } else {
                angle.y += (a > 0.0f ? step : -step);
            }
        } else {
            turnToTarget = false;
        }

        if (maxTurn > 0.0f)
            turn(state == STATE_WALK || state == STATE_WALK_DEF, maxTurn);

        Enemy::updatePosition();
    }
};

// TR3 India boss (Caves of Kaliya): Tony infused with the Infada Stone. Stands on the central rock until Lara enters
// the cavern, rises into the air transforming the surrounding water pool into boiling lava via flipmap, then hovers
// unleashing targeted fireballs, ceiling-bounce meteor showers, and expanding ground fire shockwaves. Explodes on
// death, dropping the Infada Stone onto the central rock.
#define TONY_HP                 200.0f
#define TONY_RADIUS             150
#define TONY_WAKE_DIST          (7.0f * 1024.0f)
#define TONY_CLOSE_DIST         (2.5f * 1024.0f)
#define TONY_TURN               (DEG2RAD * 5.0f * 30.0f)
#define TONY_FIREBALL_DAMAGE    200.0f  // tomb3 tonyboss.cpp:492-493
#define TONY_METEOR_DAMAGE      200.0f
#define TONY_RING_DAMAGE        25.0f
#define TONY_LIGHT_RADIUS       4096.0f
#define TONY_MAX_FIREBALLS      8
#define TONY_MAX_PUFFS          64
#define TONY_RING_SEGMENTS      32
#define TONY_JOINT_CHEST        7
#define TONY_JOINT_HAND_L       10
#define TONY_JOINT_HAND_R       13
#define TONY_JOINT_HEAD         14

struct Tony : Enemy {

    enum {
        ANIM_WAIT     = 0,
        ANIM_RISE     = 1,
        ANIM_FLOAT    = 2,
        ANIM_ATTACK_1 = 3,
        ANIM_ATTACK_2 = 4,
        ANIM_ATTACK_3 = 5,
        ANIM_DEATH    = 6,
    };

    enum {
        STATE_WAIT     = 0,
        STATE_RISE     = 1,
        STATE_FLOAT    = 2,
        STATE_ATTACK_1 = 3,
        STATE_ATTACK_2 = 4,
        STATE_ATTACK_3 = 5,
        STATE_DEATH    = 6,
    };

    enum {
        BALL_DIRECT  = 1,
        BALL_CEILING = 2,
        BALL_METEOR  = 3,
    };

    struct Fireball {
        int   kind;
        vec3  pos, prev, vel, aim;
        float size;
        int   life;
    } fireballs[TONY_MAX_FIREBALLS];

    struct Puff {
        vec3  pos, prev, vel;
        vec3  colorA, colorB;
        float sizeStart, sizeEnd;
        int   life, lifeMax;
    } puffs[TONY_MAX_PUFFS];

    struct Ring {
        bool  active;
        bool  harmful;
        bool  hitLara;
        vec3  origin;
        float radius;
        float maxRadius;
        float speed;
    } ring;

    int         spriteSeq;
    bool        flipped;
    bool        exploded;
    bool        fired;
    float       attackTimer;
    float       fxTick;
    int         fxFrame;
    EffectLight light;

    Tony(IGame *game, int entity) : Enemy(game, entity, TONY_HP, TONY_RADIUS, 0.0f, 1.0f),
        spriteSeq(-1), flipped(false), exploded(false), fired(false), attackTimer(0.8f), fxTick(0.0f), fxFrame(0) {
        memset(fireballs, 0, sizeof(fireballs));
        memset(puffs, 0, sizeof(puffs));
        memset(&ring, 0, sizeof(ring));
        ai         = AI_FIXED;
        jointChest = TONY_JOINT_CHEST;
        jointHead  = TONY_JOINT_HEAD;
        flags.invisible = false; // visibly stands on the central pedestal before triggering
        animation.setAnim(ANIM_WAIT);

        int16 m = level->getModelIndex(TR::Entity::MISC_SPRITES);
        if (m < 0)
            spriteSeq = -(m + 1);
    }

    virtual ~Tony() {
        light.off(level, entity);
    }

    bool hasEffects() const {
        if (ring.active)
            return true;
        for (int i = 0; i < TONY_MAX_FIREBALLS; i++)
            if (fireballs[i].kind)
                return true;
        for (int i = 0; i < TONY_MAX_PUFFS; i++)
            if (puffs[i].life > 0)
                return true;
        return false;
    }

    virtual bool isActiveTarget() {
        return health > 0.0f && flipped && state != STATE_WAIT && state != STATE_RISE && !exploded && Enemy::isActiveTarget();
    }

    virtual void deactivate(bool removeFromList = false) {
        if (exploded && hasEffects() && !removeFromList)
            return; // allow death explosion clouds to finish dissipating
        light.off(level, entity);
        memset(fireballs, 0, sizeof(fireballs));
        memset(puffs, 0, sizeof(puffs));
        ring.active = false;
        if (exploded)
            flags.invisible = true;
        Enemy::deactivate(removeFromList);
    }

    virtual void setSaveData(const SaveEntity &data) {
        Enemy::setSaveData(data);
        memset(fireballs, 0, sizeof(fireballs));
        memset(puffs, 0, sizeof(puffs));
        ring.active = false;
        flipped     = level->state.flags.flipped;
        exploded    = (health <= 0.0f && animation.frameIndex >= 110);
        fired       = false;
        visibleMask = exploded ? 0 : 0xFFFFFFFF;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (!flipped || state == STATE_WAIT || state == STATE_RISE || health <= 0.0f)
            return; // tomb3 tonyboss.cpp:611-612: invulnerable until BIGBOOM frame 56 completes

        // bypass Enemy::hit's immediate dropCarried() so the Infada Stone drops when Tony explodes at death frame 120
        Character::hit(damage, enemy, hitType);
        wound = true;

        if (health <= 0.0f) {
            memset(fireballs, 0, sizeof(fireballs));
            ring.active = false;
        }
    }

    void addPuff(const vec3 &p, const vec3 &v, float sStart, float sEnd, int life, const vec3 &cA, const vec3 &cB) {
        int slot = -1;
        int minLife = 0x7FFF;
        for (int i = 0; i < TONY_MAX_PUFFS; i++) {
            if (puffs[i].life <= 0) {
                slot = i;
                break;
            }
            if (puffs[i].life < minLife) {
                minLife = puffs[i].life;
                slot = i;
            }
        }
        if (slot < 0)
            return;
        Puff &q = puffs[slot];
        q.pos       = p;
        q.prev      = p;
        q.vel       = v;
        q.colorA    = cA;
        q.colorB    = cB;
        q.sizeStart = sStart;
        q.sizeEnd   = sEnd;
        q.life      = q.lifeMax = life;
    }

    void spawnBurst(const vec3 &center, int count, float speed, float size) {
        for (int i = 0; i < count; i++) {
            float a = randf() * PI * 2.0f;
            float e = (randf() - 0.35f) * PI;
            float spd = speed * (0.4f + randf() * 0.8f);
            vec3 v(cosf(e) * sinf(a) * spd, sinf(e) * spd - 12.0f, cosf(e) * cosf(a) * spd);
            addPuff(center + vec3(randf() * 64.0f - 32.0f, randf() * 64.0f - 32.0f, randf() * 64.0f - 32.0f),
                    v, size * 0.7f, size * 1.8f, 18 + (rand() & 15),
                    vec3(255.0f, 224.0f, 112.0f), vec3(255.0f, 64.0f, 16.0f));
        }
    }

    void spawnFireball(int kind, const vec3 &origin, const vec3 &vel, const vec3 &aim, float size) {
        for (int i = 0; i < TONY_MAX_FIREBALLS; i++) {
            if (fireballs[i].kind)
                continue;
            Fireball &b = fireballs[i];
            b.kind = kind;
            b.pos  = origin;
            b.prev = origin;
            b.vel  = vel;
            b.aim  = aim;
            b.size = size;
            b.life = 180;
            return;
        }
    }

    void spawnRing(bool harmful, float maxRadius, float speed) {
        ring.active    = true;
        ring.harmful   = harmful;
        ring.hitLara   = false;
        ring.origin    = vec3(pos.x, pos.y - 64.0f, pos.z);
        ring.radius    = 128.0f;
        ring.maxRadius = maxRadius;
        ring.speed     = speed;
    }

    void igniteLara(Character *lara) {
        if (!lara || lara->health <= 0.0f)
            return;
        Flame::catchFire(game, lara);
    }

    void explodeFireball(Fireball &b, Character *lara, bool directHit) {
        spawnBurst(b.pos, 10, 32.0f, 128.0f);
        // the original fireball burns Lara only when it reaches her, it has no splash
        if (directHit && lara) {
            lara->hit(b.kind == BALL_METEOR ? TONY_METEOR_DAMAGE : TONY_FIREBALL_DAMAGE, this);
            igniteLara(lara);
        }
        b.kind = 0;
    }

    void stepEffects() {
        Character *lara = target ? target : (Character*)game->getLara(pos);
        fxFrame++;

        // glowing fire aura on Tony's hands and chest while floating / attacking / dying
        if (!exploded && state >= STATE_RISE) {
            if (state == STATE_DEATH || !(fxFrame & 1)) {
                int jL = TONY_JOINT_HAND_L;
                int jR = TONY_JOINT_HAND_R;
                vec3 pL = getJoint(jL).pos;
                vec3 pR = getJoint(jR).pos;
                addPuff(pL, vec3((randf() - 0.5f) * 14.0f, -18.0f - randf() * 14.0f, (randf() - 0.5f) * 14.0f),
                        48.0f, 112.0f, 14 + (rand() & 7), vec3(255.0f, 200.0f, 72.0f), vec3(255.0f, 64.0f, 16.0f));
                addPuff(pR, vec3((randf() - 0.5f) * 14.0f, -18.0f - randf() * 14.0f, (randf() - 0.5f) * 14.0f),
                        48.0f, 112.0f, 14 + (rand() & 7), vec3(255.0f, 200.0f, 72.0f), vec3(255.0f, 64.0f, 16.0f));
            }
            if (state == STATE_DEATH) {
                vec3 chest = getJoint(TONY_JOINT_CHEST).pos;
                addPuff(chest + vec3(randf() * 160.0f - 80.0f, randf() * 200.0f - 100.0f, randf() * 160.0f - 80.0f),
                        vec3((randf() - 0.5f) * 28.0f, -24.0f - randf() * 28.0f, (randf() - 0.5f) * 28.0f),
                        64.0f, 176.0f, 18 + (rand() & 11), vec3(255.0f, 240.0f, 144.0f), vec3(255.0f, 80.0f, 16.0f));
            }
        }

        // step active fireballs & ceiling meteors
        for (int i = 0; i < TONY_MAX_FIREBALLS; i++) {
            Fireball &b = fireballs[i];
            if (!b.kind)
                continue;
            b.prev = b.pos;
            if (b.kind == BALL_METEOR)
                b.vel.y = min(140.0f, b.vel.y + 3.5f);
            b.pos += b.vel;
            if (--b.life <= 0) {
                b.kind = 0;
                continue;
            }

            // fire trail
            addPuff(b.pos + vec3(randf() * 32.0f - 16.0f, randf() * 32.0f - 16.0f, randf() * 32.0f - 16.0f),
                    -b.vel * 0.12f + vec3(0.0f, -8.0f, 0.0f),
                    b.size * 0.7f, b.size * 1.4f, 10 + (rand() & 7),
                    vec3(255.0f, 210.0f, 80.0f), vec3(255.0f, 64.0f, 16.0f));

            int16 rIdx = getRoomIndex();
            TR::Level::FloorInfo info;
            getFloorInfo(rIdx, b.pos, info);

            if (b.kind == BALL_CEILING) {
                if (b.pos.y <= info.ceiling + 96.0f) {
                    spawnBurst(vec3(b.pos.x, info.ceiling + 128.0f, b.pos.z), 12, 40.0f, 144.0f);
                    // rain 3 falling meteors down toward Lara's recorded position
                    for (int m = 0; m < 3; m++) {
                        float ox = m == 0 ? 0.0f : (randf() * 512.0f - 256.0f);
                        float oz = m == 0 ? 0.0f : (randf() * 512.0f - 256.0f);
                        vec3 start(b.aim.x + ox, info.ceiling + 128.0f + float(m) * 96.0f, b.aim.z + oz);
                        vec3 vel((randf() - 0.5f) * 6.0f, 72.0f + float(m) * 14.0f, (randf() - 0.5f) * 6.0f);
                        spawnFireball(BALL_METEOR, start, vel, b.aim, 104.0f);
                    }
                    b.kind = 0;
                }
                continue;
            }

            // tony_fire_ball.c: a ball near Lara (Lara_IsNearItem 200) who isn't on fire yet hits her
            if (lara && lara->health > 0.0f && !lara->burn && lara->nearPoint(b.pos, 200.0f)) {
                explodeFireball(b, lara, true);
                continue;
            }

            if (b.pos.y >= info.floor || b.pos.y <= info.ceiling || !insideRoom(b.pos, rIdx))
                explodeFireball(b, lara, false);
        }

        // step expanding shockwave ring
        if (ring.active) {
            ring.radius += ring.speed / 30.0f;
            if (ring.harmful && !ring.hitLara && lara && lara->health > 0.0f) {
                float dx = lara->pos.x - ring.origin.x;
                float dz = lara->pos.z - ring.origin.z;
                float d  = sqrtf(dx * dx + dz * dz);
                if (fabsf(d - ring.radius) < 200.0f && lara->pos.y > ring.origin.y - 320.0f) {
                    ring.hitLara = true;
                    lara->hit(TONY_RING_DAMAGE, this);
                    igniteLara(lara);
                }
            }
            if (ring.radius >= ring.maxRadius)
                ring.active = false;
        }

        // step fire/explosion puffs
        for (int i = 0; i < TONY_MAX_PUFFS; i++) {
            Puff &q = puffs[i];
            if (q.life <= 0)
                continue;
            q.life--;
            q.prev   = q.pos;
            q.vel.x *= 0.92f;
            q.vel.z *= 0.92f;
            q.vel.y  = q.vel.y * 0.94f - 1.5f;
            q.pos   += q.vel;
        }
    }

    virtual void doCustomCommand(int curFrame, int prevFrame) {
        Character *lara = target ? target : (Character*)game->getLara(pos);

        if (state == STATE_ATTACK_1 && !fired && curFrame >= 28) {
            fired = true;
            vec3 hand = getJoint(TONY_JOINT_HAND_R).pos;
            vec3 aim  = lara ? (lara->pos - vec3(0.0f, 448.0f, 0.0f)) : (pos + getDir() * 2048.0f);
            vec3 dir  = (aim - hand).normal();
            spawnFireball(BALL_DIRECT, hand, dir * 135.0f, aim, 96.0f);
            spawnBurst(hand, 6, 20.0f, 80.0f);
        }

        if (state == STATE_ATTACK_2 && !fired && curFrame >= 40) {
            fired = true;
            vec3 hands = (getJoint(TONY_JOINT_HAND_L).pos + getJoint(TONY_JOINT_HAND_R).pos) * 0.5f;
            vec3 aim   = lara ? lara->pos : (pos + getDir() * 2048.0f);
            spawnFireball(BALL_CEILING, hands, vec3(0.0f, -130.0f, 0.0f), aim, 112.0f);
            spawnBurst(hands, 8, 24.0f, 96.0f);
        }

        if (state == STATE_ATTACK_3 && !fired && curFrame >= 56) {
            // tomb3 tonyboss.cpp:707-711, 752-765: one-time BIGBOOM intro flips the cavern to lava and ends invulnerability
            fired   = true;
            flipped = true;
            if (!level->state.flags.flipped)
                game->flipMap();
            game->shakeCamera(0.8f);
            spawnRing(false, 5632.0f, 3200.0f);
            spawnBurst(getJoint(TONY_JOINT_CHEST).pos, 16, 48.0f, 160.0f);
        }

        if (state == STATE_DEATH && !exploded && curFrame >= 110) {
            exploded    = true;
            visibleMask = 0;
            game->shakeCamera(1.0f);
            spawnBurst(getJoint(TONY_JOINT_CHEST).pos, 36, 72.0f, 224.0f);
            spawnRing(false, 4608.0f, 3400.0f);
            dropCarried();
        }
    }

    virtual int getStateGround() {
        if (!think(true))
            return state;

        switch (state) {
            case STATE_WAIT :
                if (target && target->health > 0.0f && targetDist < TONY_WAKE_DIST)
                    return STATE_RISE;
                break;

            case STATE_RISE :
                break;

            case STATE_FLOAT :
                fired = false;
                if (!flipped)
                    return STATE_ATTACK_3; // tomb3 tonyboss.cpp:659-663: one-time BIGBOOM intro after RISE
                if (!target || target->health <= 0.0f)
                    break;
                attackTimer -= 1.0f / 30.0f;
                if (attackTimer <= 0.0f && fabsf(targetAngle) < PI * 0.35f) {
                    attackTimer = 0.7f + randf() * 0.8f;
                    int r = randControl();
                    if (r < 0x8000)
                        return STATE_ATTACK_2; // ceiling-bounce meteor shower (ROCKZAPP)
                    return STATE_ATTACK_1;     // direct targeted fireball (ZAPP)
                }
                break;

            case STATE_ATTACK_1 :
            case STATE_ATTACK_2 :
            case STATE_ATTACK_3 :
                break;
        }
        return state;
    }

    virtual int getStateDeath() {
        if (state == STATE_DEATH)
            return state;
        return animation.setAnim(ANIM_DEATH);
    }

    virtual void updatePosition() {

        // rotate smoothly in place to face Lara while hovering or attacking
        if (state >= STATE_FLOAT && state <= STATE_ATTACK_3 && target && target->health > 0.0f) {
            vec3 d = target->pos - pos;
            float a = clampAngle(atan2f(d.x, d.z) - angle.y);
            float w = TONY_TURN * Core::deltaTime;
            angle.y += clamp(a, -w, w);
        }

        // step particles, fireballs, and shockwave ring at 30 Hz
        fxTick += Core::deltaTime * 30.0f;
        while (fxTick >= 1.0f) {
            fxTick -= 1.0f;
            stepEffects();
        }

        // dynamic boss fire light
        if (exploded) {
            if (ring.active) {
                float k = 1.0f - clamp(ring.radius / ring.maxRadius, 0.0f, 1.0f);
                light.set(level, entity, getRoomIndex(), ring.origin - vec3(0.0f, 512.0f, 0.0f), FIRE_LIGHT_COLOR * (2.0f * k), TONY_LIGHT_RADIUS * 1.5f);
            } else
                light.off(level, entity);
            if (animation.isEnded && !hasEffects())
                deactivate();
        } else if (state >= STATE_RISE) {
            float pulse = (state == STATE_DEATH ? 1.5f : 0.9f) + randf() * 0.35f;
            light.set(level, entity, getRoomIndex(), getJoint(TONY_JOINT_CHEST).pos, FIRE_LIGHT_COLOR * pulse, TONY_LIGHT_RADIUS);
        }

        animation.overrideMask = 0;
    }

    void addSpritePuff(MeshBuilder *mesh, const TR::SpriteSequence &seq, const vec3 &p, float size, const vec3 &c) {
        float m = max(c.x, max(c.y, c.z));
        int   f = m < 16.0f ? 3 : (m < 64.0f ? 2 : (m < 96.0f ? 1 : 0));
        vec3  v = p - Core::viewPos.xyz();
        if (fabsf(v.x) > 30000.0f || fabsf(v.y) > 30000.0f || fabsf(v.z) > 30000.0f)
            return;
        Color32 color(uint8(clamp(c.x * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.y * 0.5f, 0.0f, 255.0f)), uint8(clamp(c.z * 0.5f, 0.0f, 255.0f)), 255);
        mesh->addDynSpriteSized(seq.sStart + min(f, int(seq.sCount) - 1), short3(int16(v.x), int16(v.y), int16(v.z)), int16(max(1.0f, size)), color);
    }

    void renderEffects(MeshBuilder *mesh) {
        if (spriteSeq < 0)
            return;
        const TR::SpriteSequence &seq = level->spriteSequences[spriteSeq];

        // fire & explosion puffs
        for (int i = 0; i < TONY_MAX_PUFFS; i++) {
            const Puff &q = puffs[i];
            if (q.life <= 0)
                continue;
            float lived = float(q.lifeMax - q.life) + fxTick;
            float k     = clamp(lived / float(q.lifeMax), 0.0f, 1.0f);
            vec3  c     = k < 0.45f ? q.colorA.lerp(q.colorB, k / 0.45f)
                                    : q.colorB.lerp(vec3(0.0f), (k - 0.45f) / 0.55f);
            float s     = lerp(q.sizeStart, q.sizeEnd, k) * (k < 0.8f ? 1.0f : max(0.1f, (1.0f - k) / 0.2f));
            addSpritePuff(mesh, seq, q.prev.lerp(q.pos, fxTick), s, c);
        }

        // fireball cores & glows
        for (int i = 0; i < TONY_MAX_FIREBALLS; i++) {
            const Fireball &b = fireballs[i];
            if (!b.kind)
                continue;
            vec3 p = b.prev.lerp(b.pos, fxTick);
            addSpritePuff(mesh, seq, p, b.size * 1.6f, vec3(255.0f, 96.0f, 16.0f));
            addSpritePuff(mesh, seq, p, b.size,        vec3(255.0f, 240.0f, 160.0f));
        }

        // expanding fiery shockwave ring
        if (ring.active) {
            float k = clamp(1.0f - ring.radius / ring.maxRadius, 0.0f, 1.0f);
            vec3  c = vec3(255.0f, 176.0f, 64.0f) * (0.35f + 0.65f * k);
            float s = (128.0f + 96.0f * k);
            for (int i = 0; i < TONY_RING_SEGMENTS; i++) {
                float a = float(i) * (PI * 2.0f / float(TONY_RING_SEGMENTS)) + ring.radius * 0.0005f;
                vec3  p = ring.origin + vec3(sinf(a) * ring.radius, -sinf(a * 3.0f + ring.radius * 0.01f) * 32.0f, cosf(a) * ring.radius);
                addSpritePuff(mesh, seq, p, s, c);
            }
        }
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (type == Shader::SPRITE) {
            renderEffects(mesh);
            return;
        }
        if (visibleMask)
            Enemy::render(frustum, mesh, type, caustics);
    }
};

// TR3 South Pacific Tribesmen (Coastal Village / Temple of Puna): axe warrior (ENEMY_TRIBESMAN_AXE) and
// blowpipe dart warrior (ENEMY_TRIBESMAN_DART). Both share the 15-mesh tribal skeleton, TR3 AI markers
// (AI_GUARD / AI_PATROL_1..2 / AI_AMBUSH / AI_FOLLOW), 28 HP, and two death animations (as in original
// TribeAxeControl / TribeNoAxeControl).
#define TRIBE_HP                28.0f
#define TRIBE_RADIUS            102
#define TRIBE_WALK_TURN         (DEG2RAD * 5.0f * 30.0f)
#define TRIBE_RUN_TURN          (DEG2RAD * 6.0f * 30.0f)
#define TRIBE_AXE_DAMAGE        60.0f
#define TRIBE_AXE_HEAVY_DAMAGE  80.0f
#define TRIBE_DART_MELEE_DAMAGE 100.0f
#define TRIBE_AXE_RANGE         768.0f
#define TRIBE_RUN_ATTACK_RANGE  1024.0f
#define TRIBE_GUARD_RANGE       1536.0f
#define TRIBE_DART_MIN_RANGE    896.0f
#define TRIBE_DART_MAX_RANGE    8192.0f
#define TRIBE_DART_FIRE_FRAME   15
#define TRIBE_TOUCH_MASK        0x3F00  // arms + hands (joints 8..13)
#define TRIBE_JOINT_HAND_R      13
#define TRIBE_JOINT_HEAD        14
#define TRIBE_MARKER_REACH      512.0f

struct TribesmanBase : Enemy {

    enum {
        ANIM_DEATH_1 = 20,
        ANIM_DEATH_2 = 21,
    };

    enum {
        STATE_WAIT1   = 1,
        STATE_WALK    = 2,
        STATE_RUN     = 3,
        STATE_ATTACK1 = 4, // Axe: short recover; Dart: blowpipe shoot (a[11], fires at frame 16)
        STATE_ATTACK2 = 5, // Axe: crouched strike from WAIT2
        STATE_ATTACK4 = 6, // Axe/Dart: lunge strike from AIM4
        STATE_ATTACK3 = 7, // Axe: standing heavy chop from WAIT1
        STATE_AIM4    = 8, // Axe/Dart: windup from WAIT2 -> ATTACK4
        STATE_DEATH   = 9,
        STATE_ATTACK5 = 10, // Axe: running slash
        STATE_WAIT2   = 11, // Crouched combat guard stance
        STATE_ATTACK6 = 12, // Axe/Dart: running lunge strike
    };

    enum {
        BIT_GUARD  = 1,
        BIT_AMBUSH = 2,
        BIT_PATROL = 4,
        BIT_MODIFY = 8,
        BIT_FOLLOW = 16,
    };

    int    aiBits;
    uint16 aiTag;
    bool   patrol2;
    bool   alerted;
    int    goal;
    vec3   goalP;
    int    goalB;
    float  maxTurn;

    TribesmanBase(IGame *game, int entity) : Enemy(game, entity, TRIBE_HP, TRIBE_RADIUS, 0.0f, 1.0f),
        aiBits(0), aiTag(0), patrol2(false), alerted(false), goal(-1), goalB(TR::NO_BOX), maxTurn(0.0f) {
        ai         = AI_FIXED;
        stepHeight =  512;
        dropHeight = -512;
        jointChest = 7;
        jointHead  = TRIBE_JOINT_HEAD;

        const TR::Entity &me = getEntity();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            int bit = markerBit(e.type);
            if (!bit || (aiBits & bit) || e.room != me.room || e.x != me.x || e.z != me.z)
                continue;
            aiBits |= bit;
            aiTag   = e.rotation.value;
        }
        // Tribesmen without a guard or patrol marker are immediately hostile once triggered (as in TribeAxeControl)
        alerted = !(aiBits & (BIT_GUARD | BIT_PATROL));
    }

    bool checkAlert(float sightRange, float closeRange) {
        if (alerted)
            return true;
        target = chooseTarget();
        if (!target || target->health <= 0.0f)
            return false;
        vec3  lv   = target->pos - pos;
        float dist = sqrtf(lv.x * lv.x + lv.z * lv.z);
        bool  view = lv.dot(getDir()) > 0.0f;
        if (wound || (dist < sightRange && view && !walledFrom(target)) || (dist < closeRange && !walledFrom(target))) {
            alerted = true;
            aiBits &= ~(BIT_GUARD | BIT_PATROL | BIT_AMBUSH);
            goal    = -1;
            return true;
        }
        return false;
    }

    static int markerBit(TR::Entity::Type type) {
        switch (type) {
            case TR::Entity::AI_GUARD    : return BIT_GUARD;
            case TR::Entity::AI_AMBUSH   : return BIT_AMBUSH;
            case TR::Entity::AI_PATROL_1 : return BIT_PATROL;
            case TR::Entity::AI_MODIFY   : return BIT_MODIFY;
            case TR::Entity::AI_FOLLOW   : return BIT_FOLLOW;
            default : return 0;
        }
    }

    bool findMarker(TR::Entity::Type type, bool tagged) {
        uint16 *zones = getZones();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.type != type)
                continue;
            if (tagged && e.rotation.value != aiTag)
                continue;
            vec3 p(float(e.x), float(e.y), float(e.z));
            if (fabsf(p.x - pos.x) < TRIBE_MARKER_REACH && fabsf(p.z - pos.z) < TRIBE_MARKER_REACH)
                continue;
            int dx, dz;
            int b = level->getSector(e.room, e.x, e.z, dx, dz).boxIndex;
            if (b == TR::NO_BOX || zones[b] != zone)
                continue;
            goal  = i;
            goalP = p;
            goalB = b;
            return true;
        }
        return false;
    }

    virtual void onAlert(bool hurtByLaraFlag = false) {
        alerted = true;
        aiBits &= ~(BIT_GUARD | BIT_PATROL);
        goal = -1;
    }

    void updatePatrolGoal() {
        if (alerted || !(aiBits & (BIT_PATROL | BIT_AMBUSH)))
            return;
        if (goal >= 0 && fabsf(goalP.x - pos.x) < TRIBE_MARKER_REACH && fabsf(goalP.z - pos.z) < TRIBE_MARKER_REACH) {
            game->checkTrigger(this, true); // tomb3 box.cpp:1625-1663
            goal = -1;
            if (aiBits & BIT_PATROL)
                patrol2 = !patrol2;
            else
                aiBits &= ~BIT_AMBUSH;
        }
        if (goal < 0) {
            if (aiBits & BIT_PATROL)
                findMarker(patrol2 ? TR::Entity::AI_PATROL_2 : TR::Entity::AI_PATROL_1, true);
            else if (aiBits & BIT_AMBUSH)
                findMarker(TR::Entity::AI_AMBUSH, false);
        }
    }

    virtual vec3 goalPos() {
        return (!alerted && goal >= 0) ? goalP : target->pos;
    }

    virtual int goalBox() {
        return (!alerted && goal >= 0 && goalB != TR::NO_BOX) ? goalB : target->box;
    }

    void meleeStrike(float damage, float reach = TRIBE_AXE_RANGE) {
        if (flags.unused || !target || target->health <= 0.0f)
            return;
        if ((touching() & TRIBE_TOUCH_MASK) || (targetDist < reach && targetInView && !walledFrom(target))) {
            bite(TRIBE_JOINT_HAND_R, vec3(0.0f, 96.0f, 0.0f), damage);
            flags.unused = 1;
        }
    }

    virtual int getStateDeath() {
        if (state == STATE_DEATH)
            return state;
        return animation.setAnim((randControl() & 1) ? ANIM_DEATH_1 : ANIM_DEATH_2);
    }

    virtual void updatePosition() {
        if (state == STATE_DEATH) {
            animation.overrideMask = 0;
            return;
        }

        if (maxTurn > 0.0f) {
            if (state == STATE_WAIT1 || state == STATE_WAIT2 || state == STATE_ATTACK1 || state == STATE_ATTACK2 ||
                state == STATE_ATTACK3 || state == STATE_ATTACK4 || state == STATE_AIM4) {
                if (target && alerted) {
                    vec3  d    = target->pos - pos;
                    float a    = clampAngle(atan2f(d.x, d.z) - angle.y);
                    float step = maxTurn * Core::deltaTime;
                    angle.y    = clampAngle(angle.y + clamp(a, -step, step));
                }
            } else {
                turn(state == STATE_WALK, maxTurn);
            }
        }

        Enemy::updatePosition();
        setOverrides(true, jointChest, jointHead);
        lookAt(alerted ? target : NULL);
    }
};

struct TribesmanAxe : TribesmanBase {

    TribesmanAxe(IGame *game, int entity) : TribesmanBase(game, entity) {}

    virtual int getStateGround() {
        checkAlert(4096.0f, 1024.0f);
        updatePatrolGoal();

        if (!think(false))
            return state;

        bool alive = target && target->health > 0.0f;
        maxTurn = 0.0f;
        int goalState = state;

        switch (state) {
            case STATE_WAIT1 :
                flags.unused = 0;
                maxTurn = TRIBE_WALK_TURN;
                if (!alerted) {
                    if (goal >= 0)
                        goalState = STATE_WALK;
                    break;
                }
                if (!alive) {
                    goalState = STATE_WAIT1;
                } else if (targetCanAttack && targetDist < TRIBE_AXE_RANGE) {
                    goalState = STATE_ATTACK3;
                } else if (targetDist < TRIBE_GUARD_RANGE && targetInView) {
                    goalState = STATE_WAIT2;
                } else {
                    goalState = STATE_RUN;
                }
                break;

            case STATE_WAIT2 :
                flags.unused = 0;
                maxTurn = TRIBE_WALK_TURN;
                if (!alive || !alerted) {
                    goalState = STATE_WAIT1;
                } else if (targetCanAttack && targetDist < TRIBE_AXE_RANGE) {
                    goalState = (randControl() < 0x8000) ? STATE_ATTACK2 : STATE_AIM4;
                } else if (targetDist > TRIBE_GUARD_RANGE || !targetInView) {
                    goalState = STATE_RUN;
                } else if (targetDist > TRIBE_AXE_RANGE) {
                    goalState = STATE_WALK;
                }
                break;

            case STATE_WALK :
                flags.unused = 0;
                maxTurn = TRIBE_WALK_TURN;
                if (!alerted) {
                    if (goal < 0)
                        goalState = STATE_WAIT1;
                } else if (!alive) {
                    goalState = STATE_WAIT1;
                } else if (targetDist < TRIBE_AXE_RANGE && targetInView) {
                    goalState = STATE_WAIT2;
                } else if (targetDist > TRIBE_GUARD_RANGE) {
                    goalState = STATE_RUN;
                }
                break;

            case STATE_RUN :
                flags.unused = 0;
                maxTurn = TRIBE_RUN_TURN;
                if (!alive || !alerted) {
                    goalState = STATE_WAIT1;
                } else if (targetCanAttack && targetDist < TRIBE_RUN_ATTACK_RANGE) {
                    goalState = (randControl() < 0x8000) ? STATE_ATTACK5 : STATE_ATTACK6;
                } else if (targetDist < TRIBE_GUARD_RANGE && !targetCanAttack) {
                    goalState = STATE_WAIT2;
                }
                break;

            case STATE_AIM4 :
                flags.unused = 0;
                maxTurn = TRIBE_WALK_TURN;
                if (alive && targetCanAttack && targetDist < TRIBE_AXE_RANGE)
                    goalState = STATE_ATTACK4;
                break;

            case STATE_ATTACK2 :
            case STATE_ATTACK4 :
            case STATE_ATTACK5 :
                maxTurn = TRIBE_WALK_TURN;
                meleeStrike(TRIBE_AXE_DAMAGE, TRIBE_AXE_RANGE);
                break;

            case STATE_ATTACK3 :
            case STATE_ATTACK6 :
                maxTurn = TRIBE_WALK_TURN;
                meleeStrike(TRIBE_AXE_HEAVY_DAMAGE, TRIBE_RUN_ATTACK_RANGE);
                break;
        }
        return goalState;
    }
};

struct TribesmanDart : TribesmanBase {

    TribesmanDart(IGame *game, int entity) : TribesmanBase(game, entity) {}

    void fireDart() {
        if (flags.unused || !target || target->health <= 0.0f)
            return;
        flags.unused = 1;

        vec3 muzzle = getJoint(TRIBE_JOINT_HAND_R).pos;
        vec3 aim    = target->pos - vec3(0.0f, 512.0f, 0.0f) - muzzle;
        float horiz = sqrtf(aim.x * aim.x + aim.z * aim.z);
        float yaw   = atan2f(aim.x, aim.z);
        float pitch = (horiz > EPS) ? atan2f(-aim.y, horiz) : 0.0f;

        Controller *dart = game->addEntity(TR::Entity::DART, getRoomIndex(), muzzle, yaw);
        if (dart)
            dart->angle.x = pitch;
        game->addEntity(TR::Entity::SMOKE, getRoomIndex(), muzzle, yaw);
    }

    virtual int getStateGround() {
        checkAlert(TRIBE_DART_MAX_RANGE, 1536.0f);
        updatePatrolGoal();

        if (!think(false))
            return state;

        bool alive = target && target->health > 0.0f;
        bool clear = alive && !walledFrom(target);
        maxTurn = 0.0f;
        int goalState = state;

        switch (state) {
            case STATE_WAIT1 :
                flags.unused = 0;
                maxTurn = TRIBE_WALK_TURN;
                if (!alerted) {
                    if (goal >= 0)
                        goalState = STATE_WALK;
                    break;
                }
                if (!alive) {
                    goalState = STATE_WAIT1;
                } else if (clear && targetDist < TRIBE_AXE_RANGE) {
                    goalState = STATE_WAIT2;
                } else if (clear && targetDist < TRIBE_DART_MAX_RANGE && targetInView) {
                    goalState = STATE_ATTACK1; // blowpipe dart shot
                } else if (targetDist > TRIBE_DART_MIN_RANGE) {
                    goalState = (targetDist > TRIBE_GUARD_RANGE) ? STATE_RUN : STATE_WALK;
                }
                break;

            case STATE_WAIT2 :
                flags.unused = 0;
                maxTurn = TRIBE_WALK_TURN;
                if (!alive || !alerted) {
                    goalState = STATE_WAIT1;
                } else if (targetCanAttack && targetDist < TRIBE_AXE_RANGE) {
                    goalState = STATE_ATTACK4;
                } else if (clear && targetDist >= TRIBE_AXE_RANGE && targetDist < TRIBE_DART_MAX_RANGE) {
                    goalState = STATE_WAIT1;
                } else {
                    goalState = STATE_RUN;
                }
                break;

            case STATE_WALK :
                flags.unused = 0;
                maxTurn = TRIBE_WALK_TURN;
                if (!alerted) {
                    if (goal < 0)
                        goalState = STATE_WAIT1;
                } else if (!alive || (clear && targetDist < TRIBE_DART_MAX_RANGE && targetInView)) {
                    goalState = STATE_WAIT1;
                } else if (targetDist > TRIBE_GUARD_RANGE) {
                    goalState = STATE_RUN;
                }
                break;

            case STATE_RUN :
                flags.unused = 0;
                maxTurn = TRIBE_RUN_TURN;
                if (!alive || !alerted) {
                    goalState = STATE_WAIT1;
                } else if (targetCanAttack && targetDist < TRIBE_AXE_RANGE) {
                    goalState = STATE_ATTACK6;
                } else if (clear && targetDist < TRIBE_DART_MAX_RANGE * 0.75f && targetInView) {
                    goalState = STATE_WAIT1;
                }
                break;

            case STATE_ATTACK1 : // blowpipe shoot (a[11], fires poison dart at frame 16)
                maxTurn = TRIBE_WALK_TURN;
                if (animation.frameIndex >= TRIBE_DART_FIRE_FRAME)
                    fireDart();
                break;

            case STATE_AIM4 :
                flags.unused = 0;
                maxTurn = TRIBE_WALK_TURN;
                if (alive && targetCanAttack && targetDist < TRIBE_AXE_RANGE)
                    goalState = STATE_ATTACK4;
                break;

            case STATE_ATTACK4 :
            case STATE_ATTACK6 :
                maxTurn = TRIBE_WALK_TURN;
                meleeStrike(TRIBE_DART_MELEE_DAMAGE, TRIBE_AXE_RANGE);
                break;
        }
        return goalState;
    }
};

// TR3 aquatic Alligator / Crocodile (Coastal Village, Madubu Gorge, Lud's Gate): swims in 3D water using the
// Fish base class, snaps at Lara within jaw range for 120 damage, and floats to the surface on death (as in
// original CrocControl).
#define ALLIGATOR_HP            42.0f
#define ALLIGATOR_RADIUS        341
#define ALLIGATOR_DEPTH         256.0f
#define ALLIGATOR_DAMAGE        100.0f
#define ALLIGATOR_TURN          (DEG2RAD * 3.0f * 30.0f)
#define ALLIGATOR_JOINT_HEAD    8
#define ALLIGATOR_JOINT_JAW     9

struct Alligator : Fish {

    enum {
        ANIM_DEATH = 4,
    };

    enum {
        STATE_SWIM   = 1,
        STATE_ATTACK = 2,
        STATE_DEATH  = 3,
    };

    Alligator(IGame *game, int entity) : Fish(game, entity, ALLIGATOR_HP, ALLIGATOR_RADIUS, ALLIGATOR_DEPTH) {
        jointHead  = ALLIGATOR_JOINT_HEAD;
        stateDeath = STATE_DEATH;
        animDeath  = ANIM_DEATH;
        ai         = AI_FIXED;
    }

    virtual int getStateUnderwater() {
        if (!think(false))
            return state;

        // it bites only what it touches, Lara on a vehicle has no collisions (CrocControl)
        bool canBite = targetCanAttack && !target->inVehicle() && touching() != 0;

        switch (state) {
            case STATE_SWIM :
                flags.unused = 0;
                if (canBite)
                    return STATE_ATTACK;
                break;

            case STATE_ATTACK :
                if (animation.frameIndex == 0)
                    flags.unused = 0; // one bite a snap
                if (!canBite)
                    return STATE_SWIM;
                if (!flags.unused) {
                    target->hit(ALLIGATOR_DAMAGE, this);
                    game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), getJoint(ALLIGATOR_JOINT_JAW) * vec3(0.0f, 0.0f, 150.0f));
                    flags.unused = 1;
                }
                break;
        }
        return state;
    }

    virtual void updatePosition() {
        swim(ALLIGATOR_TURN);
    }
};

// TR3 Coastal Village Killer Whale (Orca): non-hostile underwater creature (DONT_TARGET in original OrcaControl).
#define ORCA_RADIUS         341
#define ORCA_DEPTH          204.0f
// the turns of the TR3 creatures are a frame of the original (maximum_turn), turn() takes them a second
#define ORCA_TURN           (2.0f * DEG2RAD * 30.0f)
#define ORCA_BUTT_RANGE     768.0f
#define ORCA_FAR_RANGE      1536.0f
#define ORCA_ROLL_ANGLE     (112.5f * DEG2RAD)

struct Orca : Fish {

    enum {
        STATE_SLOW      = 0,
        STATE_FAST      = 1,
        STATE_JUMP      = 2,
        STATE_SPLASH    = 3,
        STATE_SLOW_BUTT = 4,
        STATE_FAST_BUTT = 5,
        STATE_BREACH    = 6,
        STATE_ROLL180   = 7,
    };

    float maxTurn;
    bool  rolled;
    float rippleTimer;

    Orca(IGame *game, int entity) : Fish(game, entity, 1000.0f, ORCA_RADIUS, ORCA_DEPTH), maxTurn(ORCA_TURN), rolled(false), rippleTimer(0.0f) {
        jointHead  = -1;
        stateDeath = STATE_SLOW;
        animDeath  = 0;
        ai         = AI_FIXED;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        // DONT_TARGET in original OrcaControl: immune to damage
    }

    virtual int getStateUnderwater() {
        if (!think(false))
            return state;

        bool bored = !target || (target->stand != STAND_UNDERWATER);

        switch (state) {
            case STATE_SLOW :
                flags.unused = 0;
                maxTurn      = ORCA_TURN;
                rolled       = false;
                if (bored)
                    return (randControl() & 0xFF) ? STATE_SLOW : STATE_JUMP;
                if (targetInView && targetDist < ORCA_BUTT_RANGE)
                    return STATE_SLOW_BUTT;
                if (targetDist > ORCA_FAR_RANGE) {
                    if (fabsf(targetAngle) >= ORCA_ROLL_ANGLE)
                        return STATE_ROLL180;
                    return (randControl() & 0x3F) ? STATE_FAST : STATE_BREACH;
                }
                break;

            case STATE_FAST :
                flags.unused = 0;
                maxTurn      = ORCA_TURN;
                rolled       = false;
                if (bored)
                    return (randControl() & 0xFF) ? STATE_SLOW : STATE_JUMP;
                if (targetInView && targetDist < ORCA_FAR_RANGE)
                    return STATE_SLOW;
                if (targetDist > ORCA_FAR_RANGE && !(randControl() & 0x7F))
                    return STATE_JUMP;
                if (targetDist > ORCA_FAR_RANGE && !targetInView)
                    return STATE_SLOW;
                break;

            case STATE_ROLL180 :
                maxTurn = 0.0f;
                if (!rolled && animation.frameIndex >= 59) {
                    angle.x = -angle.x;
                    angle.y += PI;
                    rolled = true;
                }
                break;

            default :
                rolled = false;
                break;
        }
        return state;
    }

    virtual void updatePosition() {
        swim(maxTurn);

        rippleTimer -= Core::deltaTime;
        if (rippleTimer <= 0.0f) {
            rippleTimer = 4.0f / 30.0f;
            if (getModel() && getModel()->mCount > 5) {
                vec3 p = getJoint(5) * vec3(-32.0f, 16.0f, -300.0f);
                float surf = getSurface();
                if (surf > -30000.0f && p.y < surf + 64.0f)
                    game->waterDrop(vec3(p.x, surf, p.z), 96.0f, 0.25f);
            }
        }
    }
};

// TR3 Crash Site Compsognathus (Compy): initially timid pack dinosaur (InitialiseCompy / CompyControl).
// Flees when Lara moves fast, rolls, or shoots them until pack aggression flips on, or gathers around a dead raptor (ANIMATING_6).
#define COMPY_HP                10
#define COMPY_RADIUS            102
#define COMPY_DAMAGE            90.0f
#define COMPY_TOUCH_MASK        0x0004
#define COMPY_JOINT_HEAD        2
#define COMPY_TURN_STOP         (3.0f * DEG2RAD * 30.0f)
#define COMPY_TURN_RUN          (10.0f * DEG2RAD * 30.0f)

struct Compy : Enemy {

    enum {
        ANIM_DEATH = 6,
    };

    enum {
        STATE_STOP   = 0,
        STATE_RUN    = 1,
        STATE_JUMP   = 2,
        STATE_ATTACK = 3,
        STATE_DEATH  = 4,
    };

    float maxTurn;
    float lifeTimer;
    float scareDelay;
    int   deadRaptorIdx;

    static float &scaredTimer() { static float t = 0.0f; return t; }
    static bool  &attackLara()  { static bool  a = false; return a; }

    Compy(IGame *game, int entity) : Enemy(game, entity, COMPY_HP, COMPY_RADIUS, 50.0f, 1.0f),
        maxTurn(COMPY_TURN_STOP), lifeTimer(0.0f), scareDelay(0.0f), deadRaptorIdx(-1) {
        ai         = AI_FIXED;
        jointChest = 1;
        jointHead  = COMPY_JOINT_HEAD;
        attackLara()  = false;
        scaredTimer() = 0.0f;
    }

    int findDeadRaptor() {
        if (deadRaptorIdx >= 0)
            return deadRaptorIdx;
        int myRoom = getRoomIndex();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.type == TR::Entity::ANIMATING_6 && e.room == myRoom) {
                deadRaptorIdx = i;
                return i;
            }
        }
        return -1;
    }

    // the death animation of the model is of state 0, not of the death state (the original sets the state of the death
    // on it): whether it dies goes by the animation, else each frame started the death animation again and the
    // compsognathus stood still on its first frame
    virtual int getStateDeath() {
        if (animation.index == ANIM_DEATH)
            return state;
        return animation.setAnim(ANIM_DEATH);
    }

    virtual int getStateGround() {
        if (!think(false))
            return state;

        lifeTimer += Core::deltaTime;
        int deadIdx = findDeadRaptor();

        bool laraMoving = target && (target->velocity.length() > 15.0f * 30.0f || target->state == 19); // AS_ROLL
        if (scaredTimer() <= 0.0f && !attackLara() && ((targetInView && laraMoving) || wound)) {
            scareDelay    = ((entity & 7) * 4) / 30.0f;
            scaredTimer() = 280.0f / 30.0f;
        } else if (scaredTimer() > 0.0f) {
            if (scareDelay > 0.0f) {
                scareDelay -= Core::deltaTime;
            } else {
                scaredTimer() = max(0.0f, scaredTimer() - Core::deltaTime);
            }
            if (randControl() < 0x1F && lifeTimer > 6.0f)
                attackLara() = true;
        }

        if (wound && lifeTimer > 200.0f / 30.0f && randControl() < 0xC1C)
            attackLara() = true;

        bool scared = (scaredTimer() > 0.0f && scareDelay <= 0.0f);
        bool aggro  = attackLara();

        // When bored and a dead raptor (ANIMATING_6) is in the room, gather around it
        float effDist = targetDist;
        bool  effView = targetInView;
        if (!aggro && !scared && deadIdx >= 0 && (!target || targetDist > 2048.0f)) {
            const TR::Entity &dr = level->entities[deadIdx];
            vec3 d = vec3(float(dr.x), float(dr.y), float(dr.z)) - pos;
            effDist = sqrtf(d.x * d.x + d.z * d.z);
            effView = d.dot(getDir()) > 0.0f;
            waypoint = vec3(float(dr.x), float(dr.y), float(dr.z));
        } else if (scared && target) {
            vec3 away = pos - target->pos;
            away.y = 0.0f;
            if (away.length2() > 1.0f)
                away = away.normal();
            waypoint = pos + away * 1024.0f;
        }

        float stopRange = aggro ? 768.0f : 1024.0f;

        switch (state) {
            case STATE_STOP :
                flags.unused = 0;
                maxTurn      = COMPY_TURN_STOP;
                if (scared)
                    return (randControl() < 0x1000) ? STATE_JUMP : STATE_RUN;
                if (aggro && target && target->health > 0.0f) {
                    if (effDist < 682.0f)
                        return (randControl() < 0x4000) ? STATE_ATTACK : STATE_JUMP;
                    if (effDist > stopRange)
                        return STATE_RUN;
                } else if (deadIdx >= 0) {
                    if (effView && effDist < 590.0f)
                        return (randControl() < 0x4000) ? STATE_ATTACK : STATE_JUMP;
                    if (effDist > 590.0f)
                        return STATE_RUN;
                } else if (effDist > stopRange) {
                    return STATE_RUN;
                }
                break;

            case STATE_RUN :
                flags.unused = 0;
                maxTurn      = COMPY_TURN_RUN;
                if (!scared && fabsf(targetAngle) < 67.5f * DEG2RAD && effDist < stopRange)
                    return STATE_STOP;
                break;

            case STATE_JUMP   :
            case STATE_ATTACK :
                maxTurn = COMPY_TURN_RUN;
                if (!flags.unused) {
                    if (aggro && target && (touching() & COMPY_TOUCH_MASK)) {
                        flags.unused = 1;
                        target->hit(COMPY_DAMAGE, this);
                        game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), getJoint(COMPY_JOINT_HEAD) * vec3(0.0f));
                    } else if (deadIdx >= 0 && effView && effDist < 341.0f) {
                        flags.unused = 1;
                        game->addEntity(TR::Entity::BLOOD, getRoomIndex(), getJoint(COMPY_JOINT_HEAD) * vec3(0.0f));
                    }
                }
                break;
        }
        return state;
    }

    virtual void updatePosition() {
        if (maxTurn > 0.0f)
            turn(false, maxTurn);
        Enemy::updatePosition();
    }
};

// TR3 Crash Site Velociraptor (RaptorControl): fights both Lara and other creatures (soldiers/raptors),
// uses random death animations 9/10, bite mask 0xFF7C00, 100 dmg to Lara / 25 dmg to creatures.
#define RAPTOR3_HP              90
#define RAPTOR3_RADIUS          341
#define RAPTOR3_BITE_DAMAGE     100.0f
#define RAPTOR3_CREATURE_DMG    25.0f
#define RAPTOR3_TOUCH_MASK      0xFF7C00
#define RAPTOR3_JOINT_JAW       22
#define RAPTOR3_BITE_RANGE      600.0f
#define RAPTOR3_LUNGE_RANGE     1536.0f
#define RAPTOR3_TURN_WALK       (2.0f * DEG2RAD * 30.0f)
#define RAPTOR3_TURN_RUN        (4.0f * DEG2RAD * 30.0f)

struct RaptorTR3 : Enemy {

    enum {
        ANIM_DEATH_1 = 9,
        ANIM_DEATH_2 = 10,
    };

    enum {
        STATE_STOP    = 1,
        STATE_WALK    = 2,
        STATE_RUN     = 3,
        STATE_ATTACK1 = 4,
        STATE_DEATH   = 5,
        STATE_WARNING = 6,
        STATE_ATTACK2 = 7,
        STATE_ATTACK3 = 8,
    };

    float maxTurn;
    bool  roarAfterKill;

    RaptorTR3(IGame *game, int entity) : Enemy(game, entity, RAPTOR3_HP, RAPTOR3_RADIUS, 600.0f, 1.0f),
        maxTurn(0.0f), roarAfterKill(false) {
        ai         = AI_FIXED;
        jointChest = 20;
        jointHead  = 21;
        detours    = true;
    }

    virtual Character* chooseTarget() {
        Character *lara = Enemy::chooseTarget();
        Character *best = lara;
        float bestDist2 = lara ? (lara->pos - pos).length2() : 1e18f;

        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (i == entity || !e.controller || !e.isEnemy())
                continue;
            if (e.type == TR::Entity::ENEMY_RAPTOR || e.type == TR::Entity::ENEMY_COMPSOGNATHUS)
                continue;
            Character *c = (Character*)e.controller;
            if (c->health <= 0.0f || c->flags.state != TR::Entity::asActive)
                continue;
            float d2 = (c->pos - pos).length2();
            if (d2 < bestDist2) {
                bestDist2 = d2;
                best      = c;
            }
        }
        return best;
    }

    virtual int getStateDeath() {
    // the death animations of the model are of state 0, not of the death state (the original sets the state of the
    // death on them): whether it dies goes by the animation, else each frame started a death animation again and the
    // raptor never fell
        if (animation.index == ANIM_DEATH_1 || animation.index == ANIM_DEATH_2)
            return state;
        return animation.setAnim(randControl() > 0x4000 ? ANIM_DEATH_1 : ANIM_DEATH_2);
    }

    virtual int getStateGround() {
        if (!think(false))
            return state;

        bool alive = target && target->health > 0.0f;
        bool isLaraTarget = alive && (target->getEntity().type == TR::Entity::LARA);

        switch (state) {
            case STATE_STOP :
                flags.unused = 0;
                maxTurn      = 0.0f;
                if (roarAfterKill) {
                    roarAfterKill = false;
                    return STATE_WARNING;
                }
                if (alive) {
                    if ((isLaraTarget && (touching() & RAPTOR3_TOUCH_MASK)) || (targetInView && targetDist < RAPTOR3_BITE_RANGE))
                        return STATE_ATTACK3;
                    if (targetInView && targetDist < RAPTOR3_LUNGE_RANGE)
                        return STATE_ATTACK1;
                    return STATE_RUN;
                }
                return STATE_WALK;

            case STATE_WALK :
                flags.unused = 0;
                maxTurn      = RAPTOR3_TURN_WALK;
                if (alive)
                    return STATE_STOP;
                if (targetInView && randControl() < 128)
                    return STATE_WARNING;
                break;

            case STATE_RUN :
                flags.unused = 0;
                maxTurn      = RAPTOR3_TURN_RUN;
                if (!alive)
                    return STATE_STOP;
                if ((isLaraTarget && (touching() & RAPTOR3_TOUCH_MASK)) || roarAfterKill)
                    return STATE_STOP;
                if (targetInView && targetDist < RAPTOR3_LUNGE_RANGE)
                    return (randControl() < 0x2000) ? STATE_STOP : STATE_ATTACK2;
                if (targetInView && randControl() < 128)
                    return STATE_STOP;
                break;

            case STATE_ATTACK1 :
            case STATE_ATTACK3 :
            case STATE_ATTACK2 :
                maxTurn = RAPTOR3_TURN_WALK;
                if (!flags.unused && alive) {
                    if (isLaraTarget) {
                        if (touching() & RAPTOR3_TOUCH_MASK) {
                            flags.unused = 1;
                            target->hit(RAPTOR3_BITE_DAMAGE, this);
                            game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), getJoint(RAPTOR3_JOINT_JAW) * vec3(0.0f, 66.0f, 318.0f));
                            if (target->health <= 0.0f)
                                roarAfterKill = true;
                        }
                    } else if (fabsf(target->pos.x - pos.x) < 512.0f && fabsf(target->pos.y - pos.y) < 512.0f && fabsf(target->pos.z - pos.z) < 512.0f) {
                        flags.unused = 1;
                        target->hit(RAPTOR3_CREATURE_DMG, this);
                        game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), getJoint(RAPTOR3_JOINT_JAW) * vec3(0.0f, 66.0f, 318.0f));
                        if (target->health <= 0.0f)
                            roarAfterKill = true;
                    }
                }
                break;

            case STATE_WARNING :
                maxTurn = 0.0f;
                return STATE_STOP;
        }
        return state;
    }

    virtual void updatePosition() {
        if (maxTurn > 0.0f)
            turn(false, maxTurn);
        Enemy::updatePosition();
    }
};

// TR3 Crash Site T-Rex (DinoControl): 800 HP, attracted to active flares and raptors,
// loses track of Lara if she stands still/crouches without a flare for 4s (sniffs/roars), instant-kill bite on jaw mask 0x3000.
#define TREX3_HP                800
#define TREX3_RADIUS            512
#define TREX3_PIVOT             1800.0f
#define TREX3_TOUCH_MASK        0x3000
#define TREX3_JOINT_JAW         13
#define TREX3_BITE_RANGE        1500.0f
#define TREX3_TURN_WALK         (2.0f * DEG2RAD * 30.0f)
#define TREX3_TURN_RUN          (4.0f * DEG2RAD * 30.0f)

struct TRexTR3 : Enemy {

    enum {
        STATE_STOP          = 1,
        STATE_WALK          = 2,
        STATE_RUN           = 3,
        STATE_DEATH         = 5,
        STATE_ROAR          = 6,
        STATE_ATTACK2       = 7,
        STATE_KILL          = 8,
        STATE_LONGROARSTART = 9,
        STATE_LONGROARMID   = 10,
        STATE_LONGROAREND   = 11,
        STATE_SNIFFSTART    = 12,
        STATE_SNIFFMID      = 13,
        STATE_SNIFFEND      = 14,
    };

    float maxTurn;
    float detectTimer; // counts down from 4s when Lara stands still / ducks without a flare
    int   sniffCount;
    int   sniffNext;   // what the sniffing goes on to, chosen on the first frame of its loop and kept for the loop
    bool  hurtByLara;
    float contactTick;

    TRexTR3(IGame *game, int entity) : Enemy(game, entity, TREX3_HP, TREX3_RADIUS, TREX3_PIVOT, 1.0f),
        maxTurn(0.0f), detectTimer(4.0f), sniffCount(3), sniffNext(STATE_SNIFFEND), hurtByLara(false), contactTick(0.0f) {
        ai         = AI_FIXED;
        jointChest = 11;
        jointHead  = 12;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (enemy && enemy->getEntity().type == TR::Entity::LARA)
            hurtByLara = true;
        Enemy::hit(damage, enemy, hitType);
    }

    virtual Character* chooseTarget() {
        Character *lara = Enemy::chooseTarget();
        if (hurtByLara)
            return lara;
        Character *best = NULL;
        float bestDist2 = 4096.0f * 4096.0f;
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (i == entity || !e.controller || e.type != TR::Entity::ENEMY_RAPTOR)
                continue;
            Character *c = (Character*)e.controller;
            if (c->health <= 0.0f || c->flags.state != TR::Entity::asActive)
                continue;
            float d2 = (c->pos - pos).length2();
            if (d2 < bestDist2) {
                bestDist2 = d2;
                best      = c;
            }
        }
        return best ? best : lara;
    }

    virtual int getStateDeath() {
        if (state == STATE_DEATH)
            return state;
        return (state == STATE_STOP) ? STATE_DEATH : STATE_STOP;
    }

    virtual int getStateGround() {
        if (!think(false))
            return state;

        bool alive = target && target->health > 0.0f;
        bool isLaraTarget = alive && (target->getEntity().type == TR::Entity::LARA);

        // Contact damage when brushing against Lara (10/tick running, 1/tick otherwise)
        if (isLaraTarget && touching()) {
            contactTick += Core::deltaTime * 30.0f;
            if (contactTick >= 1.0f) {
                int ticks = int(contactTick);
                contactTick -= float(ticks);
                target->hit(float((state == STATE_RUN ? 10 : 1) * ticks), this);
            }
        }

        // Motion-based detection: standing still or crouching without hit lets Lara hide
        if (isLaraTarget && !wound && (target->state == 2 || target->state == 71) && target->velocity.length2() < 1.0f) {
            detectTimer = max(0.0f, detectTimer - Core::deltaTime);
        } else {
            detectTimer = 4.0f;
            sniffCount  = 3;
        }

        switch (state) {
            case STATE_STOP :
                flags.unused = 0;
                maxTurn      = 0.0f;
                if (!alive || (isLaraTarget && detectTimer <= 0.0f && sniffCount <= 0))
                    return STATE_WALK;
                if (targetInView && targetDist < TREX3_BITE_RANGE) {
                    if (!isLaraTarget || detectTimer > 0.0f)
                        return STATE_ATTACK2;
                    if (sniffCount > 0)
                        return (randControl() & 1) ? STATE_LONGROARSTART : STATE_SNIFFSTART;
                }
                return STATE_RUN;

            case STATE_WALK :
                maxTurn = TREX3_TURN_WALK;
                if (alive && (!isLaraTarget || detectTimer > 0.0f))
                    return STATE_STOP;
                if (targetInView && randControl() < 256)
                    return STATE_ROAR;
                break;

            case STATE_RUN :
                maxTurn = TREX3_TURN_RUN;
                if (!alive)
                    return STATE_STOP;
                if (targetInView && targetDist < TREX3_BITE_RANGE * 2.5f)
                    return STATE_STOP;
                if (targetInView && randControl() < 256)
                    return STATE_STOP;
                break;

            case STATE_ROAR :
                maxTurn = 0.0f;
                return STATE_STOP;

            case STATE_ATTACK2 :
                maxTurn = TREX3_TURN_WALK;
                if (isLaraTarget) {
                    if (touching() & TREX3_TOUCH_MASK) {
                        game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), getJoint(TREX3_JOINT_JAW) * vec3(0.0f, 32.0f, 64.0f));
                        target->hit(10000.0f, this);
                        return STATE_KILL;
                    }
                } else if (!flags.unused && alive && animation.frameIndex >= 20) {
                    vec3 mouth = pos + getDir() * TREX3_PIVOT;
                    if ((target->pos - mouth).length() < 800.0f) {
                        flags.unused = 1;
                        target->hit(50.0f, this);
                        game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), getJoint(TREX3_JOINT_JAW) * vec3(0.0f, 32.0f, 64.0f));
                    }
                }
                return STATE_STOP;

            case STATE_KILL :
                maxTurn = 0.0f;
                break;

            case STATE_LONGROARSTART :
                maxTurn = 0.0f;
                if (sniffCount > 0 && animation.frameIndex == 0)
                    sniffCount--;
                return STATE_LONGROAREND;

            case STATE_SNIFFSTART :
                maxTurn = 0.0f;
                if (sniffCount > 0 && animation.frameIndex == 0)
                    sniffCount--;
                return STATE_SNIFFMID;

            // the original sets the goal on the first frame and it stays: the next frames returned the state again, the
            // end of the sniffing was forgotten and the T-rex sniffed on for ever
            case STATE_SNIFFMID :
                maxTurn = 0.0f;
                if (animation.frameIndex == 0) {
                    sniffNext = STATE_SNIFFEND;
                    if ((randControl() & 1) && sniffCount > 0 && detectTimer <= 0.0f) {
                        sniffCount--;
                        sniffNext = STATE_SNIFFMID;
                    }
                }
                return sniffNext;
        }
        return state;
    }

    virtual void updatePosition() {
        if (maxTurn > 0.0f)
            turn(false, maxTurn);
        Enemy::updatePosition();
    }
};

// TR3 Crash Site Allied Soldier (STHPAC_MERCENARY, InitialiseArmySMG / ArmySMGControl):
// Friendly to Lara unless shot by her; targets nearby dinosaurs (raptors, T-Rex, compys) with SMG bursts (dmg 28).
#define ARMY_HP                 30
#define ARMY_RADIUS             102
#define ARMY_SHOT_DAMAGE        28.0f
#define ARMY_SHOOT_RANGE        3072.0f
#define ARMY_RUN_RANGE          2048.0f
#define ARMY_TURN_WALK          (5.0f * DEG2RAD * 30.0f)
#define ARMY_TURN_RUN           (10.0f * DEG2RAD * 30.0f)
#define ARMY_JOINT_GUN          7
#define ARMY_JOINT_HEAD         9

struct ArmySMG : Enemy {

    enum {
        ANIM_STOP  = 12,
        ANIM_DEATH = 19,
    };

    enum {
        STATE_STOP   = 1,
        STATE_WALK   = 2,
        STATE_RUN    = 3,
        STATE_WAIT   = 4,
        STATE_SHOOT1 = 5,
        STATE_SHOOT2 = 6,
        STATE_DEATH  = 7,
        STATE_AIM1   = 8,
        STATE_AIM2   = 9,
        STATE_AIM3   = 10,
        STATE_SHOOT3 = 11,
    };

    float maxTurn;
    float fireTimer;
    bool  hurtByLara;
    bool  alerted;
    int   aiBits;

    ArmySMG(IGame *game, int entity) : Enemy(game, entity, ARMY_HP, ARMY_RADIUS, 0.0f, 1.0f),
        maxTurn(0.0f), fireTimer(0.0f), hurtByLara(false), alerted(false), aiBits(0) {
        ai         = AI_FIXED;
        jointChest = 0;
        jointHead  = ARMY_JOINT_HEAD;
        animation.setAnim(ANIM_STOP);

        const TR::Entity &me = getEntity();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            int bit = TribesmanBase::markerBit(e.type);
            if (!bit || (aiBits & bit) || e.room != me.room || e.x != me.x || e.z != me.z)
                continue;
            aiBits |= bit;
        }
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (enemy && enemy->getEntity().type == TR::Entity::LARA) {
            hurtByLara = true;
            alertAllSoldiers();
        }
        Enemy::hit(damage, enemy, hitType);
    }

    void alertAllSoldiers() {
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.type == TR::Entity::ENEMY_MERCENARY && e.controller) {
                ArmySMG *ally = (ArmySMG*)e.controller;
                ally->hurtByLara = true;
                ally->alerted    = true;
                ally->aiBits    &= ~(TribesmanBase::BIT_GUARD | TribesmanBase::BIT_PATROL);
            }
        }
    }

    virtual Character* chooseTarget() {
        if (hurtByLara)
            return Enemy::chooseTarget();

        Character *best = NULL;
        float bestDist2 = 1e18f;
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (i == entity || !e.controller || !e.isEnemy())
                continue;
            if (e.type == TR::Entity::ENEMY_MERCENARY)
                continue;
            Character *c = (Character*)e.controller;
            if (c->health <= 0.0f || c->flags.state != TR::Entity::asActive)
                continue;
            float d2 = (c->pos - pos).length2();
            if (d2 < bestDist2) {
                bestDist2 = d2;
                best      = c;
            }
        }
    // with no creature left to fight it looks at Lara but leaves her alone (as in the original: CreatureAIInfo takes Lara
    // for an enemy of none, the mood is the one of a soldier with no enemy), no target at all crashed the game once the
    // raptors around were dead
        return best ? best : Enemy::chooseTarget();
    }

    // at peace with Lara till she hurts one of them
    virtual bool hasEnemy() {
        return hurtByLara || !target || target->getEntity().type != TR::Entity::LARA;
    }

    void fireBurst() {
        if (!target || target->health <= 0.0f)
            return;
        vec3 gunPos = getJoint(ARMY_JOINT_GUN) * vec3(0.0f, 300.0f, 64.0f);
        game->playSound(TR::SND_UZIS_SHOT, pos, Sound::PAN);
        if (target->getEntity().type == TR::Entity::LARA) {
            if (randf() < 0.55f) {
                target->hit(ARMY_SHOT_DAMAGE, this);
                game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), target->pos - vec3(0.0f, 384.0f, 0.0f));
            }
        } else {
            target->hit(ARMY_SHOT_DAMAGE, this);
            game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), target->pos - vec3(0.0f, 256.0f, 0.0f));
        }
        // Brief muzzle dynamic light
        getRoom().addDynLight(entity, vec4(gunPos, 0.0f), vec4(0.75f, 0.5f, 0.125f, 1.0f / 1536.0f));
    }

    virtual int getStateDeath() {
        if (state == STATE_DEATH)
            return state;
        return animation.setAnim(ANIM_DEATH);
    }

    virtual int getStateGround() {
        if (!think(false))
            return state;

        bool alive     = target && target->health > 0.0f && hasEnemy();
        bool canShoot  = alive && targetInView && targetDist < ARMY_SHOOT_RANGE && !walledFrom(target);

        switch (state) {
            case STATE_STOP :
                fireTimer = 0.0f;
                maxTurn   = 0.0f;
                if (aiBits & TribesmanBase::BIT_GUARD) {
                    if (!(randControl() & 0xFF))
                        return STATE_WAIT;
                    return STATE_STOP;
                }
                if (aiBits & TribesmanBase::BIT_PATROL)
                    return STATE_WALK;
                if (canShoot)
                    return (randControl() < 0x4000) ? STATE_AIM1 : STATE_AIM3;
                if (alive)
                    return (targetDist > ARMY_RUN_RANGE) ? STATE_RUN : STATE_WALK;
                return STATE_STOP;

            case STATE_WALK :
                fireTimer = 0.0f;
                maxTurn   = ARMY_TURN_WALK;
                if (aiBits & TribesmanBase::BIT_PATROL)
                    return STATE_WALK;
                if (aiBits & TribesmanBase::BIT_GUARD)
                    return STATE_STOP;
                if (canShoot)
                    return (targetDist < ARMY_SHOOT_RANGE * 0.8f) ? STATE_STOP : STATE_AIM2;
                if (!alive)
                    return STATE_STOP;
                if (targetDist > ARMY_RUN_RANGE)
                    return STATE_RUN;
                break;

            case STATE_RUN :
                maxTurn = ARMY_TURN_RUN;
                if (aiBits & TribesmanBase::BIT_GUARD)
                    return STATE_WALK;
                if (!alive || canShoot || targetDist < ARMY_RUN_RANGE)
                    return STATE_WALK;
                break;

            case STATE_WAIT :
                fireTimer = 0.0f;
                maxTurn   = 0.0f;
                if (canShoot)
                    return STATE_SHOOT1;
                if (!(randControl() & 0xFF) || alive)
                    return STATE_STOP;
                break;

            case STATE_AIM1 :
            case STATE_AIM3 :
                fireTimer = 0.0f;
                maxTurn   = ARMY_TURN_WALK;
                if (canShoot)
                    return (state == STATE_AIM1) ? STATE_SHOOT1 : STATE_SHOOT3;
                return STATE_STOP;

            case STATE_AIM2 :
                fireTimer = 0.0f;
                maxTurn   = ARMY_TURN_WALK;
                if (canShoot)
                    return STATE_SHOOT2;
                return STATE_WALK;

            case STATE_SHOOT1 :
            case STATE_SHOOT2 :
            case STATE_SHOOT3 :
                maxTurn = ARMY_TURN_WALK;
                if (state == STATE_SHOOT3 && !canShoot)
                    return STATE_STOP;
                fireTimer -= Core::deltaTime;
                if (fireTimer <= 0.0f) {
                    fireBurst();
                    fireTimer = 5.0f / 30.0f;
                }
                if (!canShoot)
                    return STATE_STOP;
                break;
        }
        return state;
    }

    virtual void updatePosition() {
        if (maxTurn > 0.0f)
            turn(false, maxTurn);
        Enemy::updatePosition();
    }
};

// TR3 Madubu Gorge & Temple of Puna Lizard Man (LIZARD_MAN, LizManControl):
// 36 HP, melee swipe (120 dmg, mask 0x20), bite (100 dmg, mask 0xC00), and toxic green gas breath (PUNCH0, frames 7..28):
// its clouds fly on for 20 ticks and poison Lara near them, with her poisoned to the full it goes for her with its claws.
// It climbs up 2..4 clicks and jumps down a block.
// Also tracks summon state when spawned by Puna (TribeBoss).
#define LIZMAN_HP               36
#define LIZMAN_RADIUS           204
#define LIZMAN_SWIPE_DAMAGE     120.0f
#define LIZMAN_BITE_DAMAGE      100.0f
#define LIZMAN_GAS_POISON       4.0f    // a tick for each cloud near her
#define LIZMAN_GAS_REACH        350.0f
#define LIZMAN_GAS_LIFE         20      // ticks
#define LIZMAN_CLOUDS           24
#define LIZMAN_VAULT_SHIFT      260
#define LIZMAN_SWIPE_MASK       0x0020
#define LIZMAN_BITE_MASK        0x0C00
#define LIZMAN_JOINT_SWIPE      5
#define LIZMAN_JOINT_GAS        9
#define LIZMAN_JOINT_BITE       10
#define LIZMAN_SWIPE_RANGE      768.0f
#define LIZMAN_BITE_RANGE       1536.0f
#define LIZMAN_GAS_RANGE        2560.0f
#define LIZMAN_TURN_WALK        (10.0f * DEG2RAD * 30.0f)
#define LIZMAN_TURN_RUN         (4.0f * DEG2RAD * 30.0f)

struct LizardMan : Enemy {

    enum {
        ANIM_DEATH   = 26,
        ANIM_CLIMB_4 = 27,
        ANIM_CLIMB_2 = 28,
        ANIM_CLIMB_3 = 29,
        ANIM_FALL_4  = 30,
    };

    struct Cloud {
        vec3 pos, vel;
        int  life;
    } clouds[LIZMAN_CLOUDS];

    enum {
        STATE_STOP   = 1,
        STATE_WALK   = 2,
        STATE_PUNCH2 = 3,
        STATE_AIM2   = 4,
        STATE_WAIT   = 5,
        STATE_AIM1   = 6,
        STATE_AIM0   = 7,
        STATE_PUNCH1 = 8,
        STATE_PUNCH0 = 9,
        STATE_RUN    = 10,
        STATE_DEATH  = 11,
        STATE_CLIMB3 = 12,
        STATE_CLIMB1 = 13,
        STATE_CLIMB2 = 14,
        STATE_FALL3  = 15,
    };

    float maxTurn;
    float gasTick;
    int   gasSpeed;
    bool  summoned;
    int   deathFrames;

    LizardMan(IGame *game, int entity) : Enemy(game, entity, LIZMAN_HP, LIZMAN_RADIUS, 0.0f, 1.0f),
        maxTurn(0.0f), gasTick(0.0f), gasSpeed(0), summoned(false), deathFrames(0) {
        memset(clouds, 0, sizeof(clouds));
        stepHeight =  1024;
        dropHeight = -1024;
        ai         = AI_FIXED;
        jointChest = 1;
        jointHead  = 9;
    }

    virtual int getStateDeath() {
        if (state == STATE_DEATH) {
            if (summoned && animation.frameIndex >= 50) {
                flags.invisible = true;
                deactivate();
            }
            return state;
        }
        return animation.setAnim(ANIM_DEATH);
    }

    // no gas for Lara poisoned to the full, but where it can't get at her (a box closed to the creatures)
    bool canGas() {
        if (!targetCanAttack || targetDist >= LIZMAN_GAS_RANGE || walledFrom(target))
            return false;
        return target->getPoison() < 256.0f || (target->box != TR::NO_BOX && level->boxes[target->box].overlap.blockable);
    }

    // it turns to Lara on the spot, a tick at a time (turn() needs it to walk)
    void aimGas() {
        const float step = LIZMAN_TURN_RUN / 30.0f;
        angle.y = clampAngle(angle.y + clamp(targetAngle, -step, step));
    }

    void breathe(float cloudSpeed) {
        Basis head  = getJoint(LIZMAN_JOINT_GAS);
        vec3  mouth = head * vec3(0.0f, -64.0f, 56.0f);
        vec3  dir   = (head * vec3(0.0f, -512.0f, 224.0f) - mouth).normal();
        for (int i = 0; i < LIZMAN_CLOUDS; i++) {
            Cloud &c = clouds[i];
            if (c.life > 0)
                continue;
            c.pos  = mouth;
            c.vel  = dir * cloudSpeed;
            c.life = LIZMAN_GAS_LIFE;
            if (i & 1)
                game->addEntity(TR::Entity::SMOKE, getRoomIndex(), mouth + dir * (128.0f + randf() * 256.0f));
            break;
        }
        getRoom().addDynLight(entity, vec4(mouth + dir * 256.0f, 0.0f), vec4(0.0f, 0.65f, 0.15f, 1.0f / 1536.0f));
    }

    // ControlFlameThrower of the original, the fire of the gas
    void updateClouds() {
        Character *lara = (Character*)game->getLara(pos);
        for (int i = 0; i < LIZMAN_CLOUDS; i++) {
            Cloud &c = clouds[i];
            if (c.life <= 0 || --c.life == 0)
                continue;
            c.pos += c.vel;
            TR::Level::FloorInfo info;
            getFloorInfo(getRoomIndex(), c.pos, info);
            if (c.pos.y >= info.floor || c.pos.y <= info.ceiling) {
                c.life = 0;
                continue;
            }
            if (lara && lara->health > 0.0f && lara->nearPoint(c.pos, LIZMAN_GAS_REACH))
                lara->addPoison(LIZMAN_GAS_POISON);
        }
    }

    virtual void update() {
        Enemy::update();
        gasTick += Core::deltaTime * 30.0f;
        while (gasTick >= 1.0f) {
            gasTick -= 1.0f;
            updateClouds();
        }
    }

    virtual int getStateGround() {
        if (!think(false))
            return state;

        bool alive = target && target->health > 0.0f;

        switch (state) {
            case STATE_STOP :
                flags.unused = 0;
                gasSpeed     = 0;
                maxTurn      = 0.0f;
                if (!alive)
                    return (randControl() < 0x4000) ? STATE_WALK : STATE_WAIT;
                if (targetCanAttack && targetDist < LIZMAN_SWIPE_RANGE)
                    return STATE_AIM1;
                if (canGas())
                    return STATE_AIM0;
                return STATE_RUN;

            case STATE_WALK :
                maxTurn = LIZMAN_TURN_WALK;
                if (!alive)
                    return (randControl() < 256) ? STATE_STOP : STATE_WALK;
                if (targetCanAttack && targetDist < LIZMAN_SWIPE_RANGE)
                    return STATE_STOP;
                if (targetCanAttack && targetDist < LIZMAN_BITE_RANGE)
                    return STATE_AIM2;
                if (canGas())
                    return STATE_STOP;
                if (targetDist > 2048.0f)
                    return STATE_RUN;
                break;

            case STATE_RUN :
                maxTurn = LIZMAN_TURN_RUN;
                if (!alive)
                    return STATE_WALK;
                if (targetCanAttack && targetDist < LIZMAN_SWIPE_RANGE)
                    return STATE_STOP;
                if (canGas())
                    return STATE_STOP;
                if (targetInView && targetDist < 2048.0f)
                    return STATE_WALK;
                break;

            case STATE_WAIT :
                maxTurn = 0.0f;
                if (alive || randControl() < 256)
                    return STATE_STOP;
                break;

            case STATE_AIM1 :
                maxTurn      = LIZMAN_TURN_WALK;
                flags.unused = 0;
                if (alive && targetCanAttack && targetDist < LIZMAN_SWIPE_RANGE)
                    return STATE_PUNCH1;
                return STATE_STOP;

            case STATE_AIM2 :
                maxTurn      = LIZMAN_TURN_WALK;
                flags.unused = 0;
                if (alive && targetCanAttack && targetDist < LIZMAN_BITE_RANGE)
                    return STATE_PUNCH2;
                return STATE_WALK;

            case STATE_AIM0 :
                maxTurn = 0.0f;
                aimGas();
                if (alive && canGas())
                    return STATE_PUNCH0;
                return STATE_STOP;

            case STATE_PUNCH1 :
                maxTurn = 0.0f;
                if (!flags.unused && alive && (touching() & LIZMAN_SWIPE_MASK)) {
                    flags.unused = 1;
                    target->hit(LIZMAN_SWIPE_DAMAGE, this);
                    game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), getJoint(LIZMAN_JOINT_SWIPE).pos);
                }
                if (alive && targetDist < LIZMAN_BITE_RANGE)
                    return STATE_PUNCH2;
                return STATE_STOP;

            case STATE_PUNCH2 :
                maxTurn = 0.0f;
                if (flags.unused != 2 && alive && (touching() & LIZMAN_BITE_MASK)) {
                    flags.unused = 2;
                    target->hit(LIZMAN_BITE_DAMAGE, this);
                    game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), getJoint(LIZMAN_JOINT_BITE) * vec3(0.0f, -120.0f, 120.0f));
                }
                return STATE_STOP;

            case STATE_PUNCH0 :
                maxTurn = 0.0f;
                aimGas();
                if (animation.frameIndex >= 7 && animation.frameIndex <= 28) {
                    gasSpeed = min(gasSpeed + 2, 24);
                    breathe(float(gasSpeed < 24 ? gasSpeed : 8 + (rand() & 15)) * 4.0f);
                }
                if (animation.frameIndex > 28)
                    return STATE_STOP;
                break;
        }
        return state;
    }

    virtual void updatePosition() {
        if (state >= STATE_DEATH) {
            if (state == STATE_DEATH)
                animation.overrideMask = 0;
            Enemy::updatePosition();
            return;
        }

        if (maxTurn > 0.0f)
            turn(false, maxTurn);

        vec3 old = pos;
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), old, info);
        old.y = info.floor;

        Enemy::updatePosition();

        getFloorInfo(getRoomIndex(), pos, info);
        int clicks = int(floorf((old.y - info.floor) / 256.0f + 0.5f));
        if (((clicks >= 2 && clicks <= 4) || clicks == -4) && vaultTo(old, LIZMAN_VAULT_SHIFT)) {
            maxTurn = 0.0f;
            switch (clicks) {
                case  2 : animation.setAnim(ANIM_CLIMB_2); break;
                case  3 : animation.setAnim(ANIM_CLIMB_3); break;
                case  4 : animation.setAnim(ANIM_CLIMB_4); break;
                default : animation.setAnim(ANIM_FALL_4);
            }
        }
    }
};

// TR3 Temple of Puna Boss (TRIBEBOSS / ENEMY_PUNA, InitialiseTribeBoss / TribeBossControl):
// 200 HP seated boss in a rotating throne. Protected by an energy shield while idle (state 0);
// drops shield to fire lethal blue lightning beams (state 1, up to 4 times) or summon a LizardMan with green lightning (state 2).
// On death (anim 3, frame 120), explodes and drops the Ora Dagger artifact via dropCarried().
#define PUNA_HP                 200
#define PUNA_RADIUS             102
#define PUNA_WAKE_DIST          2048.0f
#define PUNA_TURN_SPEED         (3.0f * DEG2RAD * 30.0f)
#define PUNA_BEAM_DAMAGE        180.0f

struct Puna : Enemy {

    enum {
        ANIM_DEATH = 3,
    };

    enum {
        STATE_IDLE   = 0,
        STATE_BEAM   = 1,
        STATE_SUMMON = 2,
        STATE_DEATH  = 3,
    };

    bool  attackFlag;
    bool  shieldOn;
    bool  exploded;
    bool  beamFired;
    int   attackHeadCount;
    int   summonSide;      // 1 or 2
    int   lizmanIdx;
    float attackCount;
    float deathShake;
    vec3  beamTarget;

    Puna(IGame *game, int entity) : Enemy(game, entity, PUNA_HP, PUNA_RADIUS, 50.0f, 1.0f),
        attackFlag(false), shieldOn(true), exploded(false), beamFired(false),
        attackHeadCount(0), summonSide(0), lizmanIdx(-1), attackCount(0.0f), deathShake(0.0f), beamTarget(0.0f) {
        ai = AI_FIXED;
        int myRoom = getRoomIndex();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.type == TR::Entity::ENEMY_LIZARD_MAN && e.room == myRoom) {
                lizmanIdx = i;
                break;
            }
        }
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (shieldOn && health > 0.0f) {
            // Deflected by Puna's energy shield
            game->addEntity(TR::Entity::RICOCHET, getRoomIndex(), pos - vec3(0.0f, 512.0f, 0.0f));
            game->playSound(TR::SND_RICOCHET, pos, Sound::PAN);
            return;
        }
        Enemy::hit(damage, enemy, hitType);
    }

    LizardMan* getLizardMan() {
        return lizmanIdx < 0 ? NULL : (LizardMan*)level->entities[lizmanIdx].controller;
    }

    void summonLizardMan() {
        LizardMan *lm = getLizardMan();
        if (!lm)
            return;
        static const vec3 summonCoords[2] = {
            vec3(61952.0f, -5376.0f, 62976.0f),
            vec3(61952.0f, -5376.0f, 52736.0f)
        };
        int side = (summonSide == 2) ? 1 : 0;
        lm->pos             = summonCoords[side];
        lm->angle           = vec3(0.0f, side == 0 ? -PI : 0.0f, 0.0f);
        lm->roomIndex       = getRoomIndex();
        lm->health          = LIZMAN_HP;
        lm->flags.invisible = false;
        lm->flags.active    = TR::ACTIVE; // no trigger does it, a creature doesn't move without it
        lm->summoned        = true;
        lm->animation.setAnim(0);
        lm->updateZone();
        lm->activate(); // puts it in the list of the active ones, its state must not be set before
        game->addEntity(TR::Entity::SMOKE, getRoomIndex(), summonCoords[side]);
    }

    virtual int getStateDeath() {
        if (state == STATE_DEATH)
            return state;
        shieldOn = false;
        return animation.setAnim(ANIM_DEATH);
    }

    virtual int getStateGround() {
        if (!think(false))
            return state;

        bool alive = target && target->health > 0.0f;

        if (!attackFlag && alive && targetDist < PUNA_WAKE_DIST)
            attackFlag = true;

    // only Puna wakes this one up, so it is known after loading a game too
        LizardMan *lm = getLizardMan();
        bool lizActive = lm && lm->flags.state == TR::Entity::asActive;
        if (lizActive)
            lm->summoned = true;

        switch (state) {
            case STATE_IDLE :
                attackCount = 0.0f;
                beamFired   = false;
                shieldOn    = true;
                if (!attackFlag || !alive)
                    break;

                if (lizActive) {
                    // Turn toward front (-90 deg) and wait behind shield while LizardMan fights
                    float diff = clampAngle(-PI * 0.5f - angle.y);
                    angle.y += diff * clamp(Core::deltaTime * 4.0f, 0.0f, 1.0f);
                    break;
                }

                if (attackHeadCount < 4) {
                    float w = PUNA_TURN_SPEED * Core::deltaTime;
                    angle.y += clamp(targetAngle, -w, w);
                    if (fabsf(targetAngle) < 6.0f * DEG2RAD) {
                        beamTarget = target->pos - vec3(0.0f, 384.0f, 0.0f);
                        shieldOn   = false;
                        attackHeadCount++;
                        return STATE_BEAM;
                    }
                } else {
                    static const vec3 summonCoords[2] = {
                        vec3(61952.0f, -5376.0f, 62976.0f),
                        vec3(61952.0f, -5376.0f, 52736.0f)
                    };
                    static const float summonYaw[2] = { 57344.0f * (PI * 2.0f / 65536.0f), 40960.0f * (PI * 2.0f / 65536.0f) };
                    if (!summonSide) {
                        float d0 = (target->pos - summonCoords[0]).length2();
                        float d1 = (target->pos - summonCoords[1]).length2();
                        summonSide = (d0 > d1) ? 1 : 2;
                    }
                    int idx = summonSide - 1;
                    float diff = clampAngle(summonYaw[idx] - angle.y);
                    if (fabsf(diff) > 3.0f * DEG2RAD) {
                        angle.y += diff * clamp(Core::deltaTime * 2.5f, 0.0f, 1.0f);
                    } else {
                        angle.y         = summonYaw[idx];
                        beamTarget      = summonCoords[idx];
                        shieldOn        = false;
                        attackHeadCount = 0;
                        return STATE_SUMMON;
                    }
                }
                break;

            case STATE_BEAM :
                shieldOn    = false;
                attackCount += 90.0f * Core::deltaTime;
                if (!beamFired && attackCount >= 48.0f) {
                    beamFired = true;
                    vec3 origin = (getModel() && getModel()->mCount > 8) ? (getJoint(8) * vec3(8.0f, 32.0f, 400.0f)) : (pos - vec3(0.0f, 512.0f, 0.0f));
                    game->playSound(TR::SND_EXPLOSION, origin, Sound::PAN);
                    game->addEntity(TR::Entity::RICOCHET, getRoomIndex(), beamTarget);
                    // Blue lightning burst along the beam path
                    for (int s = 1; s <= 4; s++) {
                        vec3 pt = origin.lerp(beamTarget, float(s) * 0.25f);
                        game->addEntity(TR::Entity::SPARKLES, getRoomIndex(), pt);
                    }
                    if (alive && (target->pos - vec3(0.0f, 384.0f, 0.0f) - beamTarget).length() < 512.0f && !walledFrom(target)) {
                        target->hit(PUNA_BEAM_DAMAGE, this);
                    }
                }
                if (attackCount >= 96.0f)
                    return STATE_IDLE;
                break;

            case STATE_SUMMON :
                shieldOn    = false;
                attackCount += (attackCount < 64.0f ? 60.0f : 90.0f) * Core::deltaTime;
                if (!beamFired && attackCount >= 64.0f) {
                    beamFired = true;
                    summonLizardMan();
                    summonSide = 0;
                }
                if (attackCount >= 110.0f)
                    return STATE_IDLE;
                break;
        }
        return state;
    }

    virtual void updatePosition() {
        vec3 center = pos - vec3(0.0f, 640.0f, 0.0f);
        if (state == STATE_DEATH) {
            if (!exploded && animation.frameIndex >= 120) {
                exploded    = true;
                visibleMask = 0;
                game->shakeCamera(1.0f);
                game->playSound(TR::SND_EXPLOSION, center, Sound::PAN);
                game->addEntity(TR::Entity::EXPLOSION, getRoomIndex(), center);
                dropCarried();
                deactivate();
                return;
            }
            if (!exploded) {
                deathShake = min(11.0f * DEG2RAD, deathShake + 15.0f * DEG2RAD * Core::deltaTime);
                angle.z    = (randf() * 2.0f - 1.0f) * deathShake;
            }
            return;
        }

        // Dynamic light for shield / lightning charge
        if (state == STATE_BEAM)
            getRoom().addDynLight(entity, vec4(center, 0.0f), vec4(0.1f, 0.55f, 0.95f, 1.0f / 3072.0f));
        else if (state == STATE_SUMMON)
            getRoom().addDynLight(entity, vec4(center, 0.0f), vec4(0.1f, 0.9f, 0.35f, 1.0f / 3072.0f));
        else if (shieldOn && attackFlag)
            getRoom().addDynLight(entity, vec4(center, 0.0f), vec4(0.05f, 0.35f, 0.7f, 1.0f / 2048.0f));

        animation.overrideMask = 0;
    }
};

// ============================================================================
// TR3 Nevada Enemies & Auto-Turret (NEVADA, COMPOUND, AREA51)
// ============================================================================

#define SND_TR3_BULLETHIT    50
#define SND_TR3_UZI_STOP     56
#define SND_TR3_THUD         70
#define SND_TR3_OIL_SMG      72
#define SND_TR3_SWAT_SMG     137
#define SND_TR3_ENGLISH_HOY  299
#define SND_TR3_AMERICAN_HOY 300

// TR3 Robot Sentry Gun (High Security Compound, Area 51): stationary 100-HP turret awakened by SecurityLaser
// alarm (flags.unused = 1) or gunfire, slews yaw/pitch joints toward Lara, fires 10-dmg alternating bursts,
// and explodes on death (tomb3 autogun.cpp).
struct GunTurret : Enemy {
    enum {
        STATE_FIRE  = 0,
        STATE_STILL = 1,
    };

    float fireCooldown;
    float flashTimer;
    bool  hasFired;
    bool  leftBarrel;
    bool  exploded;
    bool  hasModify;
    EffectLight light;

    GunTurret(IGame *game, int entity)
        : Enemy(game, entity, 100.0f, 102, 0.0f, 1.0f),
          fireCooldown(0.0f), flashTimer(0.0f), hasFired(false), leftBarrel(true), exploded(false), hasModify(false) {
        animation.setAnim(1);
        flags.unused = 0; // really_active
        const TR::Entity &me = getEntity();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &m = level->entities[i];
            if (m.type == TR::Entity::AI_MODIFY && m.room == me.room && abs(m.x - me.x) < 128 && abs(m.z - me.z) < 128) {
                hasModify = true;
                break;
            }
        }
    }

    virtual ~GunTurret() {
        light.off(level, entity);
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        flags.unused = 1; // alert turret when shot
        Enemy::hit(damage, enemy, hitType);
    }

    virtual int getStateGround() {
        if (health <= 0.0f) {
            if (!exploded) {
                exploded    = true;
                visibleMask = 0;
                light.off(level, entity);
                game->addEntity(TR::Entity::EXPLOSION, getRoomIndex(), pos);
                game->playSound(TR::SND_EXPLOSION, pos, Sound::PAN);
                deactivate();
            }
            return STATE_STILL;
        }

        if (!flags.unused)
            return STATE_STILL;

        target = chooseTarget();
        if (!target || target->health <= 0.0f)
            return STATE_STILL;

        vec3 d = target->pos - vec3(0.0f, 384.0f, 0.0f) - pos;
        float dist = d.length();
        float yaw  = clampAngle(atan2f(d.x, d.z) - angle.y);

        if (fabsf(yaw) > PI * 0.5f) {
            angle.y = clampAngle(angle.y + PI);
            yaw     = clampAngle(yaw + PI);
        }
        angle.y += clamp(yaw, -10.0f * DEG2RAD * Core::deltaTime * 30.0f, 10.0f * DEG2RAD * Core::deltaTime * 30.0f);

        bool canSee = dist < 8192.0f && fabsf(yaw) < 45.0f * DEG2RAD && !walledFrom(target);

        if (state == STATE_STILL) {
            if (canSee && !hasFired)
                return STATE_FIRE;
            if (hasFired) {
                if (hasModify)
                    return STATE_FIRE;
                flags.unused = 0;
                hasFired     = false;
            }
            return STATE_STILL;
        }

        // STATE_FIRE
        if (!canSee)
            return STATE_STILL;

        fireCooldown -= Core::deltaTime;
        if (fireCooldown <= 0.0f) {
            fireCooldown = 0.22f;
            hasFired     = true;
            leftBarrel   = !leftBarrel;
            flashTimer   = 0.15f;
            game->playSound(SND_TR3_UZI_STOP, pos, Sound::PAN);

            float hitChance = clamp(1.0f - dist / 8192.0f, 0.15f, 0.85f);
            if (randf() < hitChance) {
                target->hit(10.0f, this);
                game->playSound(SND_TR3_BULLETHIT, target->pos, Sound::PAN);
                game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), target->pos - vec3(0.0f, 384.0f, 0.0f));
            }
        }
        return STATE_FIRE;
    }

    virtual void updatePosition() {
        if (flashTimer > 0.0f) {
            flashTimer -= Core::deltaTime;
            light.set(level, entity, getRoomIndex(), pos + getDir() * 128.0f, vec3(0.75f, 0.5f, 0.12f), 2048.0f);
        } else {
            light.off(level, entity);
        }
    }
};

// Shared melee brawler base for TR3 Nevada humanoids: DamGuard (CIVVIE), MilitaryBaton (MP1), Prisoner (BOB)
// (tomb3 51civvy.cpp, 51baton.cpp, prisoner.cpp).
struct NevadaBrawler : Enemy {
    enum {
        ANIM_INIT  = 6,
        ANIM_DEATH = 26,
    };

    enum {
        STATE_EMPTY  = 0,
        STATE_STOP   = 1,
        STATE_WALK   = 2,
        STATE_PUNCH2 = 3,
        STATE_AIM2   = 4,
        STATE_WAIT   = 5,
        STATE_AIM1   = 6,
        STATE_AIM0   = 7,
        STATE_PUNCH1 = 8,
        STATE_PUNCH0 = 9,
        STATE_RUN    = 10,
        STATE_DEATH  = 11,
        STATE_KICK   = 12, // MilitaryBaton only
    };

    bool  alerted;
    bool  hurtByLara;
    bool  hitDone;
    bool  hasModify;
    float maxTurn;
    float walkTurn;
    float runTurn;
    float dmgPunch0;
    float dmgPunch1;
    float dmgPunch2;
    float dmgKick;
    float npcDmgScale;

    NevadaBrawler(IGame *game, int entity, float hp, float wTurn, float rTurn, float d0, float d1, float d2, float dk, float npcScale)
        : Enemy(game, entity, hp, 102, 0.0f, 1.0f),
          alerted(false), hurtByLara(false), hitDone(false), hasModify(false), maxTurn(0.0f),
          walkTurn(wTurn), runTurn(rTurn), dmgPunch0(d0), dmgPunch1(d1), dmgPunch2(d2), dmgKick(dk), npcDmgScale(npcScale) {
        stepHeight =  1024;
        dropHeight = -1024;
        jointHead  = 13;
        jointChest = 6;
        ai         = AI_FIXED;
        animation.setAnim(ANIM_INIT);
        const TR::Entity &me = getEntity();
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &m = level->entities[i];
            if (m.type == TR::Entity::AI_MODIFY && m.room == me.room && abs(m.x - me.x) < 128 && abs(m.z - me.z) < 128) {
                hasModify = true;
                break;
            }
        }
    }

    virtual void onAlert(bool hurtByLaraFlag = false) {
        alerted = true;
        if (hurtByLaraFlag)
            hurtByLara = true;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        if (enemy && enemy->getEntity().isLara())
            hurtByLara = true;
        if (!alerted) {
            alerted = true;
            game->playSound(SND_TR3_AMERICAN_HOY, pos, Sound::PAN);
            Character::alertAllGuards(getEntity().type, isFriendlyToLara() && hurtByLara);
        }
        Enemy::hit(damage, enemy, hitType);
    }

    virtual bool isFriendlyToLara() const { return false; }
    virtual bool targetsPrisoners() const { return false; }
    virtual bool hasKick()          const { return false; }

    virtual Character* chooseTarget() {
        if (isFriendlyToLara() && !hurtByLara) {
            // Prisoner hunts hostile MPs / guards / dogs
            Character *best = NULL;
            float bestD2 = SQR(32000.0f);
            for (Controller *c = Controller::first; c; c = c->next) {
                if (c == this || !c->getEntity().isEnemy()) continue;
                TR::Entity::Type t = c->getEntity().type;
                if (t == TR::Entity::PRISONER || t == TR::Entity::GUN_TURRET) continue;
                Character *ch = (Character*)c;
                if (ch->health <= 0.0f) continue;
                float d2 = (ch->pos - pos).length2();
                if (d2 < bestD2) {
                    bestD2 = d2;
                    best   = ch;
                }
            }
            if (best) return best;
        }

        Character *lara = (Character*)game->getLara(pos);
        if (targetsPrisoners()) {
            Character *best = lara;
            float bestD2 = (lara && lara->health > 0.0f) ? (lara->pos - pos).length2() : SQR(32000.0f);
            for (Controller *c = Controller::first; c; c = c->next) {
                if (c->getEntity().type != TR::Entity::PRISONER) continue;
                Character *ch = (Character*)c;
                if (ch->health <= 0.0f) continue;
                float d2 = (ch->pos - pos).length2();
                if (d2 < bestD2) {
                    bestD2 = d2;
                    best   = ch;
                }
            }
            if (best) return best;
        }

        return lara;
    }

    void dealMeleeHit(float dmg) {
        if (hitDone || !target || target->health <= 0.0f) return;
        bool isLaraTarget = target->getEntity().isLara();
        if (isLaraTarget && isFriendlyToLara() && !hurtByLara) return;

        bool touched = isLaraTarget ? (targetDist < 420.0f && targetInView && fabsf(target->pos.y - pos.y) <= 512.0f)
                                    : (targetDist < 420.0f && fabsf(target->pos.y - pos.y) <= 256.0f);
        if (touched) {
            hitDone = true;
            float finalDmg = isLaraTarget ? dmg : max(1.0f, dmg * npcDmgScale);
            target->hit(finalDmg, this);
            game->playSound(SND_TR3_THUD, target->pos, Sound::PAN);
            game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), target->pos - vec3(0.0f, 384.0f, 0.0f));
        }
    }

    virtual int getStateGround() {
        if (getEntity().type == TR::Entity::PRISONER && hasModify && health > 0.0f)
            health = 200.0f; // tomb3 prisoner.cpp: MODIFY prisoner stays at 200 HP

        if (health <= 0.0f) {
            stepHeight = 256;
            if (state != STATE_DEATH) {
                animation.setAnim(ANIM_DEATH);
                dropCarried();
            }
            return STATE_DEATH;
        }

        if (!think(true))
            return state;

        if (isFriendlyToLara() && !hurtByLara && target && target->getEntity().isLara()) {
            // Friendly prisoner with no hostile MPs nearby just idles
            maxTurn = 0.0f;
            return (state == STATE_WAIT) ? STATE_WAIT : STATE_STOP;
        }

        if (!alerted && target && (targetDist < 1024.0f || (targetInView && !walledFrom(target)))) {
            alerted = true;
            game->playSound(SND_TR3_AMERICAN_HOY, pos, Sound::PAN);
        }

        float p0Range = hasKick() ? 512.0f : 341.0f;
        float p1Range = hasKick() ? 1024.0f : 682.0f;
        float p2Range = hasKick() ? 1280.0f : 1024.0f;

        switch (state) {
            case STATE_STOP :
            case STATE_WAIT :
                maxTurn = 0.0f;
                hitDone = false;
                if (targetCanAttack && targetDist < p0Range)
                    return STATE_AIM0;
                if (targetCanAttack && targetDist < p1Range)
                    return STATE_AIM1;
                if (targetDist < 1024.0f)
                    return STATE_WALK;
                return STATE_RUN;

            case STATE_WALK :
                maxTurn = walkTurn;
                hitDone = false;
                if (hasKick() && targetCanAttack && targetDist < 1536.0f && target->pos.y > pos.y + 64.0f)
                    return STATE_KICK;
                if (targetCanAttack && targetDist < p0Range)
                    return STATE_STOP;
                if (targetCanAttack && targetDist < p2Range)
                    return STATE_AIM2;
                if (targetDist >= 1024.0f)
                    return STATE_RUN;
                break;

            case STATE_RUN :
                maxTurn = runTurn;
                hitDone = false;
                if (targetInView && targetDist < 1024.0f)
                    return STATE_WALK;
                break;

            case STATE_AIM0 :
                maxTurn = walkTurn;
                hitDone = false;
                return (targetCanAttack && targetDist < p0Range) ? STATE_PUNCH0 : STATE_STOP;

            case STATE_AIM1 :
                maxTurn = walkTurn;
                hitDone = false;
                return (targetCanAttack && targetDist < p1Range) ? STATE_PUNCH1 : STATE_STOP;

            case STATE_AIM2 :
                maxTurn = walkTurn;
                hitDone = false;
                return (targetCanAttack && targetDist < p2Range) ? STATE_PUNCH2 : STATE_WALK;

            case STATE_PUNCH0 :
                maxTurn = walkTurn;
                dealMeleeHit(dmgPunch0);
                return STATE_STOP;

            case STATE_PUNCH1 :
                maxTurn = walkTurn;
                dealMeleeHit(dmgPunch1);
                if (targetInView && targetDist > p1Range * 0.8f && targetDist < p2Range) {
                    hitDone = false;
                    return STATE_PUNCH2;
                }
                return STATE_STOP;

            case STATE_PUNCH2 :
                maxTurn = walkTurn;
                dealMeleeHit(dmgPunch2);
                return STATE_WALK;

            case STATE_KICK :
                maxTurn = walkTurn;
                if (animation.frameIndex > 8)
                    dealMeleeHit(dmgKick);
                return STATE_WALK;
        }
        return state;
    }

    virtual void updatePosition() {
        if (state == STATE_DEATH) {
            animation.overrideMask = 0;
            return;
        }
        turn(state == STATE_RUN || state == STATE_WALK, maxTurn);
        Enemy::updatePosition();
        setOverrides(true, jointChest, jointHead);
        lookAt(target);
    }
};

struct DamGuard : NevadaBrawler {
    DamGuard(IGame *game, int entity)
        : NevadaBrawler(game, entity, 15.0f, 5.0f * DEG2RAD * 30.0f, 6.0f * DEG2RAD * 30.0f, 40.0f, 40.0f, 50.0f, 0.0f, 0.5f) {}
};

struct MilitaryBaton : NevadaBrawler {
    MilitaryBaton(IGame *game, int entity)
        : NevadaBrawler(game, entity, 25.0f, 6.0f * DEG2RAD * 30.0f, 7.0f * DEG2RAD * 30.0f, 80.0f, 80.0f, 100.0f, 150.0f, 0.06f) {}
    virtual bool targetsPrisoners() const { return true; }
    virtual bool hasKick()          const { return true; }
};

struct Prisoner : NevadaBrawler {
    Prisoner(IGame *game, int entity)
        : NevadaBrawler(game, entity, 20.0f, 7.0f * DEG2RAD * 30.0f, 11.0f * DEG2RAD * 30.0f, 40.0f, 40.0f, 50.0f, 0.0f, 0.5f) {}
    virtual bool isFriendlyToLara() const { return true; }
};

// TR3 Military MP5 Gunner (MP2 — High Security Compound): 28 HP, 32 dmg/shot vs Lara (3 vs NPC),
// targets closer prisoners, supports ducking cover and dying shot (tomb3 mpgun.cpp).
struct MilitaryGun : Enemy {
    enum {
        ANIM_DEATH = 14,
    };

    enum {
        STATE_WAIT     = 1,
        STATE_WALK     = 2,
        STATE_RUN      = 3,
        STATE_AIM1     = 4,
        STATE_SHOOT1   = 5,
        STATE_AIM2     = 6,
        STATE_SHOOT2   = 7,
        STATE_SHOOT3A  = 8,
        STATE_SHOOT3B  = 9,
        STATE_SHOOT4A  = 10,
        STATE_AIM3     = 11,
        STATE_AIM4     = 12,
        STATE_DEATH    = 13,
        STATE_SHOOT4B  = 14,
    };

    bool  alerted;
    bool  dyingShotDone;
    float maxTurn;
    float fireTimer;
    float flashTimer;
    EffectLight light;

    MilitaryGun(IGame *game, int entity)
        : Enemy(game, entity, 28.0f, 102, 0.0f, 1.0f),
          alerted(false), dyingShotDone(false), maxTurn(0.0f), fireTimer(0.0f), flashTimer(0.0f) {
        stepHeight =  256;
        dropHeight = -512;
        jointHead  = 13;
        jointChest = 6;
        ai         = AI_FIXED;
    }

    virtual ~MilitaryGun() {
        light.off(level, entity);
    }

    virtual Character* chooseTarget() {
        Character *lara = (Character*)game->getLara(pos);
        Character *best = lara;
        float bestD2 = (lara && lara->health > 0.0f) ? (lara->pos - pos).length2() : SQR(32000.0f);
        for (Controller *c = Controller::first; c; c = c->next) {
            if (c->getEntity().type != TR::Entity::PRISONER) continue;
            Character *ch = (Character*)c;
            if (ch->health <= 0.0f) continue;
            float d2 = (ch->pos - pos).length2();
            if (d2 < bestD2) {
                bestD2 = d2;
                best   = ch;
            }
        }
        return best ? best : lara;
    }

    void fireShot() {
        if (!target || target->health <= 0.0f) return;
        flashTimer = 0.12f;
        game->playSound(SND_TR3_OIL_SMG, pos, Sound::PAN);
        float hitChance = clamp(1.0f - targetDist / 8192.0f, 0.15f, 0.85f);
        if (randf() < hitChance) {
            float dmg = target->getEntity().isLara() ? 32.0f : 3.0f;
            target->hit(dmg, this);
            game->playSound(SND_TR3_BULLETHIT, target->pos, Sound::PAN);
            game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), target->pos - vec3(0.0f, 384.0f, 0.0f));
        }
    }

    virtual int getStateGround() {
        if (health <= 0.0f) {
            if (state != STATE_DEATH) {
                animation.setAnim(ANIM_DEATH);
                dropCarried();
            } else if (!dyingShotDone && animation.frameIndex >= 1) {
                dyingShotDone = true;
                if ((rand() & 3) == 0 && target && targetDist < 8192.0f && fabsf(targetAngle) < 45.0f * DEG2RAD && !walledFrom(target))
                    fireShot();
            }
            return STATE_DEATH;
        }

        if (!think(true))
            return state;

        if (!alerted && (targetDist < 1024.0f || (targetInView && !walledFrom(target)))) {
            alerted = true;
            game->playSound(SND_TR3_AMERICAN_HOY, pos, Sound::PAN);
        }

        bool canShoot = target && target->health > 0.0f && targetDist < 8192.0f && fabsf(targetAngle) < 45.0f * DEG2RAD && !walledFrom(target);

        switch (state) {
            case STATE_WAIT :
                maxTurn = 10.0f * DEG2RAD * 30.0f;
                if (canShoot) {
                    int r = rand() & 3;
                    return (r == 0) ? STATE_SHOOT1 : ((r == 1) ? STATE_SHOOT2 : STATE_AIM3);
                }
                return (targetDist > 2048.0f) ? STATE_RUN : STATE_WALK;

            case STATE_WALK :
                maxTurn = 6.0f * DEG2RAD * 30.0f;
                if (canShoot)
                    return (targetDist > 1536.0f) ? STATE_AIM4 : STATE_WAIT;
                if (targetDist > 2048.0f)
                    return STATE_RUN;
                break;

            case STATE_RUN :
                maxTurn = 10.0f * DEG2RAD * 30.0f;
                if (canShoot || targetDist < 1536.0f)
                    return STATE_WALK;
                break;

            case STATE_AIM1 :
            case STATE_AIM2 :
            case STATE_AIM3 :
            case STATE_AIM4 :
                maxTurn = 6.0f * DEG2RAD * 30.0f;
                if (!canShoot) return STATE_WAIT;
                return (state == STATE_AIM1) ? STATE_SHOOT1 : ((state == STATE_AIM2) ? STATE_SHOOT2 : ((state == STATE_AIM3) ? STATE_SHOOT3A : STATE_SHOOT4A));

            case STATE_SHOOT1 :
            case STATE_SHOOT2 :
            case STATE_SHOOT3A :
            case STATE_SHOOT3B :
            case STATE_SHOOT4A :
            case STATE_SHOOT4B :
                maxTurn = 6.0f * DEG2RAD * 30.0f;
                fireTimer -= Core::deltaTime;
                if (fireTimer <= 0.0f) {
                    fireTimer = 0.35f;
                    fireShot();
                }
                if (!canShoot)
                    return STATE_WAIT;
                break;
        }
        return state;
    }

    virtual void updatePosition() {
        if (flashTimer > 0.0f) {
            flashTimer -= Core::deltaTime;
            light.set(level, entity, getRoomIndex(), pos + getDir() * 128.0f - vec3(0.0f, 512.0f, 0.0f), vec3(0.75f, 0.5f, 0.12f), 2048.0f);
        } else {
            light.off(level, entity);
        }
        if (state == STATE_DEATH) {
            animation.overrideMask = 0;
            return;
        }
        turn(state == STATE_RUN || state == STATE_WALK, maxTurn);
        Enemy::updatePosition();
        setOverrides(true, jointChest, jointHead);
        lookAt(target);
    }
};

// TR3 Area 51 SWAT / London Mercenary (SWAT_GUN, LON_MERCENARY1): 45 HP, sustained SMG bursts (28 dmg every 6 ticks),
// walk-and-shoot, dying burst (50% chance) (tomb3 swat.cpp).
struct SwatGun : Enemy {
    enum {
        ANIM_INIT  = 12,
        ANIM_DEATH = 19,
    };

    enum {
        STATE_STOP   = 1,
        STATE_WALK   = 2,
        STATE_RUN    = 3,
        STATE_WAIT   = 4,
        STATE_SHOOT1 = 5,
        STATE_SHOOT2 = 6,
        STATE_DEATH  = 7,
        STATE_AIM1   = 8,
        STATE_AIM2   = 9,
        STATE_AIM3   = 10,
        STATE_SHOOT3 = 11,
    };

    bool  alerted;
    bool  dyingBurst;
    float maxTurn;
    float fireTimer;
    float flashTimer;
    EffectLight light;

    SwatGun(IGame *game, int entity)
        : Enemy(game, entity, 45.0f, 102, 0.0f, 1.0f),
          alerted(false), dyingBurst(false), maxTurn(0.0f), fireTimer(0.0f), flashTimer(0.0f) {
        stepHeight =  256;
        dropHeight = -512;
        jointHead  = 7;
        jointChest = 0;
        ai         = AI_FIXED;
        animation.setAnim(ANIM_INIT);
    }

    virtual ~SwatGun() {
        light.off(level, entity);
    }

    int getHoySound() const {
        return (getEntity().type == TR::Entity::ENEMY_LONDON_MERCENARY) ? SND_TR3_ENGLISH_HOY : SND_TR3_AMERICAN_HOY;
    }

    int getGunSound() const {
        return (getEntity().type == TR::Entity::ENEMY_LONDON_MERCENARY) ? SND_TR3_OIL_SMG : SND_TR3_SWAT_SMG;
    }

    void fireShot(float dmg) {
        if (!target || target->health <= 0.0f) return;
        flashTimer = 0.12f;
        game->playSound(getGunSound(), pos, Sound::PAN);
        float hitChance = clamp(1.0f - targetDist / 8192.0f, 0.2f, 0.85f);
        if (randf() < hitChance) {
            target->hit(dmg, this);
            game->playSound(SND_TR3_BULLETHIT, target->pos, Sound::PAN);
            game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), target->pos - vec3(0.0f, 384.0f, 0.0f));
        }
    }

    virtual int getStateGround() {
        if (health <= 0.0f) {
            if (state != STATE_DEATH) {
                animation.setAnim(ANIM_DEATH);
                dyingBurst = (rand() & 1) == 0;
                dropCarried();
            } else if (dyingBurst && animation.frameIndex >= 44 && animation.frameIndex <= 52 && (animation.frameIndex & 3) == 0) {
                dyingBurst = false;
                if (target && targetDist < 8192.0f && fabsf(targetAngle) < 45.0f * DEG2RAD && !walledFrom(target))
                    fireShot(84.0f);
            }
            return STATE_DEATH;
        }

        if (!think(true))
            return state;

        if (!alerted && (targetDist < 1024.0f || (targetInView && !walledFrom(target)))) {
            alerted = true;
            game->playSound(getHoySound(), pos, Sound::PAN);
        }

        bool canShoot = target && target->health > 0.0f && targetDist < 8192.0f && fabsf(targetAngle) < 45.0f * DEG2RAD && !walledFrom(target);

        switch (state) {
            case STATE_STOP :
            case STATE_WAIT :
                maxTurn = 9.0f * DEG2RAD * 30.0f;
                if (canShoot) {
                    if (targetDist >= 3072.0f)
                        return STATE_WALK;
                    return ((rand() & 1) == 0) ? STATE_AIM1 : STATE_AIM3;
                }
                return (targetDist > 2048.0f) ? STATE_RUN : STATE_WALK;

            case STATE_WALK :
                maxTurn = 6.0f * DEG2RAD * 30.0f;
                if (canShoot)
                    return (targetDist < 3072.0f) ? STATE_STOP : STATE_AIM2;
                if (targetDist > 2048.0f)
                    return STATE_RUN;
                break;

            case STATE_RUN :
                maxTurn = 9.0f * DEG2RAD * 30.0f;
                if (canShoot || targetDist < 2048.0f)
                    return STATE_WALK;
                break;

            case STATE_AIM1 :
                maxTurn = 6.0f * DEG2RAD * 30.0f;
                return canShoot ? STATE_SHOOT1 : STATE_STOP;

            case STATE_AIM2 :
                maxTurn = 6.0f * DEG2RAD * 30.0f;
                return canShoot ? STATE_SHOOT2 : STATE_WALK;

            case STATE_AIM3 :
                maxTurn = 6.0f * DEG2RAD * 30.0f;
                return canShoot ? STATE_SHOOT3 : STATE_STOP;

            case STATE_SHOOT1 :
            case STATE_SHOOT2 :
            case STATE_SHOOT3 :
                maxTurn = 6.0f * DEG2RAD * 30.0f;
                fireTimer -= Core::deltaTime;
                if (fireTimer <= 0.0f) {
                    fireTimer = 0.2f; // 6 ticks at 30 Hz
                    fireShot(28.0f);
                }
                if (!canShoot || targetDist > 3072.0f)
                    return STATE_STOP;
                break;
        }
        return state;
    }

    virtual void updatePosition() {
        if (flashTimer > 0.0f) {
            flashTimer -= Core::deltaTime;
            light.set(level, entity, getRoomIndex(), pos + getDir() * 128.0f - vec3(0.0f, 512.0f, 0.0f), vec3(0.75f, 0.5f, 0.12f), 2560.0f);
        } else {
            light.off(level, entity);
        }
        if (state == STATE_DEATH) {
            animation.overrideMask = 0;
            return;
        }
        turn(state == STATE_RUN || state == STATE_WALK, maxTurn);
        Enemy::updatePosition();
        setOverrides(true, jointChest, jointHead);
        lookAt(target);
    }
};

#endif
