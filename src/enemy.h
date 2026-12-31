#ifndef H_ENEMY
#define H_ENEMY

#include "character.h"
#include "objects.h"

#define STALK_BOX       (1024 * 3)
#define ESCAPE_BOX      (1024 * 5)
#define ATTACK_BOX      STALK_BOX

#define MAX_SHOT_DIST   (64 * 1024)
#define MAX_CARRIED     8       // the pickups an enemy carries

#define DOOR_GAP        32.0f   // left between a creature and a shut door, half of the door is in it
#define DOOR_BACK_SPEED 1024.0f // units a second it goes back from one

// random number of the original games, rand() goes up to 0x7FFFFFFF on some platforms
inline int randControl() {
    return rand() & 0x7FFF;
}

struct Enemy : Character {

    struct Path {
        int16       index;
        int16       count;
        uint16      *boxes;
        TR::Level   *level;

        Path(TR::Level *level, uint16 *boxes, int count) : index(0), count(count), boxes(new uint16[count]), level(level) {
            memcpy(this->boxes, boxes, count * sizeof(boxes[0]));
        }

        ~Path() {
            delete[] boxes;
        }

        bool getNextPoint(TR::Level *level, vec3 &point) {
            if (index >= count - 1)
                return false;

            TR::Box &a = level->boxes[boxes[index++]];
            TR::Box &b = level->boxes[boxes[index]];

            int minX = max(a.minX, b.minX);
            int minZ = max(a.minZ, b.minZ);
            int maxX = min(a.maxX, b.maxX);
            int maxZ = min(a.maxZ, b.maxZ);

        // the point of the overlap nearest to the center of the next box, the overlap of box rectangles may be wide
        // and a random point there could lie behind the enemy
            if (maxX - minX > 1024) { minX += 512; maxX -= 512; } else minX = maxX = (minX + maxX) / 2;
            if (maxZ - minZ > 1024) { minZ += 512; maxZ -= 512; } else minZ = maxZ = (minZ + maxZ) / 2;
            point.x = float(clamp((b.minX + b.maxX) / 2, minX, maxX));
            point.y = float((a.floor + b.floor) / 2);
            point.z = float(clamp((b.minZ + b.maxZ) / 2, minZ, maxZ));

            return true;
        }
    };

    enum AI {
        AI_FIXED, AI_RANDOM
    } ai;

    enum Mood {
        MOOD_SLEEP, MOOD_STALK, MOOD_ATTACK, MOOD_ESCAPE 
    } mood;

    bool  wound;
    int   nextState;

    uint16 targetBox;
    uint16 failBox;
    float  failTimer;
    vec3   waypoint;
    float  flyHeight;   // the height a flyer in the air heads for

    float thinkTime;

    // a detour when the way to Lara is blocked (not in the original, which runs on against the obstacle for ever):
    // running for her and getting no nearer to the point it heads for for a few seconds, it goes to another box near by
    // and tries again from there
    bool   detours;
    float  stuckCheck;   // time since the last check of the progress
    float  stuckTime;    // seconds of running without getting nearer
    vec3   stuckPoint;   // the point it heads for
    float  stuckDist;    // the nearest it got to it
    float  detourTime;   // left of the detour
    uint16 detourBox;

    bool  hasMoved;     // since the level has started, some wait on their spot
    float doorReach;    // the reach of its body while it is at a shut door
    int   touchBits;    // the meshes Lara touched since the last think
    int   touchNow;
    float length;       // dist from center to head (jaws)
    float aggression;
    int   radius;
    int   hitSound;
    int   wadeRoom;     // the room over the water it wades in

    Character *target;
    Path      *path;

    int carried[MAX_CARRIED];   // the pickups it drops when it dies (TR2+, hidden until then)
    int carriedCount;

    float targetDist;
    float targetAngle;
    bool  targetDead;
    bool  targetInView;     // target in enemy view zone
    bool  targetFromView;   // enemy in target view zone
    bool  targetCanAttack;

    Enemy(IGame *game, int entity, float health, int radius, float length, float aggression) : Character(game, entity, health), ai(AI_RANDOM), mood(MOOD_SLEEP), wound(false), nextState(0), targetBox(TR::NO_BOX), failBox(TR::NO_BOX), failTimer(0.0f), thinkTime(1.0f / 30.0f), detours(false), stuckCheck(0.0f), stuckTime(0.0f), stuckDist(+INF), detourTime(0.0f), detourBox(TR::NO_BOX), hasMoved(false), doorReach(0.0f), touchBits(0), touchNow(0), length(length), aggression(aggression), radius(radius), hitSound(-1), target(NULL), path(NULL), carriedCount(0) {
        targetDist   = +INF;
        wadeRoom     = TR::NO_ROOM;
        targetInView = targetFromView = targetCanAttack = false;
        waypoint     = pos;
        flyHeight    = pos.y;
        stuckPoint   = pos;
    }

    virtual ~Enemy() {
        delete path;
    }

    virtual bool getSaveData(SaveEntity &data) {
        Character::getSaveData(data);
        data.extraSize = sizeof(data.extra.enemy);
        data.extra.enemy.health    = health;
        data.extra.enemy.spec.mood = mood;
        data.extra.enemy.targetBox = targetBox;
        return true;
    }

    virtual void setSaveData(const SaveEntity &data) {
        Character::setSaveData(data);
        health    = data.extra.enemy.health;
        mood      = Mood(data.extra.enemy.spec.mood);
        targetBox = data.extra.enemy.targetBox;
        updateZone();
    }

    virtual bool activate() {
        return health > 0.0f && Character::activate();
    }

    virtual bool isWaterCreature() const {
        if (stand == STAND_UNDERWATER || stand == STAND_ONWATER)
            return true;
        TR::Entity::Type t = getEntity().type;
        return t == TR::Entity::ENEMY_CROCODILE_LAND  || t == TR::Entity::ENEMY_CROCODILE_WATER ||
               t == TR::Entity::ENEMY_RAT_LAND        || t == TR::Entity::ENEMY_RAT_WATER       ||
               t == TR::Entity::ENEMY_SHARK           || t == TR::Entity::ENEMY_DIVER           ||
               t == TR::Entity::ENEMY_WHALE;
    }

    virtual void updateVelocity() {
        if (stand == STAND_AIR && (!flying || health <= 0.0f))
            applyGravity(velocity.y);
        else
            velocity = getDir() * animation.getSpeed();

        if (health <= 0.0f) 
            velocity.x = velocity.z = 0.0f;
    }

    bool checkPoint(int x, int z) {
    // the box may go on behind a closed door, its sector has none then: without this test the creatures went up to the
    // door with their centre and half of the body came out of the other side
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), vec3(float(x), pos.y, float(z)), info);
        if (info.boxIndex != TR::NO_BOX && level->boxes[box].contains(x, z))
            return true;
        if (checkSector(getRoomIndex(), x, z))
            return true;

        return getWadeFloor(vec3(float(x), pos.y, float(z)), info) && checkSector(wadeRoom, x, z);
    }

    // it goes on over the corner of two sectors, too, their boxes don't overlap there (as in the original, that tests
    // the sector alone)
    virtual bool crossesCorners() { return false; }

    bool checkSector(int room, int x, int z) {
        TR::Box &a = level->boxes[box];

    // a closed door takes the box off its sector (the box itself may stay open), the body keeps out of it as the
    // centre does (as in the original, which tests the sectors at the radius of the creature)
        TR::Level::FloorInfo info;
        getFloorInfo(room, vec3(float(x), pos.y, float(z)), info);
        if (info.boxIndex == TR::NO_BOX)
            return false;

        if (crossesCorners()) {
            TR::Box &b = level->boxes[info.boxIndex];
            int d = a.floor - b.floor;
            return getZones()[info.boxIndex] == zone && !b.overlap.block && d <= stepHeight && d >= dropHeight;
        }

        bool big = getEntity().isBigEnemy();
        TR::Overlap *o = &level->overlaps[a.overlap.index];
        do {
            TR::Box &b = level->boxes[o->boxIndex];
            if (!b.contains(x, z))
                continue;
            if (big && b.overlap.blockable)
                continue;
            if (getZones()[o->boxIndex] == zone) {
                int d = a.floor - b.floor;
                if (d <= stepHeight && d >= dropHeight)
                    return true;
            }
        } while (!(o++)->end);

        return false;
    }

    void clipByBox(vec3 &pos) {
        int px = int(pos.x);
        int pz = int(pos.z);
        int nx = px;
        int nz = pz;

    // the body is kept off a bad floor at the edges of the sector it stands in, a radius away from them (as in the
    // original, Creature_Animate of TRX), it was put at the edges of its box before: a long box sent it from one end
    // to the other in a frame when its centre went a bit out of the box (the mutants of Atlantean Stronghold)
        int sx = px & ~1023;
        int sz = pz & ~1023;
        int ox = px - sx;
        int oz = pz - sz;

        bool zLow  = oz < radius;
        bool zHigh = oz > 1024 - radius;
        bool xLow  = ox < radius;
        bool xHigh = ox > 1024 - radius;

        if (zLow  && !checkPoint(px, pz - radius)) nz = sz + radius;
        if (zHigh && !checkPoint(px, pz + radius)) nz = sz + 1024 - radius;
        if (xLow  && !checkPoint(px - radius, pz)) nx = sx + radius;
        if (xHigh && !checkPoint(px + radius, pz)) nx = sx + 1024 - radius;

    // a bad floor only across the corner of the sector, the side to push it out across goes by its heading (as in the original)
        if ((zLow || zHigh) && (xLow || xHigh) && nx == px && nz == pz
            && !checkPoint(xLow ? px - radius : px + radius, zLow ? pz - radius : pz + radius)) {
            float a = normalizeAngle(angle.y + PI) - PI; // -PI..PI
            bool  b = (zLow == xLow) ? (a > -PI * 0.75f && a < PI * 0.25f) : (a > -PI * 0.25f && a < PI * 0.75f);
            if (b == zLow)
                nz = zLow ? sz + radius : sz + 1024 - radius;
            else
                nx = xLow ? sx + radius : sx + 1024 - radius;
        }

        if (px != nx) pos.x = float(nx);
        if (pz != nz) pos.z = float(nz);
    }

    // a moving creature that comes within its radius of another one moving in its room (the distance taken in all three
    // axes) keeps where it was in this frame, it neither pushes nor is pushed (as in TR1 and TR2, M_GetBaddieOverlap of
    // TRX), they wait for each other to go on where pushing them apart made them jump hundreds of units in a frame
    bool overlapsEnemy() {
        if (health <= 0.0f || velocity.length2() == 0.0f)
            return false;

        int room = getRoomIndex();
        float R2 = float(radius) * float(radius);
    // the original tests only the creatures ahead of it in the item list of its room (M_GetBaddieOverlap stops at the
    // creature itself): of two that overlap, one waits and the other goes on. Testing all of them stopped both for
    // good (two wolves of Lost Valley ran on the spot and never came to Lara). The list holds the items of a
    // level the last first, a creature waits for the ones after it
        for (Controller *c = Controller::first; c; c = c->next) {
            if (c == this || c->entity < entity || !c->getEntity().isEnemy() || c->getRoomIndex() != room)
                continue;
            if (((Character*)c)->velocity.length2() == 0.0f)
                continue;
            if ((c->pos - pos).length2() < R2)
                return true;
        }
        return false;
    }

    void collideEnemies() {
        if (getEntity().isBigEnemy())
            return;

        Controller *c = Controller::first;
        while (c) {
            if (c != this && c->getEntity().isEnemy()) {
                Enemy *enemy = (Enemy*)c;
                if (enemy->health > 0.0f) {
                    vec3 dir = vec3(enemy->pos.x - pos.x, 0.0f, enemy->pos.z - pos.z);
                    float D = dir.length2();
                    float R = float((enemy->radius + radius) / 2);
                    if (D < R * R) {
                        D = sqrtf(D);
                        pos -= dir.normal() * (R - D);
                    }
                }
            }
            c = c->next;
        }
    }

    // how far the body reaches out of its centre to a side (a unit vector) in an animation, the most of all its frames: the
    // reach of the frame shown would move it to and fro with every stride
    float animReach(TR::Animation *anim, const vec3 &side) {
        int minX = 0, maxX = 0, minZ = 0, maxZ = 0;
        int count = (anim->frameEnd - anim->frameStart) / max(1, int(anim->frameRate)) + 1;
        for (int i = 0; i < count; i++) {
            TR::AnimFrame *frame = animation.getFrame(anim, i);
            if (!frame)
                break;
            minX = min(minX, int(frame->box.minX));
            maxX = max(maxX, int(frame->box.maxX));
            minZ = min(minZ, int(frame->box.minZ));
            maxZ = max(maxZ, int(frame->box.maxZ));
        }

        float s  = sinf(angle.y);
        float c  = cosf(angle.y);
        float dx = side.x * c - side.z * s;
        float dz = side.x * s + side.z * c;
        return max(dx * minX, dx * maxX) + max(dz * minZ, dz * maxZ);
    }

    // the same in the current animation and in the ones that may follow it, it has to be back before they start
    float bodyReach(const vec3 &side) {
        TR::Animation *anim = animation;
        if (!animation.frameA || !anim)
            return 0.0f;

        float reach = animReach(anim, side);
        for (int i = 0; i < anim->scCount; i++) {
            const TR::AnimState &s = level->states[anim->scOffset + i];
            for (int j = 0; j < s.rangesCount; j++) {
                int next = level->ranges[s.rangesOffset + j].nextAnimation;
                if (next >= 0 && next < level->animsCount)
                    reach = max(reach, animReach(&level->anims[next], side));
            }
        }
        return reach;
    }

    // a creature at a shut door keeps back by the reach of its body, not by its radius alone: the arms and the legs of a
    // guard running on the spot, the head of a panther roaring there came out of the other side (not in the original, that
    // has the radius only). It goes near the door as before for the one it is after on its own side
    void keepOffDoors(const vec3 &old) {
        if (velocity.x != 0.0f || velocity.z != 0.0f)
            hasMoved = true;
        if (health <= 0.0f || !hasMoved) // the ones that never left their place stay there
            return;

        float lo[2] = { -INF, -INF }; // where the doors want it, x and z
        float hi[2] = { +INF, +INF };
        float reach = 0.0f;

        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (!e.isDoor() || !e.controller || !((Door*)e.controller)->shut)
                continue;

        // the door stands on the edge between its sector and the one in front of it
            Door *door = (Door*)e.controller;
            vec3 n     = door->getDir();
            vec3 side  = door->pos;
            vec3 edge  = door->pos - n * 512.0f;
            if ((old - edge).dot(n) < 0.0f) {
                side = side - n * 1024.0f;
                n    = -n;
            }

        // it is in the sector at the door or in the next one behind it, with the way to the door open
            vec3  d    = old - edge;
            float dist = d.dot(n);
            if (dist > 2048.0f || fabsf(d.x * n.z - d.z * n.x) > 512.0f)
                continue;
            if (pos.y < door->pos.y - 1024.0f || pos.y + getBoundingBoxLocal().min.y > door->pos.y)
                continue;
            if (target && Door::inSector(target->pos, side) && fabsf(target->pos.y - old.y) < 1024.0f)
                continue;
            if (dist > 1024.0f) {
                TR::Level::FloorInfo info;
                getFloorInfo(getRoomIndex(), vec3(side.x, pos.y, side.z), info);
                if (info.boxIndex == TR::NO_BOX || getZones()[info.boxIndex] != zone)
                    continue;
            }

            reach = max(reach, bodyReach(-n));
            float keep = max(reach, doorReach) + DOOR_GAP;
            int   axis = fabsf(n.x) > 0.5f ? 0 : 1;
            if ((axis ? n.z : n.x) > 0.0f)
                lo[axis] = max(lo[axis], (axis ? edge.z : edge.x) + keep);
            else
                hi[axis] = min(hi[axis], (axis ? edge.z : edge.x) - keep);
        }

    // the most of it while it stays there, or it would go to and fro with every change of the animation
        doorReach = reach > 0.0f ? max(reach, doorReach) : 0.0f;

        for (int axis = 0; axis < 2; axis++) {
            float was = axis ? old.z : old.x;
            float now = axis ? pos.z : pos.x;
            float to  = lo[axis] > hi[axis] ? (lo[axis] + hi[axis]) * 0.5f : clamp(now, lo[axis], hi[axis]); // between two doors
            if (to == now)
                continue;

        // no nearer at once, but back at a walk: the reach changes with the animation
            float dir  = to > now ? 1.0f : -1.0f;
            float step = DOOR_BACK_SPEED * Core::deltaTime;
            float gap  = (to - now) * dir;
            float back = (was - now) * dir;
            if (!moveBack(axis, dir, min(gap, max(0.0f, back + step))) && back > 0.0f)
                moveBack(axis, dir, min(gap, back));
        }
    }

    // on the same ground and not into the wall behind it
    bool moveBack(int axis, float dir, float dist) {
        vec3 n = axis ? vec3(0.0f, 0.0f, dir) : vec3(dir, 0.0f, 0.0f);
        vec3 p = pos + n * dist;
        vec3 b = p + n * float(radius);
        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), p, info);
        if (!canEnter(info, p) || (stand == STAND_GROUND && !flying && fabsf(info.floor - pos.y) > 256.0f) || !checkPoint(int(b.x), int(b.z)))
            return false;
        pos = p;
        return true;
    }

    virtual void updatePosition() {
        if (!flags.active) return;

        vec3 p = pos;
        updateWadeRoom();
        pos += velocity * (30.0f * Core::deltaTime);

        bool tr12 = (level->version & (TR::VER_TR1 | TR::VER_TR2)) != 0;
        if (!tr12)
            collideEnemies();

        clipByBox(pos);
        keepOffDoors(p);

        TR::Level::FloorInfo info;
        getFloorInfo(getRoomIndex(), pos, info);

    // blocked in the water, but the way goes on in the room over it
        if (!canEnter(info, pos)) {
            TR::Level::FloorInfo wadeInfo;
            if (getWadeFloor(pos, wadeInfo)) {
                int waterRoom = getRoomIndex();
                roomIndex = wadeRoom;
                if (canEnter(wadeInfo, pos))
                    info = wadeInfo;
                else
                    roomIndex = waterRoom;
            }
        }

    // blocked, slide along the wall instead of stopping dead (the corners of narrow passages)
        if (!canEnter(info, pos) && stand == STAND_GROUND) {
            vec3 slide[2] = { vec3(pos.x, pos.y, p.z), vec3(p.x, pos.y, pos.z) };
            for (int i = 0; i < 2; i++) {
                TR::Level::FloorInfo slideInfo;
                getFloorInfo(getRoomIndex(), slide[i], slideInfo);
                if (canEnter(slideInfo, slide[i])) {
                    pos  = slide[i];
                    info = slideInfo;
                    break;
                }
            }
        }

        if (stand == STAND_AIR && !flying && info.floor < pos.y) {
            stand = STAND_GROUND;
            pos.y = info.floor;
        }

        if (canEnter(info, pos)) {
            switch (stand) {
                case STAND_GROUND : {
                    float fallSpeed = 2048.0f * Core::deltaTime;
                    decrease(info.floor - pos.y, pos.y, fallSpeed);
                    break;
                }
                case STAND_AIR    : 
                    pos.y = clamp(pos.y, info.ceiling, info.floor);
                    break;
                default : ;
            }
        } else
            pos = p;

        if (tr12 && overlapsEnemy())
            pos = p;

        updateRoom();

        // Non-water creatures drown when their head (pos.y - 512) enters a water room (tomb3 box.cpp CreatureAnimation), never in TR1
        if (!(level->version & TR::VER_TR1) && health > 0.0f && !isWaterCreature()) {
            int16 headRoom = getRoomIndex();
            level->getSector(headRoom, vec3(pos.x, pos.y - 512.0f, pos.z));
            if (level->rooms[headRoom].flags.water) {
                health = 0.0f;
                dropCarried();
            }
        }
    }

    // to the edge of the sector it is about to climb onto or drop from, facing it, false if not exactly a sector away
    bool vaultTo(const vec3 &old, int shift) {
        int ox = int(old.x) / 1024;
        int oz = int(old.z) / 1024;
        int cx = int(pos.x) / 1024;
        int cz = int(pos.z) / 1024;

        if ((ox == cx) == (oz == cz))
            return false; // not exactly one sector away

        if (oz == cz) {
            if (ox < cx) {
                pos.x   = float(cx * 1024 - shift);
                angle.y = PI * 0.5f;
            } else {
                pos.x   = float(ox * 1024 + shift);
                angle.y = -PI * 0.5f;
            }
        } else {
            if (oz < cz) {
                pos.z   = float(cz * 1024 - shift);
                angle.y = 0.0f;
            } else {
                pos.z   = float(oz * 1024 + shift);
                angle.y = -PI;
            }
        }
        pos.y = old.y;
        return true;
    }

    // the box a walking creature is in: the one at its feet, but wading in shallow water (the swamps of TR3) its body is
    // out of the water room and it is on the ground over it, the boxes of a water room are zones of their own apart from
    // the ground around (the T-rex and the raptors of Crash Site wading into the swamp gave up on Lara and were shut in
    // the water);
    // a ceiling of the water half open to the room over it (split on its diagonal) is open to the body all over, it is
    // wider than the sector half: the half that was not sent the T-rex of Crash Site on along the diagonal from the
    // ground box to the water one and back, it stood still at the edge of the swamp;
    // only out of the water: on dry land the head of the T-rex reaches into the room over it, where the box is a ledge or
    // a blind corner of a zone of its own, taking that one for its own shut the T-rex in the sector (the original takes
    // the box 512 over the feet for its own)
    uint16 bodyBox(const vec3 &p, uint16 feetBox) {
        if (feetBox == TR::NO_BOX || flying || stand == STAND_UNDERWATER || stand == STAND_ONWATER)
            return feetBox;
        int16 room = getRoomIndex();
        TR::Room::Sector *s = bodySector(p, room);
        return (s && s->boxIndex != TR::NO_BOX) ? s->boxIndex : feetBox;
    }

    // the sector the top of the body is in, from the given room up out of the water
    TR::Room::Sector* bodySector(const vec3 &p, int16 &room) {
        int top = int(p.y + getBoundingBoxLocal().min.y);
        TR::Room::Sector *s = level->getSector(room, p);
        for (int i = 0; i < 8 && level->rooms[room].flags.water && s->roomAbove != TR::NO_ROOM && top < s->ceiling * 256; i++) {
            room = s->roomAbove;
            TR::Room &r = level->rooms[room];
            s = r.getSector((int(p.x) - r.info.x) / 1024, (int(p.z) - r.info.z) / 1024);
        }
        return s;
    }

    // the room over the water a walking creature wades in, NO_ROOM if it doesn't
    void updateWadeRoom() {
        wadeRoom = TR::NO_ROOM;
        if (flying || stand != STAND_GROUND || !level->rooms[getRoomIndex()].flags.water)
            return;
        int16 room = getRoomIndex();
        bodySector(pos, room);
        if (room != getRoomIndex())
            wadeRoom = room;
    }

    // the water room may end in a wall where the ground goes on in the room over it (the banks of the swamps of Crash Site,
    // the raptors ran against them for ever). The original tests the way at the top of the body, in the room over the
    // water. That one alone isn't enough here: it may end where the water goes on (under a bridge), or lie far over the
    // floor of deep water (the centaurs of TR1 got up there). So it is asked only where the water room refuses the way,
    // and only for a floor within a step; a way that was open stays open and TR1 and TR2 move as they did
    bool getWadeFloor(const vec3 &p, TR::Level::FloorInfo &info) {
        if (wadeRoom == TR::NO_ROOM)
            return false;
        getFloorInfo(wadeRoom, p, info);
        if (info.boxIndex == TR::NO_BOX)
            return false;
        float d = p.y - info.floor;
        return d <= stepHeight && d >= dropHeight && !isDoorClosed(p);
    }

    // the room over a door shut in the water may be open: the wall of the water room doesn't tell of the door
    bool isDoorClosed(const vec3 &p) {
        int16 room = getRoomIndex();
        const TR::Room::Sector *s = level->getSector(room, p);
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            if (e.isDoor() && e.controller && ((Door*)e.controller)->isBetween(pos, p, s))
                return true;
        }
        return false;
    }

    // the box of a sector split on its diagonal covers its open half too: a creature that walks on there sinks into the pit,
    // where there are no boxes, and never gets out (the lizard man of Puna ran on the spot there, and Puna waits for its death)
    bool canEnter(const TR::Level::FloorInfo &info, const vec3 &p) {
        if (info.floor == TR::NO_FLOOR * 256.0f) // a block up to the ceiling is a wall, its sector still has a box
            return false;
        if (info.boxIndex == TR::NO_BOX || (info.hole && stand == STAND_GROUND && !flying))
            return false;
        uint16 b = bodyBox(p, info.boxIndex);
        return zone == getZones()[b] && !level->boxes[b].overlap.block;
    }

    void setOverrides(bool active, int chest, int head) {
        if (active && head  > -1) {
            animation.overrides[head] = animation.getJointRot(head);
            animation.overrideMask |=  (1 << head);
        } else
            animation.overrideMask &= ~(1 << head);

        if (active && chest  > -1) {
            animation.overrides[chest] = animation.getJointRot(chest);
            animation.overrideMask |=  (1 << chest);
        } else
            animation.overrideMask &= ~(1 << chest);
    }

    bool targetIsVisible(float maxDist) {
        if (targetInView && targetDist < maxDist && target->health > 0.0f) {
            TR::Location from, to;
            from.room = getRoomIndex();
            from.pos  = pos;
            to.pos    = target->pos;

        // vertical offset to ~gun/head height
            from.pos.y -= 768.0f;
            if (target->stand != STAND_UNDERWATER && target->stand != STAND_ONWATER)
                to.pos.y -= 768.0f;

            return trace(from, to);
        }
        return false;
    }

    virtual void lookAt(Controller *target) {
        Character::lookAt(targetInView ? target : NULL);
    }

    void turn(bool tilt, float w) {
        float speed = animation.getSpeed();

        if (!target || speed == 0.0f || w == 0.0f) {
            angle.z = lerp(angle.z, 0.0f, 4.0f * Core::deltaTime);
            return;
        }

        vec3  d = waypoint - pos;
        float a = clampAngle(normalizeAngle(PIH - d.angleY() - angle.y));

        w /= 30.0f;

        float minDist = speed * PIH / w;

        if ( (a > PIH || a < -PIH) && (SQR(d.x) + SQR(d.z) < SQR(minDist)) )
            w *= 0.5f;

        a = clamp(a, -w, w);

        angle.y += a * 30.0f * Core::deltaTime;
        angle.z = lerp(angle.z, tilt ? a * 2.0f : 0.0f, 4.0f * Core::deltaTime);
    }

    int lift(float delta, float speed) {
        speed *= Core::deltaTime;
        decrease(delta, pos.y, speed);
        if (speed != 0.0f) {
            return speed < 0 ? FORTH : BACK;
        }
        return 0;
    }

    virtual void hit(float damage, Controller *enemy = NULL, TR::HitType hitType = TR::HIT_DEFAULT) {
        bool alive = health > 0.0f;
        if (hitSound > -1 && alive)
            game->playSound(hitSound, pos, Sound::PAN);
        Character::hit(damage, enemy, hitType);
        wound = true;
        if (alive && health <= 0.0f)
            dropCarried();
    };

    // a TR2 level has the pickups an enemy carries where the enemy is, they show up on the floor where it dies
    virtual void carry(Controller *pickup) {
        if (carriedCount == MAX_CARRIED)
            return;
        carried[carriedCount++] = pickup->entity;
        pickup->flags.invisible = true;
    }

    void dropCarried() {
        for (int i = 0; i < carriedCount; i++) {
            Controller *pickup = (Controller*)level->entities[carried[i]].controller;
            if (!pickup || !pickup->flags.invisible)
                continue;

            TR::Level::FloorInfo info;
            getFloorInfo(getRoomIndex(), pos, info);

            pickup->pos       = vec3(pos.x, info.floor, pos.z);
            pickup->roomIndex = getRoomIndex();
            pickup->updateRoom();
            pickup->flags.invisible = false;
        }
        carriedCount = 0;
    }

    // the bodies never touch through a closed door, so no attack hits through it
    using Controller::collide;
    int collide(Controller *controller, bool checkBoxes = true) {
        int mask = Controller::collide(controller, checkBoxes);
        if (!mask || walledFrom(controller))
            return 0;
        return mask;
    }

    virtual void touchedBy(int mask) {
        touchBits |= mask;
    }

    // the one it goes for: Lara, or for the monks of Tibet and their foes the nearest of the other side (as in the original)
    virtual Character* chooseTarget() {
        return (Character*)game->getLara(pos);
    }

    // false for an ally at peace with Lara and with no enemy around (it wanders off then)
    virtual bool hasEnemy() {
        return true;
    }

    // where it heads for and what its ranges are measured to: its target, or a thing of the level for one sent to it
    // (the markers and the pickups of the monkeys of TR3)
    virtual vec3 goalPos() {
        return target->pos;
    }

    virtual int goalBox() {
        return target->box;
    }

    // the nearest active creature of the given types, NULL for none
    Character* nearestOf(const TR::Entity::Type *types, int count) {
        Character *best = NULL;
        float bestDist = 0.0f;
        for (int i = 0; i < level->entitiesBaseCount; i++) {
            const TR::Entity &e = level->entities[i];
            bool match = false;
            for (int j = 0; j < count; j++)
                match |= e.type == types[j];
            if (!match || !e.controller || e.controller == this)
                continue;
            Character *c = (Character*)e.controller;
            if (!c->isActiveTarget())
                continue;
            float d = (c->pos - pos).length2();
            if (!best || d < bestDist) {
                best     = c;
                bestDist = d;
            }
        }
        return best;
    }

    // the meshes touching Lara, also when she was pushed off them since (an attack tests these, as in the original)
    int touching() {
        return touchNow | collide(target);
    }

    void bite(int joint, const vec3 &offset, float damage) {
        ASSERT(target);
        target->hit(damage, this);
        if (joint >= 0)
            game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), getJoint(joint) * offset);
    }

    // Lara's zone in the zone table of this enemy (it depends on how the enemy can move)
    int targetZone() {
        if (!target)
            return -1;
        int b = goalBox();
        if (b == TR::NO_BOX)
            return -1;
        return getZones()[b];
    }

    virtual Mood getMoodFixed() {
        bool inZone = zone == targetZone();

        if (mood == MOOD_SLEEP || mood == MOOD_STALK)
            return inZone ? MOOD_ATTACK : (wound ? MOOD_ESCAPE : mood);
        
        if (mood == MOOD_ATTACK)
            return inZone ? mood : MOOD_SLEEP;

        return inZone ? MOOD_ATTACK : mood;
    }

    Mood getMoodRandom() {
        bool inZone = zone == targetZone();
        bool brave  = randControl() < (mood != MOOD_ESCAPE ? 0x7800 : 0x0100) && inZone;
            
        if (mood == MOOD_SLEEP || mood == MOOD_STALK) {
            if (wound && !brave)
                return MOOD_ESCAPE;
            if (inZone) {
                int dx = abs(int(pos.x - target->pos.x));
                int dz = abs(int(pos.z - target->pos.z));
                return ((dx <= ATTACK_BOX && dz <= ATTACK_BOX) || (mood == MOOD_STALK && targetBox == TR::NO_BOX)) ? MOOD_ATTACK : MOOD_STALK;
            }
            return mood;
        }

        if (mood == MOOD_ATTACK)
            return (wound && !brave) ? MOOD_ESCAPE : (!inZone ? MOOD_SLEEP : mood);

        return brave ? MOOD_STALK : mood;
    }
    
    bool think(bool fixedLogic) {
        thinkTime += Core::deltaTime;
        if (thinkTime < 1.0f / 30.0f)
            return false;
        thinkTime -= 1.0f / 30.0f;

        touchNow  = touchBits;
        touchBits = 0;

        int zoneOld = zone;
        if (updateZone()) {
            box  = bodyBox(pos, box);
            zone = getZones()[box];
        }

        target = chooseTarget();

        bool tr2 = (level->version & (TR::VER_TR2 | TR::VER_TR3)) != 0;

        vec3 targetVec  = goalPos() - pos - getDir() * length;
        targetDist      = tr2 ? sqrtf(SQR(targetVec.x) + SQR(targetVec.z)) : targetVec.length(); // TR2 ranges are horizontal
        targetAngle     = clampAngle(atan2f(targetVec.x, targetVec.z) - angle.y);
        targetDead      = target->health <= 0;
        targetInView    = targetVec.dot(getDir()) > 0;
        targetFromView  = targetVec.dot(target->getDir()) < 0;
        targetCanAttack = targetInView && target->health > 0.0f && fabsf(targetVec.y) <= ((level->version & TR::VER_TR3) ? 512.0f : 256.0f);

        int targetBoxOld = targetBox;

        bool inZone = zone == targetZone();

        if (target->health <= 0.0f || !inZone)
            targetBox = TR::NO_BOX;

    // update mood
        if (mood != MOOD_ATTACK && targetBox != TR::NO_BOX && !checkBox(targetBox)) {
            if (!inZone)
                mood = MOOD_SLEEP;
            targetBox = TR::NO_BOX;
        }

        mood = target->health <= 0 ? MOOD_SLEEP : (ai == AI_FIXED ? getMoodFixed() : getMoodRandom());

        if (!hasEnemy()) { // an ally at peace with Lara and with no enemy around wanders off
            mood         = MOOD_SLEEP;
            targetInView = targetCanAttack = false;
            targetDist   = 0x7FFFFFFF;
        }

    // set behavior and target
        int newBox;

        switch (mood) {
            case MOOD_SLEEP :
                if (targetBox == TR::NO_BOX && checkBox(newBox = getRandomZoneBox()) && isStalkBox(newBox)) {
                    mood = MOOD_STALK;
                    gotoBox(newBox);
                }
                break;
            case MOOD_STALK :
                if ((targetBox == TR::NO_BOX || !isStalkBox(targetBox)) && checkBox(newBox = getRandomZoneBox())) {
                    if (isStalkBox(newBox))
                        gotoBox(newBox);
                    else
                        if (targetBox == TR::NO_BOX) {
                            if (!inZone)
                                mood = MOOD_SLEEP;
                            gotoBox(newBox);
                        }
                }
                break;
            case MOOD_ATTACK :
                if (randf() > aggression)
                    break;
                targetBox = TR::NO_BOX;
                break;
            case MOOD_ESCAPE :
                if (targetBox == TR::NO_BOX && checkBox(newBox = getRandomZoneBox())) {
                    if (isEscapeBox(newBox))
                        gotoBox(newBox);
                    else
                        if (inZone && isStalkBox(newBox)) {
                            mood = MOOD_STALK;
                            gotoBox(newBox);
                        }                    
                }
                break;
        }

        if (detours)
            updateDetour();

        if (targetBox == TR::NO_BOX)
            gotoBox(goalBox());

        // off its path it looks for a new one, a flyer passes the point to the next box high over the floor, where the
        // box under it may still be the one it comes from
        if (path && (path->index == 0 || this->box != path->boxes[path->index - 1]) && this->box != path->boxes[path->index]
            && !(flying && path->index >= 2 && this->box == path->boxes[path->index - 2]))
            targetBoxOld = TR::NO_BOX;

        if (zoneOld != zone)
            targetBoxOld = TR::NO_BOX;

        if (failTimer > 0.0f)
            failTimer -= thinkTime;

        // a game loaded keeps the box it heads for but not its path, it finds the path again (it ran on for the point
        // it last had, for ever when the box stayed the same, the mutants of Atlantean Stronghold)
        if (targetBoxOld != targetBox || (!path && targetBox != TR::NO_BOX)) {
            if (targetBox == failBox && failTimer > 0.0f) {
                targetBox = TR::NO_BOX;
            } else if (findPath(stepHeight, dropHeight, getEntity().isBigEnemy())) {
                failBox   = TR::NO_BOX;
                failTimer = 0.0f;
                nextWaypoint();
            } else {
                failBox   = targetBox;
                failTimer = 0.5f;
                targetBox = TR::NO_BOX;
            }
        }

        if (targetBox != TR::NO_BOX && path) {
            vec3 d = pos - waypoint;

        // the waypoint is reached when close to it or inside the box it leads to (a fast runner may circle around the point),
        // a flyer keeps its own height over the floor of the point
            bool inNext = path->index > 0 && path->index < path->count && box == path->boxes[path->index];
        // the boxes of TR3 lie over each other, the sector under it may name another box than the one of the path it
        // is in already (it would turn back for the point where the path enters that box, and circle there for ever)
            if (!inNext && (level->version & TR::VER_TR3) && path->index > 0 && path->index < path->count) {
                const TR::Box &b = level->boxes[path->boxes[path->index]];
                inNext = int(pos.x) >= int(b.minX) && int(pos.x) <= int(b.maxX) && int(pos.z) >= int(b.minZ) && int(pos.z) <= int(b.maxZ) && fabsf(pos.y - float(b.floor)) < 512.0f;
            }
            if ((fabsf(d.x) < 512 && (flying || fabsf(d.y) < 512) && fabsf(d.z) < 512) || inNext)
                nextWaypoint();
        }

        if (tr2) {
        // attacking, it heads for Lara herself every frame once on her box or the last leg of the path to it
        // (in TR3 not on the last leg: its boxes lie over each other and the straight way from the one before may cut a
        // corner it can't enter, the point where the path enters the last box comes first)
            bool lastLeg = path && path->index >= path->count - 1 && !(level->version & TR::VER_TR3);
            if (mood == MOOD_ATTACK && targetBox != TR::NO_BOX && targetBox == goalBox() && (box == targetBox || !path || lastLeg))
                waypoint = goalPos();
        // only the moment of a hit may scare it away
            wound = false;
        }

        updateFlyHeight();

        return true;
    }

    // the height a flyer heads for, as the original takes it: on its way it keeps its own height, only lifted a block
    // over the floors of the boxes it goes through, on the box of Lara it goes for her top and on a box it is only
    // sent to for a step and a half over the floor
    // (the original goes for her top on dry land only, for her feet in the water: in the water she stands in it dives
    // to her feet on the bottom, here it goes for her head out of the water; swimming on the surface her head is just
    // out of it, it goes for the surface there as in the original)
    void updateFlyHeight() {
        if (targetBox == TR::NO_BOX) {
            flyHeight = pos.y;
            return;
        }

        if (box == targetBox || !path || path->index >= path->count - 1) {
            if (targetBox == target->box) {
                flyHeight = target->pos.y;
                if (target->stand != STAND_UNDERWATER && target->stand != STAND_ONWATER)
                    flyHeight += target->getBoundingBoxLocal().min.y;
                if (!isWaterCreature() &&
                    (target->stand == STAND_WADE || target->stand == STAND_ONWATER || target->stand == STAND_UNDERWATER) &&
                    !(target->waterLevel == 0.0f && target->waterDepth == 0.0f))
                    flyHeight = min(flyHeight, target->waterLevel - 256.0f); // never dive under the water surface
            } else
                flyHeight = float(level->boxes[targetBox].floor - 384);
        } else {
            float y = pos.y;
            if (box != TR::NO_BOX)
                y = min(y, float(level->boxes[box].floor - 1024));
            for (int i = max(0, path->index - 1); i <= path->index; i++)
                y = min(y, float(level->boxes[path->boxes[i]].floor - 1024));
            flyHeight = y;
        }

        // Flying non-water creatures pull up above water/swamp rooms (tomb3 box.cpp CreatureAnimation)
        if (flying && !isWaterCreature()) {
            int16 belowRoom = getRoomIndex();
            level->getSector(belowRoom, vec3(pos.x, pos.y + 256.0f, pos.z));
            if (level->rooms[belowRoom].flags.water || level->rooms[belowRoom].flags.swamp)
                flyHeight = min(flyHeight, pos.y - 256.0f);
        }
    }

    void nextWaypoint() {
        if (!path->getNextPoint(level, waypoint))
            waypoint = goalPos();
    }

    void updateDetour() {
        const float STEP = 1.0f / 30.0f;

        if (detourTime > 0.0f) {
            detourTime -= STEP;
            if (detourTime <= 0.0f || box == detourBox || mood != MOOD_ATTACK) {
                detourTime = 0.0f;           // there, or the time is up: for Lara again
                targetBox  = TR::NO_BOX;
            } else
                targetBox  = detourBox;
            stuckTime  = 0.0f;
            stuckCheck = 0.0f;
            stuckDist  = +INF;
            return;
        }

        stuckCheck += STEP;
        if (stuckCheck < 1.0f)
            return;
        stuckCheck = 0.0f;

        float dist = sqrtf(SQR(waypoint.x - pos.x) + SQR(waypoint.z - pos.z));
        bool running = mood == MOOD_ATTACK && target && target->health > 0.0f && velocity.length2() > 0.0f && targetDist > 1024.0f;
        if (!running || waypoint != stuckPoint || dist < stuckDist - 256.0f) {
            stuckPoint = waypoint;
            stuckDist  = dist;
            stuckTime  = 0.0f;
            return;
        }

        stuckTime += 1.0f;
        if (stuckTime < 3.0f)
            return;
        stuckTime = 0.0f;

    // a box of its zone two to eight blocks away, farther from Lara than it is (it backs off), with a way to it that
    // doesn't go through the box it fails to get into (that way would only bring it back there)
        uint16 blocked = (path && path->index < path->count) ? path->boxes[path->index] : TR::NO_BOX;
        float toTarget = sqrtf(SQR(target->pos.x - pos.x) + SQR(target->pos.z - pos.z));
        for (int i = 0; i < 64; i++) {
            uint16 b = getRandomZoneBox();
            if (b == TR::NO_BOX || b == box || !checkBox(b))
                continue;
            const TR::Box &bb = level->boxes[b];
            float cx = (bb.minX + bb.maxX) * 0.5f;
            float cz = (bb.minZ + bb.maxZ) * 0.5f;
            float d = sqrtf(SQR(cx - pos.x) + SQR(cz - pos.z));
            if (d < 2048.0f || d > 8192.0f)
                continue;
            if (sqrtf(SQR(target->pos.x - cx) + SQR(target->pos.z - cz)) <= toTarget)
                continue;
            uint16 *boxes;
            int count = game->findPath(stepHeight, dropHeight, getEntity().isBigEnemy(), box, b, getZones(), &boxes);
            if (!count)
                continue;
            bool through = false;
            for (int j = 0; j < count && !through; j++)
                through = boxes[j] == blocked;
            if (through)
                continue;
            detourBox  = b;
            detourTime = 5.0f;
            targetBox  = b;
            return;
        }
    }

    uint16 getRandomZoneBox() {
        return game->getRandomBox(zone, getZones());
    }

    void gotoBox(int box) {
        targetBox = box;
    }

    bool checkBox(int box) {
        if (box == TR::NO_BOX)
            return false;
        if (zone != getZones()[box])
            return false;

        TR::Box    &b = game->getLevel()->boxes[box];
        uint16   type = getEntity().type;

        if (b.overlap.block)
            return false;

        if (type == TR::Entity::ENEMY_REX || type == TR::Entity::ENEMY_MUTANT_1 || type == TR::Entity::ENEMY_CENTAUR) {
            if (b.overlap.blockable)
                return false;
        } else
            if (b.overlap.block)
                return false;

        return int(pos.x) < int(b.minX) || int(pos.x) > int(b.maxX) || int(pos.z) < int(b.minZ) || int(pos.z) > int(b.maxZ);
    }

    bool isStalkBox(int box) {
        TR::Box    &b = game->getLevel()->boxes[box];

        int x = (b.minX + b.maxX) / 2 - int(target->pos.x);
        if (abs(x) > STALK_BOX) return false;

        int z = (b.minZ + b.maxZ) / 2 - int(target->pos.z);
        if (abs(z) > STALK_BOX) return false;

        int target_quadrant = angleQuadrant(target->angle.y, 0.0);
        int box_quadrant = z > 0 ? (x > 0 ? 2 : 1) : (x > 0 ? 3 : 0);

        if (target_quadrant == box_quadrant) return false;

        int controller_quadrant = pos.z > target->pos.z ? (pos.x > target->pos.x ? 2 : 1) : (pos.x > target->pos.x ? 3 : 0);

        if (target_quadrant == controller_quadrant && abs(target_quadrant - box_quadrant) == 2) return false;

        return true;
    }

    bool isEscapeBox(int box) {
        TR::Box    &b = game->getLevel()->boxes[box];

        int x = (b.minX + b.maxX) / 2 - int(target->pos.x);
        if (abs(x) < ESCAPE_BOX) return false;

        int z = (b.minZ + b.maxZ) / 2 - int(target->pos.z);
        if (abs(z) < ESCAPE_BOX) return false;

        return !((pos.x > target->pos.x) ^ (x > 0)) || !((pos.z > target->pos.z) ^ (z > 0));
    }

    bool findPath(int ascend, int descend, bool big) {
        delete path;
        path = NULL;

        uint16 *boxes;
        uint16 count = game->findPath(ascend, descend, big, box, targetBox, getZones(), &boxes);
        if (count) {
            path = new Path(level, boxes, count);
            return true;
        }

        return false;
    }

    void shot(TR::Entity::Type type, int joint, const vec3 &offset, float rx, float ry) {
        vec3 from = getJoint(joint) * offset;
        vec3 to   = target->getBoundingBox().center();

        Bullet *bullet = (Bullet*)game->addEntity(type, getRoomIndex(), from);
        if (bullet) {
            vec3 dir = to - from;
            vec3 ang = vec3(-atan2f(dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z)), atan2f(dir.x, dir.z), 0.0f);
            ang += vec3(rx, ry, 0.0f);
            bullet->setAngle(ang);
        }
    }

    void shot(TR::Entity::Type type, int joint, const vec3 &offset) {
        shot(type, joint, offset, (randf() * 2.0f - 1.0f) * (1.5f * DEG2RAD), (randf() * 2.0f - 1.0f) * (1.5f * DEG2RAD));
    }

    bool isVisible() {
        for (int i = 0; i < 2; i++) {
            ICamera *camera = game->getCamera(i);
            if (!camera) continue;

            TR::Location eye = camera->eye;
            TR::Location loc;
            loc.room = getRoomIndex();
            loc.box  = box;
            loc.pos  = pos;
            loc.pos.y -= 1024;

            if (trace(eye, loc))
                return true;
        }
        return false;
    }
};


#define REX_DIST_BITE       1500
#define REX_DIST_BITE_MAX   4096
#define REX_DIST_WALK       5120
#define REX_TURN_FAST       (DEG2RAD * 120)
#define REX_TURN_SLOW       (DEG2RAD * 60)
#define REX_DAMAGE          1000
#define REX_DAMAGE_WALK     1
#define REX_DAMAGE_RUN      10

struct Rex : Enemy {

    enum {
        HIT_MASK = (1 << 12) | (1 << 13),  // head
    };

    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_UNUSED,
        STATE_DEATH,
        STATE_BAWL,
        STATE_BITE,
        STATE_FATAL,
    };

    Rex(IGame *game, int entity) : Enemy(game, entity, 100, 341, (game->getLevel()->version & TR::VER_TR2) ? 1800.0f : 2000.0f, 1.0f) {
        jointChest = 10;
        jointHead  = 12;    
        nextState  = STATE_NONE;
    }

    virtual int getStateGround() {
        if (!flags.active)
            return state;

        if (!think(true))
            return state;

        if (nextState == state)
            nextState = STATE_NONE;

        if (targetDead) {
            return (state == STATE_STOP || state == STATE_WALK) ? STATE_WALK : STATE_STOP;
            if (state != STATE_STOP) return STATE_STOP;
            return STATE_WALK;
        }

        int mask = touching();
        if (mask) // any touch hurts, trampling more
            target->hit(state == STATE_RUN ? REX_DAMAGE_RUN : REX_DAMAGE_WALK, this);

        // if Lara is behind and watching Rex we need to rotate
        bool walk = targetFromView && !targetInView && mood != MOOD_ESCAPE;
        if (!walk && targetCanAttack && targetDist > REX_DIST_BITE && targetDist < REX_DIST_BITE_MAX)
            walk = true;

        switch (state) {
            case STATE_STOP : 
                if (nextState != STATE_NONE)                        return nextState;
                if (targetCanAttack && targetDist < REX_DIST_BITE)  return STATE_BITE;
                if (mood == MOOD_SLEEP || walk)                     return STATE_WALK;
                return STATE_RUN;
            case STATE_WALK :
                if (mood != MOOD_SLEEP || !walk)    return STATE_STOP;
                if (targetInView && randf() < 0.015f) {
                    nextState = STATE_BAWL;
                    return STATE_STOP;
                }
                break;
            case STATE_RUN :
                if ((targetCanAttack && targetDist < REX_DIST_WALK) || walk)
                    return STATE_STOP;
                if (targetInView && mood != MOOD_ESCAPE && randf() < 0.015f) {
                    nextState = STATE_BAWL;
                    return STATE_STOP;
                }
                if (mood == MOOD_SLEEP)
                    return STATE_STOP;
                break;
            case STATE_BITE :
                if (mask & HIT_MASK) {
                    target->hit(REX_DAMAGE, this, TR::HIT_REX);
                    return STATE_FATAL;
                }
                nextState = STATE_WALK;
                break;
        }

        return state;
    }

    virtual int getStateDeath() {
        return state == STATE_STOP ? STATE_DEATH : STATE_STOP;
    }

    virtual void updatePosition() {
        if (state == STATE_DEATH) {
            animation.overrideMask = 0;
            angle.z = 0.0f;
            return;
        }

        turn(state == STATE_RUN || state == STATE_WALK, state == STATE_RUN ? REX_TURN_FAST : REX_TURN_SLOW);

        Enemy::updatePosition();
        setOverrides(true, jointChest, jointHead);
        lookAt(target);
    }
};

#define RAPTOR_DIST_BITE        680
#define RAPTOR_DIST_ATTACK      (1024 + 512)

#define RAPTOR_TURN_FAST        (DEG2RAD * 120)
#define RAPTOR_TURN_SLOW        (DEG2RAD * 30)

struct Raptor : Enemy {

    enum {
        HIT_MASK = 0xFF7C00,  // hands and head
    };

    enum {
        ANIM_DEATH_1 = 9,
        ANIM_DEATH_2 = 10,
    };

    enum {
        STATE_NONE = -1,
        STATE_DEATH,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_ATTACK_1,
        STATE_UNUSED,
        STATE_BAWL,
        STATE_ATTACK_2,
        STATE_BITE,
    };

    Raptor(IGame *game, int entity) : Enemy(game, entity, 20, 341, 400.0f, 0.5f) {
        jointChest = -1;
        jointHead  = 21;    
        nextState  = STATE_NONE;
    }

    virtual int getStateGround() {
        if (!flags.active)
            return state;

        if (!think(true))
            return state;

        if (nextState == state)
            nextState = STATE_NONE;

        if (targetDead) {
            return (state == STATE_STOP || state == STATE_WALK) ? STATE_WALK : STATE_STOP;
            if (state != STATE_STOP) return STATE_STOP;
            return STATE_WALK;
        }

        int mask = collide(target);

        switch (state) {
            case STATE_STOP : 
                if (nextState != STATE_NONE) return nextState;
                if ((mask & HIT_MASK) || (targetCanAttack && targetDist < RAPTOR_DIST_BITE)) return STATE_BITE;
                if (targetCanAttack && targetDist < RAPTOR_DIST_ATTACK) return STATE_ATTACK_1;
                if (mood == MOOD_SLEEP) return STATE_WALK;
                return STATE_RUN;
            case STATE_WALK :
                if (nextState != STATE_NONE) return STATE_STOP;
                if (mood != MOOD_SLEEP) return STATE_STOP;
                if (targetInView && randf() < 0.01f) {
                    nextState = STATE_BAWL;
                    return STATE_STOP;
                }
                break;
            case STATE_RUN :
                if (nextState != STATE_NONE) return STATE_STOP;
                if (mask & HIT_MASK) return STATE_STOP;
                if (targetCanAttack && targetDist < RAPTOR_DIST_ATTACK)
                    return (randf() < 0.25) ? STATE_STOP : STATE_ATTACK_2;
                if (mood == MOOD_ESCAPE && targetInView) {
                    nextState = STATE_BAWL;
                    return STATE_STOP;
                }
                if (mood == MOOD_SLEEP)
                    return STATE_STOP;
                break;
            case STATE_ATTACK_1 :
            case STATE_ATTACK_2 :
            case STATE_BITE     :
                if (nextState == STATE_NONE && targetInView && (mask & HIT_MASK)) {
                    bite(22, vec3(0.0f, 66.0f, 318.0f), 100);                    
                    nextState = state == STATE_ATTACK_2 ? STATE_RUN : STATE_STOP;
                }
                break;
        }

        return state;
    }

    virtual int getStateDeath() {
        if (state == STATE_DEATH) return state;
        return animation.setAnim((rand() % 2) ? ANIM_DEATH_1 : ANIM_DEATH_2);
    }

    virtual void updatePosition() {
        if (state == STATE_DEATH) {
            animation.overrideMask = 0;
            angle.z = 0.0f;
            return;
        }

        turn(state == STATE_RUN || state == STATE_WALK, state == STATE_RUN ? RAPTOR_TURN_FAST : RAPTOR_TURN_SLOW);
        
        Enemy::updatePosition();
        setOverrides(true, jointChest, jointHead);
        lookAt(target);
    }
};

#define HUMAN_WAIT       0.01f
#define HUMAN_DIST_WALK  (1024 * 3)
#define HUMAN_DIST_SHOT  (1024 * 7)
#define HUMAN_TURN_SLOW  (DEG2RAD * 90)
#define HUMAN_TURN_FAST  (DEG2RAD * 180)

struct Human : Enemy {
    enum {
        STATE_NONE,
        STATE_STOP,
        STATE_WALK,
        STATE_RUN,
        STATE_AIM,
        STATE_DEATH,
        STATE_WAIT, // == STATE_FIRE for MrT and Cowboy
        STATE_FIRE
    };

    int jointGun;
    int animDeath;

    Human(IGame *game, int entity, float health) : Enemy(game, entity, health, 100, 0.0f, 1.0f), animDeath(-1) {
        jointGun   = 0;
        jointChest = 7;
        jointHead  = 8;
    }

    virtual void deactivate(bool removeFromList = false) {
        if (health <= 0.0f)
            onDead();
        Enemy::deactivate(removeFromList);
        getRoom().removeDynLight(entity);
    }

    virtual int getStateDeath() {
        return (animDeath == -1 || state == STATE_DEATH || state == STATE_NONE) ? STATE_DEATH : animation.setAnim(animDeath);
    }

    virtual int getStateGround() {
        if (!think(true))
            return state;
        return state;
    }

    virtual void updatePosition() {
        turn(state == STATE_RUN || state == STATE_WALK, state == STATE_RUN ? HUMAN_TURN_FAST : HUMAN_TURN_SLOW);
        
        Enemy::updatePosition();
        setOverrides(true, jointChest, jointHead);
        lookAt(target);
    }

    virtual void onDead() {}

    // TR2: from 87.5% close up down to 25% at 8 blocks, a sidestepping Lara is harder to hit (the 32-bit overflow of
    // the original is part of it)
    bool shotHitTR2() {
        const int32 range = SQR(8 * 1024);
        int32 dist2 = int32(SQR(targetDist));
        if (targetDist >= 8 * 1024)
            return false;

        vec3  d      = target->pos - pos;
        float facing = atan2f(d.x, d.z) - target->angle.y + PI;
        vec3  dir    = target->getDir();
        int32 speed  = int32((target->velocity.x * dir.x + target->velocity.z * dir.z) / 30.0f); // per frame
        int32 lead   = int32(speed * sinf(facing));

        int32 lag = int32(uint32(uint64(int64(lead) * range))) / 300;
        lag = int32(uint32(uint64(int64(dist2) + int64(int32(uint32(uint64(int64(lag) * lag)))))));
        if (lag > range)
            return false;

        int32 chance = 0x2000 + (range - dist2) / (range / 0x5000);
        return randControl() < chance;
    }

    bool doShot(float damage, const vec3 &muzzleOffset, bool forward = false) {
        game->addMuzzleFlash(this, jointGun, muzzleOffset, -1, forward);

    // hit or miss, a TR2 shot breaks the window on its way, from the chest height of the shooter to past the target
        if (level->version & TR::VER_TR2) {
            vec3 from = pos - vec3(0.0f, 768.0f, 0.0f);
            vec3 to   = target->pos - vec3(0.0f, 768.0f, 0.0f);
            vec3 dir  = vec3(to.x - from.x, 0.0f, to.z - from.z).normal();
            vec3 point;
            BreakableWindow *window = (BreakableWindow*)getShotHit(level, from, to + dir * 2048.0f, point, false);
            if (window)
                window->smash();
        }

        bool hit;
        if (level->version & TR::VER_TR2)
            hit = shotHitTR2();
        else
            hit = targetDist < HUMAN_DIST_SHOT && randf() < ((HUMAN_DIST_SHOT - targetDist) / HUMAN_DIST_SHOT - 0.25f);

        if (hit) {
            bite(-1, vec3(0.0f), target->getEntity().isLara() ? damage : damage / 10.0f); // a creature takes a tenth
            game->addEntity(TR::Entity::BLOOD, target->getRoomIndex(), target->getJoint(rand() % target->getModel()->mCount).pos);
            game->playSound(target->stand == STAND_UNDERWATER ? TR::SND_HIT_UNDERWATER : TR::SND_HIT, target->pos, Sound::PAN);
            return true;
        }

        int16 roomIndex = getRoomIndex();
        TR::Room::Sector *sector = level->getSector(roomIndex, target->pos);
        float floor = level->getFloor(sector, target->pos) - 64.0f;
        vec3 p = vec3(target->pos.x + randf() * 512.0f - 256.0f, floor, target->pos.z + randf() * 512.0f - 256.0f);

        target->addRicochet(p, true);
        return false;
    }
};

#include "enemy_tr1.h"
#include "enemy_tr2.h"
#include "enemy_tr3.h"

#endif
