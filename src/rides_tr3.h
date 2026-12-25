#ifndef H_RIDES_TR3
#define H_RIDES_TR3

// the mine cart of RX-Tech Mines and the underwater propeller of Lud's Gate, after minecart.cpp and sub.cpp of the original

#include "lara.h"
#include "creature_tr3.h"

#define SND_TR3_HARPOON_WATER   23
#define SND_TR3_BREATH          36
#define SND_TR3_QUAD_FRONT      202
#define SND_TR3_CART_TRACK      209
#define SND_TR3_CART_PULLEY     210
#define SND_TR3_CART_START      211
#define SND_TR3_CART_BRAKE      219
#define SND_TR3_SPANNER         220
#define SND_TR3_SUB_LOOP        346
#define SND_TR3_SUB_START       347
#define SND_TR3_SUB_STOP        348

#define TRACK_TR3_MINECART      12

#define CART_HEIGHT             762
#define CART_CURVE              3584    // the radius of a curve of the rails
#define CART_SLOWEST            2560    // speeds are 1/256 of a unit a tick
#define CART_FAST               0xF000  // too fast for the end of the rails
#define CART_BRAKE              1536
#define CART_ANIMS              49

struct MineCart : Ride {

    enum {
        ANIM_GET_IN_R   = 0,
        ANIM_GET_OUT_L  = 1,
        ANIM_TAKE_TOOL  = 5,
        ANIM_STRIKE     = 6,
        ANIM_STAND_UP   = 7,
        ANIM_WALL       = 23,
        ANIM_TIPPED     = 30,
        ANIM_TIP        = 31,
        ANIM_HEAD       = 34,
        ANIM_IDLE       = 45,
        ANIM_GET_IN_L   = 46,
        ANIM_GET_OUT_R  = 47,
    };

    enum {
        STATE_GET_IN    = 0,
        STATE_GET_OUT   = 1,
        STATE_OUT_L     = 2,
        STATE_OUT_R     = 3,
        STATE_STILL     = 4,
        STATE_DUCK      = 5,
        STATE_RIDE      = 6,
        STATE_LEAN_R    = 7,
        STATE_LEAN_L    = 9,
        STATE_BRAKE     = 11,
        STATE_UPHILL    = 12,
        STATE_DOWNHILL  = 13,
        STATE_TIPPED    = 14,
        STATE_WALL      = 16,
        STATE_HEAD      = 17,
        STATE_STRIKE    = 18,
        STATE_BRAKING   = 19,
    };

    enum {
        FLAG_TOOL   = 0x01,
        FLAG_LEFT   = 0x02, // in a curve
        FLAG_RIGHT  = 0x04,
        FLAG_OUT_R  = 0x08, // the side she gets out
        FLAG_MOVING = 0x10,
        FLAG_END    = 0x20, // the rails stop here
        FLAG_DEAD   = 0x40,
        FLAG_CRASH  = 0x80,
    };

    int flags3;
    int velocity;           // along the rails
    int fall;
    int gradient;
    int stopDelay;
    int turnX, turnZ, turnRot, turnLen;
    int ticks;

    MineCart(IGame *game, int entity) : Ride(game, entity), flags3(0), velocity(0), fall(0), gradient(0), stopDelay(0),
        turnX(0), turnZ(0), turnRot(0), turnLen(0), ticks(0) {}

    virtual void keep(int32 *value) const {
        value[0] = flags3 | (stopDelay << 16);
        value[1] = velocity;
        value[2] = fall;
        value[3] = gradient;
        value[4] = turnX;
        value[5] = turnZ;
        value[6] = turnRot;
        value[7] = turnLen;
        value[8] = rotZ;
        value[9] = driver->animation.index | (driver->animation.frameIndex << 16);
    }

    virtual void restore(const int32 *value) {
        flags3    = value[0] & 0xFFFF;
        stopDelay = value[0] >> 16;
        velocity  = value[1];
        fall      = value[2];
        gradient  = value[3];
        turnX     = value[4];
        turnZ     = value[5];
        turnRot   = value[6];
        turnLen   = value[7];
        rotZ      = value[8];
        rotX      = gradient << 5;
        hand      = (flags3 & FLAG_TOOL) != 0;
        int anim  = value[9] & 0xFFFF;
        if (anim < CART_ANIMS)
            driver->animation.setAnim(anim, -(value[9] >> 16));
        keepLast();
    }

    virtual int getOn(Lara *lara) {
        if (lara->stand != Character::STAND_GROUND)
            return -1;
        vec3 d = lara->pos - pos;
        if (d.x * d.x + d.z * d.z > 200000.0f || fabsf(d.y) > 512.0f)
            return -1;
        int a = int16(angleTR3(atan2f(d.x, d.z)) - rotY);
        return (a > -0x1FFE && a < 0x5FFA) ? ANIM_GET_IN_L : ANIM_GET_IN_R;
    }

    virtual void begin(Lara *lara) {
        flags3 = velocity = fall = gradient = stopDelay = 0;
        if (!hasSave)
            game->playTrack(TRACK_TR3_MINECART);
        hasSave = false;
    }

    virtual void dismount() {
        stopSounds();
        Ride::dismount();
    }

    void stopSounds() {
        Sound::stop(SND_TR3_CART_TRACK);
        Sound::stop(SND_TR3_CART_PULLEY);
        Sound::stop(SND_TR3_CART_BRAKE);
    }

    // the floor (relative to the cart) that far away
    int probe(int ang, int dist) {
        Pos p = { x + ((dist * tsin(ang)) >> 14), y - CART_HEIGHT, z + ((dist * tcos(ang)) >> 14) };
        int16 room = getRoomIndex();
        int h = getHeight(room, p);
        return h == KAYAK_NO_HEIGHT ? h : h - y;
    }

    // the floor under a point of the cart
    int testHeight(int px, int pz) {
        int s = tsin(rotY), c = tcos(rotY);
        Pos p;
        p.x = x + ((px * c + pz * s) >> 14);
        p.y = y + ((px * tsin(rotZ)) >> 14) - ((pz * tsin(rotX)) >> 14);
        p.z = z + ((pz * c - px * s) >> 14);
        int16 room = getRoomIndex();
        return getHeight(room, p);
    }

    bool canGetOut(int side) {
        int a = rotY + (side < 0 ? 0x4000 : -0x4000);
        vec3 p(float(x - ((330 * tsin(a)) >> 14)), float(y), float(z - ((330 * tcos(a)) >> 14)));
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), p, info);
        if (abs(info.slantX) > 2 || abs(info.slantZ) > 2 || info.floor == float(KAYAK_NO_HEIGHT))
            return false;
        return info.ceiling - y <= -CART_HEIGHT && info.floor - info.ceiling >= CART_HEIGHT;
    }

    void getOut(Lara *lara, int side) {
        vec3 p = lara->getJoint(0) * vec3(0.0f, 640.0f, 0.0f);
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), vec3(p.x, float(y) - 256.0f, p.z), info);
        if (fabsf(info.floor - p.y) < 256.0f)
            p.y = info.floor;
        lara->leaveRide(p, angle.y + (side < 0 ? PI * 0.5f : -PI * 0.5f), Lara::ANIM_STAND, Character::STAND_GROUND);
    }

    void kill(Lara *lara) {
        lara->hit(LARA_MAX_HEALTH + 1, this);
    }

    // what she does while it rolls, whichever way she leans
    bool rideInput(Lara *lara, uint32 input) {
        if (input & Character::ACTION)
            lara->animation.setState(STATE_STRIKE);
        else if (input & Character::DUCK)
            lara->animation.setState(STATE_DUCK);
        else if (input & Character::JUMP)
            lara->animation.setState(STATE_BRAKE);
        else
            return false;
        return true;
    }

    void userInput(Lara *lara) {
        Animation &anim = lara->animation;
        uint32 input = lara->input;

        switch (anim.state) {
            case STATE_GET_IN :
                if (animIndex == ANIM_TAKE_TOOL && passed(20))
                    flags3 |= FLAG_TOOL;
                break;

            case STATE_GET_OUT :
                if (animIndex == ANIM_STAND_UP && passed(20))
                    flags3 &= ~FLAG_TOOL;
                anim.setState((flags3 & FLAG_OUT_R) ? STATE_OUT_R : STATE_OUT_L);
                break;

            case STATE_OUT_L :
                if (animIndex == ANIM_GET_OUT_L && passed(89))
                    getOut(lara, -1);
                break;

            case STATE_OUT_R :
                if (animIndex == ANIM_GET_OUT_R && passed(89))
                    getOut(lara, 1);
                break;

            case STATE_STILL : {
                if (!(flags3 & FLAG_MOVING)) {
                    game->playSound(SND_TR3_CART_START, pos, Sound::PAN);
                    stopDelay = 64;
                    flags3   |= FLAG_MOVING;
                }
                int  id   = lara->camera->cameraIndex;
                bool roll = Input::state[id][cRoll] || (input & (Character::FORTH | Character::BACK)) == (Character::FORTH | Character::BACK);
                if (roll && (flags3 & FLAG_END)) { // getInput drops the arrows for the roll key
                    bool left  = (input & Character::LEFT)  || Input::state[id][cLeft];
                    bool right = (input & Character::RIGHT) || Input::state[id][cRight];
                    if (left && canGetOut(-1)) {
                        anim.setState(STATE_GET_OUT);
                        flags3 &= ~FLAG_OUT_R;
                        break;
                    } else if (right && canGetOut(1)) {
                        anim.setState(STATE_GET_OUT);
                        flags3 |= FLAG_OUT_R;
                        break;
                    }
                }
                if (input & Character::DUCK)
                    anim.setState(STATE_DUCK);
                else if (velocity > 32)
                    anim.setState(STATE_RIDE);
                break;
            }

            case STATE_DUCK :
                if (input & Character::ACTION)
                    anim.setState(STATE_STRIKE);
                else if (input & Character::JUMP)
                    anim.setState(STATE_BRAKE);
                else if (!(input & Character::DUCK))
                    anim.setState(STATE_STILL);
                break;

            case STATE_RIDE :
                if (rideInput(lara, input))
                    break;
                if (velocity == 32 || (flags3 & FLAG_END))
                    anim.setState(STATE_STILL);
                else if (gradient < -128)
                    anim.setState(STATE_UPHILL);
                else if (gradient > 128)
                    anim.setState(STATE_DOWNHILL);
                else if (input & Character::LEFT)
                    anim.setState(STATE_LEAN_L);
                else if (input & Character::RIGHT)
                    anim.setState(STATE_LEAN_R);
                break;

            case STATE_LEAN_R :
                if (!(input & Character::RIGHT))
                    anim.setState(STATE_RIDE);
                else
                    rideInput(lara, input);
                break;

            case STATE_LEAN_L :
                if (!(input & Character::LEFT))
                    anim.setState(STATE_RIDE);
                else
                    rideInput(lara, input);
                break;

            case STATE_BRAKE :
                anim.setState(STATE_BRAKING);
                break;

            case STATE_UPHILL :
                if (!rideInput(lara, input) && gradient > -128)
                    anim.setState(STATE_RIDE);
                break;

            case STATE_DOWNHILL :
                if (!rideInput(lara, input) && gradient < 128)
                    anim.setState(STATE_RIDE);
                break;

            case STATE_TIPPED : { // it slides on over an open floor
                int h = probe(rotY, 512);
                if (h > -256 && h < 256) {
                    if (!(ticks & 7))
                        game->playSound(SND_TR3_QUAD_FRONT, pos, Sound::PAN);
                    x += (128 * tsin(rotY)) >> 14;
                    z += (128 * tcos(rotY)) >> 14;
                } else if (animIndex == ANIM_TIPPED && !(flags3 & FLAG_DEAD)) {
                    flags3 |= FLAG_DEAD;
                    kill(lara);
                }
                break;
            }

            case STATE_HEAD :
                if (lara->health <= 0.0f && passed(28)) {
                    flags3   = (flags3 & ~FLAG_MOVING) | FLAG_DEAD;
                    speed    = 0;
                    velocity = 0;
                }
                break;

            case STATE_STRIKE :
                anim.setState(STATE_RIDE);
                break;

            case STATE_BRAKING :
                if ((input & Character::DUCK) || !(input & Character::JUMP) || (flags3 & FLAG_END)) {
                    anim.setState((input & Character::DUCK) ? STATE_DUCK : STATE_RIDE);
                    Sound::stop(SND_TR3_CART_BRAKE);
                } else {
                    velocity -= CART_BRAKE;
                    game->playSound(SND_TR3_CART_BRAKE, pos, Sound::PAN);
                }
                break;
        }
    }

    void crash(Lara *lara, int anim, int keepMask) {
        lara->animation.setAnim(anim);
        flags3   = (flags3 & keepMask) | FLAG_CRASH | FLAG_END;
        speed    = 0;
        velocity = 0;
        stopSounds();
    }

    // a beam over the rails or something standing by them
    bool hitsStatic() {
        Box box(vec3(float(x) - 100.0f, float(y) - 768.0f, float(z) - 100.0f), vec3(float(x) + 100.0f, float(y), float(z) + 100.0f));
        const TR::Room &room = getRoom();
        for (int i = -1; i < room.portalsCount; i++) {
            const TR::Room &r = i < 0 ? room : level->rooms[room.portals[i].roomIndex];
            for (int j = 0; j < r.meshesCount; j++) {
                TR::Room::Mesh &m  = r.meshes[j];
                TR::StaticMesh &sm = level->staticMeshes[m.meshIndex];
                if (!sm.isCollider())
                    continue;
                Box meshBox;
                sm.getBox(true, m.rotation, meshBox);
                meshBox.translate(vec3(float(m.x), float(m.y), float(m.z)));
                if (box.intersect(meshBox))
                    return true;
            }
        }
        return false;
    }

    // it runs over the creatures, the tool gets at the levers of the points
    void hitItems(Lara *lara) {
        for (int i = 0; i < level->entitiesCount; i++) {
            const TR::Entity &e = level->entities[i];
            Controller *c = (Controller*)e.controller;
            bool lever = e.type == TR::Entity::ANIMATING_2;
            if (!c || c->flags.invisible || !(lever || e.isEnemy()))
                continue;
            vec3 d = pos - c->pos;
            if (fabsf(d.x) >= 2048.0f || fabsf(d.y) >= 2048.0f || fabsf(d.z) >= 2048.0f || !isNearRoom(getRoomIndex(), c->getRoomIndex()))
                continue;

            Box box  = c->getBoundingBoxLocal();
            Box hull = getBoundingBoxLocal();
            if (d.y + hull.max.y <= box.min.y || d.y + hull.min.y >= box.max.y)
                continue;
            vec3 p = d.rotateY(c->angle.y);
            if (p.x < box.min.x - 256.0f || p.x > box.max.x + 256.0f || p.z < box.min.z - 256.0f || p.z > box.max.z + 256.0f)
                continue;

            if (lever) {
                int f = lara->animation.frameIndex;
                if (c->animation.index == 0 && c->animation.frameIndex == 0 && !c->flags.unused && lara->animation.index == ANIM_STRIKE && f >= 12 && f <= 22) {
                    game->playSound(SND_TR3_SPANNER, c->pos, Sound::PAN);
                    c->flags.unused = 1; // once
                    game->checkTrigger(c, true);
                }
            } else if (((Character*)c)->health > 0.0f) {
                ((Character*)c)->addBloodSpikes();
                ((Character*)c)->hit(((Character*)c)->health + 1.0f, lara);
            }
        }
    }

    void startCurve(int side) {
        // the middle of the curve, from the edge of the sector it starts at
        int q  = (uint16(rotY) >> 14) + (side < 0 ? 4 : 0);
        int x0 = x & ~1023, x1 = x | 1023, z0 = z & ~1023, z1 = z | 1023;
        int xf = (x + 4096) & ~1023, xb = (x - 4096) | 1023;
        int zf = (z + 4096) & ~1023, zb = (z - 4096) | 1023;
        switch (q) {
            case 0 : turnX = xf; turnZ = z0; break;
            case 1 : turnX = x0; turnZ = zb; break;
            case 2 : turnX = xb; turnZ = z1; break;
            case 3 : turnX = x1; turnZ = zf; break;
            case 4 : turnX = xb; turnZ = z0; break;
            case 5 : turnX = x0; turnZ = zf; break;
            case 6 : turnX = xf; turnZ = z1; break;
            case 7 : turnX = x1; turnZ = zb; break;
        }
        int a = tatan(turnZ - z, turnX - x) & 0x3FFF;
        if (q >= 4 && a)
            a = 0x4000 - a;
        turnRot = rotY;
        turnLen = a;
        flags3 |= side < 0 ? FLAG_LEFT : FLAG_RIGHT;
    }

    void move() {
        if (stopDelay)
            stopDelay--;

        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), vec3(float(x), float(y), float(z)), info);
        int turn = info.mine;

        if (turn == 3 && !stopDelay && ((x & 0x380) == 512 || (z & 0x380) == 512)) {
            if (velocity < CART_FAST) {
                flags3  |= FLAG_MOVING | FLAG_END;
                speed    = 0;
                velocity = 0;
                Sound::stop(SND_TR3_CART_TRACK);
                Sound::stop(SND_TR3_CART_PULLEY);
                return;
            }
            stopDelay = 16;
        }

        if ((turn == 1 || turn == 2) && !stopDelay && !(flags3 & (FLAG_LEFT | FLAG_RIGHT)))
            startCurve(turn == 1 ? -1 : 1);

        velocity = max(velocity, CART_SLOWEST) - 4 * gradient;
        speed    = velocity >> 8;

        bool slow = speed < 32;
        speed = max(speed, 32);
        Sound::stop(slow ? SND_TR3_CART_TRACK : SND_TR3_CART_PULLEY);
        if (fall)
            Sound::stop(slow ? SND_TR3_CART_PULLEY : SND_TR3_CART_TRACK);
        else {
            Sound::Sample *s = game->playSound(slow ? SND_TR3_CART_PULLEY : SND_TR3_CART_TRACK, pos, Sound::PAN);
            if (s && !slow)
                s->pitch = 1.0f + float(speed) / 512.0f;
        }

        if (flags3 & (FLAG_LEFT | FLAG_RIGHT)) {
            int side = (flags3 & FLAG_LEFT) ? -1 : 1;
            turnLen += 3 * speed;
            if (turnLen > 0x3FFC) {
                rotY    = int16(turnRot + side * 0x4000);
                flags3 &= ~(FLAG_LEFT | FLAG_RIGHT);
            } else {
                rotY = int16(turnRot + side * turnLen);
                x = turnX - ((side * CART_CURVE * tcos(rotY)) >> 14);
                z = turnZ + ((side * CART_CURVE * tsin(rotY)) >> 14);
            }
        } else {
            x += (speed * tsin(rotY)) >> 14;
            z += (speed * tcos(rotY)) >> 14;
        }

        int mid = testHeight(0, 0);
        if (!fall) {
            gradient = mid - testHeight(0, 256);
            y = mid;
        } else if (y > mid) {
            if (fall > 0)
                game->playSound(SND_TR3_QUAD_FRONT, pos, Sound::PAN);
            y    = mid;
            fall = 0;
        } else {
            fall = min(fall + 1025, 0x3F00);
            y   += fall >> 8;
        }

        rotX = gradient << 5;
        int a = rotY & 0x3FFF;
        if (flags3 & FLAG_RIGHT)
            rotZ = -(speed * a) >> 9;
        else if (flags3 & FLAG_LEFT)
            rotZ = (speed * (0x4000 - a)) >> 9;
        else
            rotZ -= rotZ >> 3;
    }

    virtual void tick(Lara *lara) {
        ticks++;
        userInput(lara);
        hand = (flags3 & FLAG_TOOL) != 0;
        if (!driver)
            return;

        int s = lara->animation.state;
        if (s != STATE_TIPPED && s != STATE_WALL && lara->health > 0.0f)
            checkCrash(lara, s);

        if (flags3 & FLAG_MOVING)
            move();
        moveRoom();
    }

    void checkCrash(Lara *lara, int s) {
        if (rotZ > 4096 || rotZ < -4096) { // too fast for the curve
            crash(lara, ANIM_TIP, 0x4F);
            return;
        }

        int h = probe(rotY, 512);
        if (h < -512) {
            crash(lara, ANIM_WALL, ~0xB0);
            kill(lara);
            return;
        }

        if (s != STATE_DUCK && s != STATE_HEAD && hitsStatic()) {
            lara->animation.setAnim(ANIM_HEAD);
            lara->addBloodSpikes();
            lara->hit(float(max(20, 25 * (velocity >> 11))), this);
            return;
        }

        if (h > 576 && !fall)
            fall = -1024;

        hitItems(lara);
    }

    virtual void follow(Lara *lara) {
        if (lara->camera->mode != ICamera::MODE_FOLLOW || lara->animation.state == STATE_OUT_L || lara->animation.state == STATE_OUT_R)
            return;
        bool wall = lara->animation.state == STATE_WALL;
        lara->camera->setAngle(wall ? -25.0f : -45.0f, 0.0f);
        lara->camera->distance = wall ? 4096.0f : 2048.0f;
    }
};

#define SUB_SINK            128
#define SUB_SURFACE         210     // under the water it floats
#define SUB_MAX_SPEED       0x400000
#define SUB_MAX_TURN        0x1C00000
#define SUB_MAX_PITCH       0x16C0000
#define SUB_RADIUS          300
#define SUB_OXYGEN          (1.0f / 30.0f)
#define SUB_HARPOON_DAMAGE  6.0f
#define SUB_ANIM_ONWATER    114     // of Lara by herself
#define SUB_ANIM_DROWNED    124
#define SUB_ANIMS           14

struct Propeller : Ride {

    enum {
        ANIM_GET_ON_SURF    = 10,
        ANIM_DIVE           = 11,
        ANIM_GET_OFF        = 12,
        ANIM_GET_ON         = 13,
        ANIM_DEATH          = 0,
        ANIM_IDLE           = 5,
        ANIM_GET_OFF_SURF   = 9,
    };

    enum {
        STATE_DEATH     = 0,
        STATE_OFF_SURF  = 2,
        STATE_MOVE      = 4,
        STATE_IDLE      = 5,
        STATE_GET_ON    = 8,
        STATE_OFF       = 9,
    };

    enum {
        FLAG_ENGINE  = 1,
        FLAG_SURFACE = 2,
        FLAG_DIVE    = 4,
    };

    int   flags3;
    int   vel, rot, pitch;
    int   fan;
    int   reload;
    int   side;             // of the next harpoon
    int   currentX, currentZ;
    int   loose;            // harpoons of a pack she has no gun for
    Puffs puffs;
    EffectLight light, spot;

    Propeller(IGame *game, int entity) : Ride(game, entity), flags3(FLAG_SURFACE), vel(0), rot(0), pitch(0), fan(0), reload(0), side(0),
        currentX(0), currentZ(0), loose(0) {
        pos.y += getSink();
        settle();
        animation.initOverrides();
        puffs.init(level);
    }

    virtual ~Propeller() {
        lightsOff();
    }

    void lightsOff() {
        light.off(level, entity);
        spot.off(level, entity | 0x10000);
    }

    virtual float getSink() const { return float(SUB_SINK); }

    virtual void keep(int32 *value) const {
        value[0] = flags3;
        value[1] = vel;
        value[2] = rot;
        value[3] = pitch;
        value[4] = rotX;
        value[5] = (currentX & 0xFFFF) | (currentZ << 16);
        value[6] = loose;
        value[7] = driver->animation.index | (driver->animation.frameIndex << 16);
    }

    virtual void restore(const int32 *value) {
        flags3   = value[0];
        vel      = value[1];
        rot      = value[2];
        pitch    = value[3];
        rotX     = value[4];
        currentX = int16(value[5]);
        currentZ = value[5] >> 16;
        loose    = value[6];
        int anim = value[7] & 0xFFFF;
        if (anim < SUB_ANIMS)
            driver->animation.setAnim(anim, -(value[7] >> 16));
        keepLast();
    }

    virtual int getOn(Lara *lara) {
        if (lara->stand != Character::STAND_UNDERWATER && lara->stand != Character::STAND_ONWATER)
            return -1;
        vec3 d = lara->pos - vec3(float(x), float(y), float(z));
        if (fabsf(d.y + SUB_SINK) > 256.0f || d.x * d.x + d.z * d.z > float(0x40000))
            return -1;
        return lara->stand == Character::STAND_ONWATER ? ANIM_GET_ON_SURF : ANIM_GET_ON;
    }

    virtual void dismount() {
        lightsOff();
        Sound::stop(SND_TR3_SUB_LOOP);
        Ride::dismount();
        settle();
    }

    // of the water over it, or KAYAK_NO_HEIGHT out of the water
    int waterHeight() {
        vec3  v    = vec3(float(x), float(y), float(z));
        int16 room = getRoomIndex();
        level->getSector(room, v);
        TR::Room::Sector *s = level->getWaterLevelSector(room, v);
        return s ? int(level->getWaterSurface(s, v)) : KAYAK_NO_HEIGHT;
    }

    // there is room for her behind it
    bool canGetOff() {
        if (currentX || currentZ || vel)
            return false;
        int  r = (1024 * tcos(rotX)) >> 14;
        vec3 p(float(x - ((r * tsin(rotY)) >> 14)), float(y - ((1024 * tsin(rotX)) >> 14)), float(z - ((r * tcos(rotY)) >> 14)));
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), p, info);
        return info.floor != float(KAYAK_NO_HEIGHT) && p.y <= info.floor && info.floor - info.ceiling >= 256.0f && p.y >= info.ceiling;
    }

    void leave(Lara *lara, bool surface) {
        vec3 p = lara->getJoint(0).pos;
        TR::Location from, to;
        from.room = to.room = getRoomIndex();
        from.pos  = vec3(float(x), float(y), float(z));
        to.pos    = p;
        if (!trace(from, to))
            p = to.pos;
        if (surface) {
            int h = waterHeight();
            if (h != KAYAK_NO_HEIGHT)
                p.y = float(h);
            lara->leaveRide(p, angle.y, SUB_ANIM_ONWATER, Character::STAND_ONWATER);
        } else
            lara->leaveRide(p, angle.y, Lara::ANIM_UNDERWATER, Character::STAND_UNDERWATER);
    }

    void steer(uint32 input, int step) {
        if (input & Character::LEFT)
            rot -= step;
        else if (input & Character::RIGHT)
            rot += step;

        if (flags3 & FLAG_SURFACE) { // the nose comes up a bit
            if (rotX > 9100)
                rotX -= 182;
            else if (rotX < 9100)
                rotX += 182;
        } else if (input & Character::FORTH)
            pitch -= SUB_MAX_PITCH;
        else if (input & Character::BACK)
            pitch += SUB_MAX_PITCH;
    }

    static int slow(int v, int step, int limit) {
        v = v > 0 ? max(0, v - step) : min(0, v + step);
        return clamp(v, -limit, limit);
    }

    void userInput(Lara *lara) {
        Animation &anim = lara->animation;
        uint32 input = lara->input;

        switch (anim.state) {
            case STATE_DEATH :
                speed = 0;
                if (animIndex == ANIM_DEATH && passed(15)) // she drifts off it
                    lara->leaveRide(lara->getJoint(0).pos, angle.y, SUB_ANIM_DROWNED, Character::STAND_UNDERWATER);
                break;

            case STATE_OFF_SURF :
                if (animIndex == ANIM_GET_OFF_SURF && passed(51))
                    leave(lara, true);
                break;

            case STATE_MOVE :
                if (lara->health <= 0.0f) {
                    anim.setState(STATE_DEATH);
                    break;
                }
                steer(input, 0x400000);
                if (input & Character::JUMP) {
                    if ((flags3 & FLAG_SURFACE) && (input & Character::FORTH) && rotX > -2730)
                        flags3 |= FLAG_DIVE;
                    vel += 0x40000;
                } else
                    anim.setState(STATE_IDLE);
                break;

            case STATE_IDLE : {
                if (lara->health <= 0.0f) {
                    anim.setState(STATE_DEATH);
                    break;
                }
                int  id   = lara->camera->cameraIndex;
                bool roll = Input::state[id][cRoll] || (input & (Character::FORTH | Character::BACK)) == (Character::FORTH | Character::BACK);
                if (!roll)
                    steer(input, 0x200000);
                if (roll && canGetOff()) {
                    anim.setState((flags3 & FLAG_SURFACE) ? STATE_OFF_SURF : STATE_OFF);
                    flags3 &= ~FLAG_ENGINE;
                    Sound::stop(SND_TR3_SUB_LOOP);
                    game->playSound(SND_TR3_SUB_STOP, pos, Sound::PAN);
                } else if (input & Character::JUMP) {
                    if ((flags3 & FLAG_SURFACE) && (input & Character::FORTH) && rotX > -2730)
                        flags3 |= FLAG_DIVE;
                    anim.setState(STATE_MOVE);
                }
                break;
            }

            case STATE_GET_ON :
                if (animIndex == ANIM_DIVE) {
                    rotX += 182;
                    y    += 4;
                    if (passed(30))
                        game->playSound(SND_TR3_SUB_START, pos, Sound::PAN);
                    if (passed(50))
                        flags3 |= FLAG_ENGINE;
                } else if (animIndex == ANIM_GET_ON) {
                    if (passed(30))
                        game->playSound(SND_TR3_SUB_START, pos, Sound::PAN);
                    if (passed(42))
                        flags3 |= FLAG_ENGINE;
                }
                break;

            case STATE_OFF :
                if (animIndex == ANIM_GET_OFF && passed(42))
                    leave(lara, false);
                break;
        }

        if (flags3 & FLAG_DIVE) {
            if (rotX > -2730)
                rotX -= 910;
            else
                flags3 &= ~FLAG_DIVE;
        }

        vel   = slow(vel,   0x18000,  SUB_MAX_SPEED);
        rot   = slow(rot,   0x100000, SUB_MAX_TURN);
        pitch = slow(pitch, 0xB60000, SUB_MAX_PITCH);
    }

    void breathe(Lara *lara) {
        int wh = waterHeight();
        if (wh != KAYAK_NO_HEIGHT && wh - y >= -SUB_SURFACE) {
            y = wh + SUB_SURFACE;
            if (!(flags3 & FLAG_SURFACE)) {
                game->playSound(SND_TR3_BREATH, lara->pos, Sound::PAN);
                flags3 &= ~FLAG_DIVE;
            }
            flags3 |= FLAG_SURFACE;
        } else
            flags3 &= ~FLAG_SURFACE;

        if (lara->health <= 0.0f)
            return;
        if (flags3 & FLAG_SURFACE)
            lara->oxygen = min(float(LARA_MAX_OXYGEN), lara->oxygen + 10.0f * SUB_OXYGEN);
        else {
            lara->oxygen = max(0.0f, lara->oxygen - SUB_OXYGEN);
            if (lara->oxygen <= 0.0f)
                lara->hit(5.0f, this);
        }
    }

    void applyCurrent() {
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), vec3(float(x), float(y), float(z)), info);
        int tx = 0, tz = 0;
        bool flow = false;
        for (int i = 0; i < info.trigCmdCount && !flow; i++) {
            const TR::FloorData::TriggerCommand &cmd = info.trigCmd[i];
            if (cmd.action != TR::Action::FLOW || cmd.args >= level->camerasCount)
                continue;
            const TR::Camera &sink = level->cameras[cmd.args];
            vec3 d = vec3(float(sink.x - x), 0.0f, float(sink.z - z));
            float len = d.length();
            if (len > 1.0f) {
                float v = float(sink.room) * 1024.0f;
                tx = int(d.x / len * v);
                tz = int(d.z / len * v);
            }
            flow = true;
        }
        if (flow) {
            currentX += (tx - currentX) >> 4;
            currentZ += (tz - currentZ) >> 4;
        } else {
            currentX = decay(currentX);
            currentZ = decay(currentZ);
        }
        x += currentX >> 8;
        z += currentZ >> 8;
    }

    static int decay(int v) {
        int a = abs(v);
        v -= v >> (a > 16 ? 4 : (a > 8 ? 3 : 2));
        return abs(v) < 4 ? 0 : v;
    }

    void collideWalls() {
        bool back   = rotX < -0x4000 || rotX > 0x4000;
        int  height = max(200, abs((1024 * tsin(rotX)) >> 14));

        vec3 p(float(x), float(y + height / 2), float(z));
        vec3 old = p;
        Collision c(this, getRoomIndex(), p, vec3(0.0f), vec3(0.0f), float(SUB_RADIUS), normalizeAngle(float(rotY) * TR3_ANGLE + (back ? PI : 0.0f)), 0, height, height, 0xFFFFFF);
        x += int(p.x - old.x);
        z += int(p.z - old.z);

        switch (c.side) {
            case Collision::FRONT :
                vel = 0;
                break;
            case Collision::LEFT  : rotY = int16(rotY + 910); break;
            case Collision::RIGHT : rotY = int16(rotY - 910); break;
            default : ;
        }

        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), vec3(float(x), float(y), float(z)), info);
        if (info.floor < float(y + height / 2)) { // the floor turns it up
            y      = int(info.floor) - height / 2;
            pitch += SUB_MAX_PITCH;
        } else if (info.ceiling > float(y - height / 2) && !(flags3 & FLAG_SURFACE)) {
            y      = int(info.ceiling) + height / 2;
            pitch -= SUB_MAX_PITCH;
        }
    }

    bool takeHarpoon() {
        int *ammo = game->invCount(TR::Entity::HARPOON);
        if (ammo) {
            if (*ammo == UNLIMITED_AMMO)
                return true;
            if (*ammo <= 0)
                return false;
            (*ammo)--;
            return true;
        }
        if (loose <= 0) {
            int *packs = game->invCount(TR::Entity::INV_AMMO_HARPOON);
            if (!packs || *packs <= 0)
                return false;
            (*packs)--;
            loose = 3;
        }
        loose--;
        return true;
    }

    void fire(Lara *lara) {
        if (!takeHarpoon())
            return;
        vec3 p = getJoint(3) * vec3(side ? 22.0f : -22.0f, 24.0f, 230.0f);
        float ax = float(rotX) * TR3_ANGLE, ay = float(rotY) * TR3_ANGLE;
        Projectile *bolt = (Projectile*)game->addEntity(TR::Entity::HARPOON_BULLET, getRoomIndex(), p, 0);
        if (bolt) {
            bolt->launch(lara, vec3(sinf(ay) * cosf(ax), -sinf(ax), cosf(ay) * cosf(ax)), SUB_HARPOON_DAMAGE);
            bolt->speed     *= 2.0f; // of the propeller, twice as fast as the ones of the gun
            bolt->fallSpeed *= 2.0f;
        }
        game->playSound(SND_TR3_HARPOON_WATER, lara->pos, Sound::PAN);
        side ^= 1;
    }

    virtual void tick(Lara *lara) {
        userInput(lara);
        if (!driver)
            return;

        speed = vel >> 16;
        rotX  = clamp(rotX + (pitch >> 16), -14560, 14560);
        rotY  = int16(rotY + (rot >> 16));
        rotZ  = int16(rot >> 12);
        int h = (speed * tcos(rotX)) >> 14;
        x += (h * tsin(rotY)) >> 14;
        y -= (speed * tsin(rotX)) >> 14;
        z += (h * tcos(rotY)) >> 14;

        if (flags3 & FLAG_ENGINE)
            breathe(lara);
        applyCurrent();

        if ((lara->input & Character::ACTION) && (flags3 & FLAG_ENGINE) && !reload) {
            fire(lara);
            reload = 15;
        }
        if (reload)
            reload--;

        moveRoom();
        collideWalls();
        moveRoom();

        if (flags3 & FLAG_ENGINE) {
            Sound::Sample *s = game->playSound(SND_TR3_SUB_LOOP, pos, Sound::PAN);
            if (s)
                s->pitch = 1.0f + float(speed) / 256.0f;
        }
        effects();
    }

    void effects() {
        fan = int16(fan + (vel ? (vel >> 12) : 364));
        if (vel) {
            vec3 p   = getJoint(3).pos;
            float a  = float(rotY) * TR3_ANGLE + PI;
            float sp = float(abs(vel) >> 16);
            vec3  v  = vec3(sinf(a) * sp * 0.25f + randf() * 4.0f - 2.0f, 0.0f, cosf(a) * sp * 0.25f + randf() * 4.0f - 2.0f);
            float size = (sp * 0.5f + 16.0f + (rand() & 7)) * 8.0f;
            puffs.add(p + vec3(float(rand() & 15) - 8.0f, float(rand() & 15) - 8.0f, float(rand() & 15) - 8.0f), v, vec3(12.0f), vec3(48.0f), size * 0.25f, size, 20 + (rand() & 3), 0.0f, 0.12f);
            if (rand() & 1)
                game->addEntity(TR::Entity::BUBBLE, getRoomIndex(), p + vec3(float(rand() & 63) - 32.0f, 0.0f, float(rand() & 63) - 32.0f));
        }
    }

    virtual void update() {
        Ride::update();
        puffs.update();
        if (!driver)
            return;
        if (getModel()->mCount > 3) {
            static const int joint[3] = { 1, 2, 3 };
            for (int i = 0; i < 3; i++) {
                quat q = i < 2 ? quat(vec3(1.0f, 0.0f, 0.0f), float((pitch >> 13) + (i ? -rotZ : rotZ)) * TR3_ANGLE)
                               : quat(vec3(0.0f, 0.0f, 1.0f), float(fan) * TR3_ANGLE);
                animation.overrideMask &= ~(1 << joint[i]);
                animation.overrides[joint[i]] = animation.getJointRot(joint[i]) * q;
                animation.overrideMask |= 1 << joint[i];
            }
        }
        // the lamp, near it and where it falls
        vec3 color(0.9f + randf() * 0.1f);
        TR::Location from, to;
        from.pos  = getJoint(0) * vec3(0.0f, 96.0f, 256.0f);
        from.room = to.room = getRoomIndex();
        level->getSector(from.room, from.pos);
        to.pos    = getJoint(0) * vec3(0.0f, 96.0f, 16384.0f);
        light.set(level, entity, from.room, from.pos, color, 2048.0f);
        trace(from, to);
        spot.set(level, entity | 0x10000, to.room, to.pos - (to.pos - from.pos).normal() * 128.0f, color, 3072.0f);
    }

    virtual void follow(Lara *lara) {
        if (lara->camera->mode == ICamera::MODE_FOLLOW && (flags3 & FLAG_SURFACE))
            lara->camera->setAngle(-60.0f, 0.0f);
    }

    virtual bool hasPuffs() const { return puffs.count > 0; }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (type != Shader::SPRITE) {
            Ride::render(frustum, mesh, type, caustics);
            return;
        }
        mesh->dynBegin();
        puffs.render(level, mesh);
        mesh->dynEnd();
    }
};

#endif
