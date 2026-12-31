#ifndef H_TRAPS_TR3
#define H_TRAPS_TR3

// the traps of the later levels of Tomb Raider 3 (London and Antarctica): swinging weights, the tube trains, the fire
// breathing heads

#include "creature_tr3.h"

// a trap with fire or smoke of its own, that goes 30 times a second
struct TrapTR3 : Controller {
    Puffs       puffs;
    EffectLight light;
    float       ticks;
    int         frame;

    TrapTR3(IGame *game, int entity) : Controller(game, entity), ticks(0.0f), frame(0) {
        puffs.init(level);
    }

    virtual ~TrapTR3() {
        light.off(level, entity);
    }

    virtual void tick() {}

    void updateTicks() {
        ticks += Core::deltaTime * 30.0f;
        while (ticks >= 1.0f) {
            ticks -= 1.0f;
            frame++;
            tick();
        }
    }

    Character* getLara() {
        return (Character*)game->getLara(pos);
    }

    virtual bool hasPuffs() const { return puffs.count > 0; }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (type == Shader::SPRITE)
            puffs.render(level, mesh);
        else
            Controller::render(frustum, mesh, type, caustics);
    }
};

// a weight on a chain or a box swinging (Pendulum), a trigger with a time sets the one of the City of Tinnos on fire
#define PENDULUM_TR3_DAMAGE 50.0f
#define PENDULUM_TR3_BOWL   5       // the mesh that burns

struct PendulumTR3 : TrapTR3 {
    int  touchBits;
    vec3 lastBowl;

    PendulumTR3(IGame *game, int entity) : TrapTR3(game, entity), touchBits(0), lastBowl(0.0f) {}

    virtual void touchedBy(int mask) {
        touchBits |= mask;
    }

    virtual void setTriggerTime(int time) {
        flags.unused = time != 0;
    }

    bool isBurning() const {
        return flags.unused != 0 && getEntity().type == TR::Entity::TRAP_SWING_THING;
    }

    vec3 bowl() {
        int mesh = min(PENDULUM_TR3_BOWL, getModel()->mCount - 1);
        return getJoint(mesh) * vec3(0.0f, -512.0f, 0.0f);
    }

    virtual void tick() {
        Character *lara = getLara();
        int touch = touchBits | touchLara(this, lara);
        touchBits = 0;
        if (touch && lara->health > 0.0f) {
            lara->hit(PENDULUM_TR3_DAMAGE, this);
            if (isBurning())
                Flame::catchFire(game, lara);
            else
                game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), lara->pos + vec3((randf() - 0.5f) * 128.0f, -randf() * 744.0f, (randf() - 0.5f) * 128.0f));
        }
        if (!isBurning())
            return;
        // the fire stays on the bowl
        vec3 b = bowl();
        if (lastBowl.x != 0.0f)
            for (int i = 0; i < puffs.count; i++) {
                puffs.items[i].pos  += b - lastBowl;
                puffs.items[i].prev += b - lastBowl;
            }
        lastBowl = b;
        puffs.addFire(b + vec3((randf() - 0.5f) * 32.0f, 0.0f, (randf() - 0.5f) * 32.0f), vec3((randf() - 0.5f) * 8.0f, -4.0f, (randf() - 0.5f) * 8.0f), 256.0f, 64.0f, 24 + (rand() & 7), -1.0f);
    }

    virtual void update() {
        puffs.update();
        if (!isActive()) {
            light.off(level, entity);
            return;
        }
        updateTicks();
        if (isBurning())
            light.set(level, entity, getRoomIndex(), bowl(), vec3(0.75f + randf() * 0.25f, 0.38f + randf() * 0.12f, 0.0f), 2816.0f);
        updateAnimation(true);
        updateLights();
    }
};

// a train of the tube (TrainControl): it rolls along the track and is gone at the end of it, it kills Lara
#define TRAIN_SPEED         260
#define TRAIN_LENGTH        5120
#define SND_TR3_TUBE_LOOP   148

struct SubwayTrain : TrapTR3 {
    int speed;

    SubwayTrain(IGame *game, int entity) : TrapTR3(game, entity), speed(TRAIN_SPEED) {}

    // the floor on its way, false off the track
    bool getTrack(float dist, float &floor) {
        vec3 p = pos + vec3(sinf(angle.y) * dist, -dist * sinf(angle.x), cosf(angle.y) * dist);
        int16 room = getRoomIndex();
        TR::Room::Sector *s = level->getSector(room, p);
        if (!s || s->floor == TR::NO_FLOOR)
            return false;
        floor = level->getFloor(s, p);
        return true;
    }

    void move(float t) {
        pos += vec3(sinf(angle.y), 0.0f, cosf(angle.y)) * (speed * t);
        float front, mid;
        if (!getTrack(0.0f, mid)) {
            light.off(level, entity);
            Sound::stop(SND_TR3_TUBE_LOOP);
            flags.invisible = true;
            deactivate(true);
            return;
        }
        bool ahead = getTrack(TRAIN_LENGTH, front);
        pos.y = mid - 32.0f;
        level->getSector(roomIndex, pos);
        updateRoom();
        if (ahead)
            angle.x = (mid - front) * 2.0f * TR3_ANGLE;
    }

    void hitLara() {
        Lara *lara = (Lara*)getLara();
        if (lara->health <= 0.0f || !touchLara(this, lara))
            return;
        game->playSound(TR::SND_SCREAM, lara->pos, Sound::PAN);
        Sound::stop(SND_TR3_TUBE_LOOP);
        lara->hit(lara->health, this, TR::HIT_TRAIN);
        speed = 160;
        vec3 p = lara->pos + vec3(sinf(angle.y), 0.0f, cosf(angle.y)) * 256.0f - vec3(0.0f, 512.0f, 0.0f);
        for (int i = 0; i < 15; i++)
            game->addEntity(TR::Entity::BLOOD, lara->getRoomIndex(), p + vec3(randf() - 0.5f, randf() - 0.5f, randf() - 0.5f) * 1024.0f);
        // the view from ahead of the train
        TR::Location eye;
        eye.room = getRoomIndex();
        eye.pos  = pos + vec3(sinf(angle.y) * 8192.0f, -512.0f, cosf(angle.y) * 8192.0f);
        TR::Room::Sector *s = level->getSector(eye.room, eye.pos);
        if (s) {
            eye.pos.y = level->getFloor(s, eye.pos) - 64.0f;
            lara->camera->holdView(eye);
        }
    }

    virtual void tick() {
        if (speed == TRAIN_SPEED)
            hitLara();
        else
            speed = max(0, speed - 48);
    }

    virtual void update() {
        if (!isActive())
            return;
        updateTicks();
        move(Core::deltaTime * 30.0f);
        if (flags.invisible)
            return;
        vec3 lamp = pos + vec3(sinf(angle.y), 0.0f, cosf(angle.y)) * 3072.0f;
        light.set(level, entity, getRoomIndex(), lamp, vec3(1.0f), 4096.0f);
        if (speed == TRAIN_SPEED)
            game->playSound(SND_TR3_TUBE_LOOP, pos, Sound::PAN);
        updateAnimation(true);
        updateLights();
    }
};

// a stone head of the City of Tinnos (ControlFireHead): it rears up and blows fire for the loops its trigger gives it
#define FIREHEAD_MOUTH      7
#define FIREHEAD_RANGE      2048
#define SND_TR3_FLAMES      204

struct FireHead : TrapTR3 {

    enum { STATE_STILL, STATE_REAR, STATE_BLOW };

    int  time, loops, speed, range, lastFrame;
    bool stopping;

    FireHead(IGame *game, int entity) : TrapTR3(game, entity), time(0), loops(0), speed(0), range(0), lastFrame(0), stopping(false) {
        animation.setAnim(1);
    }

    virtual void setSaveData(const SaveEntity &data) {
        TrapTR3::setSaveData(data);
        if (data.extraSize >= sizeof(data.extra.monkey))
            time = data.extra.monkey.held;
        loops    = time;
        speed    = range = lastFrame = 0;
        stopping = false;
    }

    virtual bool getSaveData(SaveEntity &data) {
        TrapTR3::getSaveData(data);
        data.extraSize = sizeof(data.extra.monkey);
        memset(&data.extra.monkey, 0, sizeof(data.extra.monkey));
        data.extra.monkey.held = uint16(time);
        return true;
    }

    virtual void setTriggerTime(int time) {
        this->time = time;
    }

    virtual void tick() {
        if (animation.state != STATE_BLOW)
            return;
        vec3 mouth = getJoint(FIREHEAD_MOUTH).pos;
        if (stopping) {
            speed = max(0, speed - 64);
            range = max(0, range - 32);
        } else {
            speed = min(2048, speed + 64);
            range = min(FIREHEAD_RANGE, range + 32);
        }
        if (loops > 0)
            loops--;

        vec3 dir = vec3(sinf(angle.y + PIH), 0.0f, cosf(angle.y + PIH));
        if (frame & 4) {
            vec3 v = dir * (speed * (0.875f + randf() * 0.125f) / 16.0f) + vec3((randf() - 0.5f) * 4.0f, 1.0f, (randf() - 0.5f) * 4.0f);
            puffs.add(mouth + vec3(randf() - 0.5f, randf() - 0.5f, randf() - 0.5f) * 32.0f, v, vec3(96.0f, 112.0f, 255.0f), vec3(255.0f, 160.0f, 32.0f),
                      speed / 24.0f + 16.0f, speed / 6.0f + 32.0f, 28 + (rand() & 7), -0.4f, 1.0f / 16.0f);
        }

        Character *lara = getLara();
        if (lara->burn || lara->health <= 0.0f)
            return;
        vec3  d     = lara->pos - mouth;
        float along = d.x * dir.x + d.z * dir.z;
        float side  = d.x * dir.z - d.z * dir.x;
        if (along > 0.0f && along < range && fabsf(side) < 512.0f && lara->pos.y > pos.y - 1024.0f && lara->pos.y < pos.y + 256.0f)
            Flame::catchFire(game, lara);
    }

    virtual void update() {
        puffs.update();
        if (!isActive()) {
            light.off(level, entity);
            return;
        }
        if (animation.state == STATE_STILL)
            animation.setState(STATE_REAR);
        else {
            vec3 color = vec3(0.75f + randf() * 0.25f, 0.38f + randf() * 0.12f, 0.0f);
            if (animation.state == STATE_REAR) {
                loops    = time;
                speed    = range = 0;
                stopping = false;
                lastFrame = 0;
                light.set(level, entity, getRoomIndex(), getJoint(FIREHEAD_MOUTH) * vec3(0.0f, 128.0f, 0.0f), color, 2048.0f);
            } else {
                if (!stopping)
                    game->playSound(SND_TR3_FLAMES, pos, Sound::PAN);
                if (!loops && animation.frameIndex < lastFrame) // a loop is over
                    stopping = true;
                if (stopping)
                    animation.setState(STATE_REAR);
                lastFrame = animation.frameIndex;
                light.set(level, entity, getRoomIndex(), getJoint(FIREHEAD_MOUTH).pos, color, ((speed >> 7) + 8) * 256.0f);
            }
        }
        updateTicks();
        updateAnimation(true);
        updateLights();
    }
};

// the light going round over the machine of the City of Tinnos (ControlRotateyThing), it goes out for good
struct LightShaft : Controller {
    LightShaft(IGame *game, int entity) : Controller(game, entity) {}

    virtual void update() {
        if (isActive()) {
            updateAnimation(true);
            updateLights();
        } else {
            flags.invisible = true;
            deactivate(true);
        }
    }
};

// a man of Antarctica who bursts with gas (BoomuteControl), he only plays his death
struct GasMutant : TrapTR3 {
    Jet jet;
    int lastFrame;

    GasMutant(IGame *game, int entity) : TrapTR3(game, entity), lastFrame(-1) {}

    virtual void tick() {
        jet.step(game, this, puffs);
        int f   = animation.frameIndex;
        int end = animation.framesCount - 2;
        if (flags.state != TR::Entity::asActive || f == lastFrame || f < 1 || f > end - 8)
            return;
        lastFrame = f;
        int speed = f + 1;
        if (speed > 24) {
            speed = end - f - 8;
            speed = speed > 24 ? (randControl() & 15) + 8 : max(1, speed);
        }
        breatheMutantGas(getJoint(10), jet, speed, puffs);
    }

    virtual void update() {
        puffs.update();
        if (!isActive())
            return;
        updateTicks();
        updateAnimation(true);
        updateLights();
    }
};

// the cleaning robot of Aldwych (CleanerControl): it keeps to the left wall from one sector to the next with sparks
// at its brushes, deadly to touch; a heavy trigger or Lara under it blow its fuse
#define CLEANER_STEP        64
#define CLEANER_TURN        1024
#define CLEANER_MASK        0xFFFC
#define SND_TR3_CLEANER_FUSE 131
#define SND_TR3_CLEANER_LOOP 191

struct CleanerRobot : TrapTR3 {
    int  turning;       // to the left (-1) or to the right (1)
    int  sparks[3];
    bool sounding;      // the sample loops until it is stopped
    vec3 from, last;    // where it is at this tick and was at the one before
    int  fromYaw, lastYaw;  // 65536 in a circle

    CleanerRobot(IGame *game, int entity) : TrapTR3(game, entity), turning(1), sounding(false) {
        pos.x = float((int(pos.x) & ~1023) | 512);
        pos.z = float((int(pos.z) & ~1023) | 512);
        start();
    }

    void start() {
        fromYaw = lastYaw = int(floorf(angle.y / TR3_ANGLE + 0.5f)) & 0xFFFF;
        from = last = pos;
        memset(sparks, 0, sizeof(sparks));
    }

    bool isBroken() const { return (flags.unused & 1) != 0; }

    void blowFuse() {
        flags.unused |= 1;
        game->playSound(SND_TR3_CLEANER_FUSE, pos, Sound::PAN);
    }

    virtual bool getSaveData(SaveEntity &data) {
        vec3  p = pos;
        float a = angle.y;
        pos     = from; // on its grid, not between two ticks
        angle.y = fromYaw * TR3_ANGLE;
        flags.unused = (isBroken() ? 1 : 0) | (turning < 0 ? 2 : 0);
        TrapTR3::getSaveData(data);
        pos     = p;
        angle.y = a;
        return true;
    }

    virtual void setSaveData(const SaveEntity &data) {
        TrapTR3::setSaveData(data);
        turning = (flags.unused & 2) ? -1 : 1;
        start();
    }

    static vec3 dirOf(int yaw) {
        switch ((yaw >> 14) & 3) {
            case 0  : return vec3( 0.0f, 0.0f,  1.0f);
            case 1  : return vec3( 1.0f, 0.0f,  0.0f);
            case 2  : return vec3( 0.0f, 0.0f, -1.0f);
            default : return vec3(-1.0f, 0.0f,  0.0f);
        }
    }

    bool isFree(int yaw) {
        vec3  p    = from + dirOf(yaw) * 1024.0f;
        int16 room = getRoomIndex();
        TR::Room::Sector *s = level->getSector(room, p);
        return s && level->getFloor(s, p) == from.y && !isTaken(p);
    }

    // between two sectors both of them, from the time it is set off
    virtual bool isTaking(const vec3 &p) {
        if (flags.active != TR::ACTIVE)
            return false;
        vec3 d = dirOf(fromYaw) * 511.0f;
        return isSameSector(p, from) || (!(fromYaw & 0x3FFF) && (isSameSector(p, from + d) || isSameSector(p, from - d)));
    }

    virtual void tick() {
        vec3 p = last = from;
        int  a = lastYaw = fromYaw;

        if (a & 0x3FFF)
            a += turning * CLEANER_TURN;
        else {
            vec3 dir = dirOf(a);
            int  at  = int(dir.x != 0.0f ? p.x : p.z) & 1023;
            if (at != 512)
                p += dir * float(CLEANER_STEP);
            else {
                bool left  = isFree(a - 0x4000);
                bool ahead = isFree(a);
                if (!ahead && !left)
                    a += turning * CLEANER_TURN;
                else if (left && turning > 0) {
                    turning = -1;
                    a -= CLEANER_TURN;
                } else {
                    turning = 1;
                    p += dir * float(CLEANER_STEP);
                }
                TR::Level::FloorInfo floor;
                getFloorInfo(getRoomIndex(), from, floor);
                if (floor.trigger == TR::Level::Trigger::HEAVY && floor.trigCmdCount > 0) {
                    game->checkTrigger(this, true);
                    blowFuse();
                }
            }
        }
        from    = p;
        fromYaw = a & 0xFFFF;
        pos     = from;
        angle.y = fromYaw * TR3_ANGLE;
        updateRoom();

        Character *lara = getLara();
        if (lara->health > 0.0f && (touchLara(this, lara) & CLEANER_MASK)) {
            lara->hit(1001.0f, this, TR::HIT_ELECTRIC);
            blowFuse();
        }

        for (int i = 0; i < 3; i++)
            spark(i);
    }

    void spark(int i) {
        if (sparks[i])
            sparks[i]--;
        else if (!(randControl() & 7))
            sparks[i] = (randControl() & 7) + 4;
        else
            return;
        vec3 p = getJoint(5 + i * 4) * vec3(-160.0f, -8.0f, 16.0f);
        vec3 v = vec3(randf() - 0.5f, (randf() - 0.5f) * 0.02f, randf() - 0.5f) * 32.0f;
        puffs.add(p, v, vec3(224.0f), vec3(56.0f, 112.0f, 224.0f), 24.0f, 12.0f, 12 + (rand() & 7), 0.3f, 1.0f / 16.0f);
        float c = 0.5f + randf() * 0.5f;
        light.set(level, entity, getRoomIndex(), p, vec3(c * 0.25f, c * 0.5f, c), 2560.0f);
    }

    virtual void update() {
        puffs.update();
        if (!isActive() || isBroken()) {
            if (sounding)
                Sound::stop(SND_TR3_CLEANER_LOOP, &pos);
            sounding = false;
            light.off(level, entity);
            return;
        }
        if (!sparks[0] && !sparks[1] && !sparks[2])
            light.off(level, entity);

        updateTicks();
        pos     = last.lerp(from, ticks);
        angle.y = (lastYaw + int16(fromYaw - lastYaw) * ticks) * TR3_ANGLE;

        game->playSound(SND_TR3_CLEANER_LOOP, pos, Sound::PAN);
        sounding = true;
        updateAnimation(true);
        updateLights();
    }
};

// the earth quakes, softer and harder in turns (EarthQuake)
#define SND_TR3_EARTHQUAKE  107
#define QUAKE_SOFT          20
#define QUAKE_HARD          100

struct EarthquakeTR3 : TrapTR3 {
    int force, aim, rest;

    EarthquakeTR3(IGame *game, int entity) : TrapTR3(game, entity), force(0), aim(0), rest(0) {}

    virtual void tick() {
        if (!rest && abs(force - aim) < 16) {
            bool hard = aim == QUAKE_HARD;
            aim  = hard ? QUAKE_SOFT : QUAKE_HARD;
            rest = (randControl() & 0x7F) + (hard ? 30 : 90);
        }
        if (rest)
            rest--;
        force += ((randControl() & 7) + 2) * (force > aim ? -1 : 1);
        game->shakeCamera(force / 150.0f * (0.3f + randf() * 0.7f));
    }

    virtual void update() {
        if (!isActive()) {
            if (aim) {
                Sound::stop(SND_TR3_EARTHQUAKE, &pos); // its sample loops
                force = rest = aim = 0;
            }
            return;
        }
        if (!aim)
            aim = QUAKE_HARD;
        updateTicks();
        Sound::Sample *sample = game->playSound(SND_TR3_EARTHQUAKE, pos, Sound::UNIQUE);
        if (sample)
            sample->pitch = 1.0f + force / 256.0f;
    }
};

#endif
