#ifndef H_POOL_FALLS
#define H_POOL_FALLS

#include "core.h"
#include "format.h"
#include "water_fx.h"
#include "rapids_mist.h"

// The falls of the TR3 levels that end at a pool with no waterfall item (WATERFALL) at their foot: animated faces only, so
// the original has neither mist nor waves there. At the high water quality they get those of an item, an addition of
// OpenLara. The falls with an item are left to its trigger, those of Madubu Gorge to RapidsMist.

#define POOL_FALL_RANGE     10240.0f
#define POOL_FALL_COUNT     8           // at once, the nearest ones: they share the puffs of WaterFX
#define POOL_FALL_ITEM      1024.0f     // an item that near to the foot is the one of the fall
#define POOL_FALL_OUT       96.0f       // the puffs stand off the face, it would cut them in halves
#define POOL_FALL_BRIGHT    112.0f      // the edges side by side add up
#define POOL_FALL_STEEP     0.6f
#define POOL_FALL_HEIGHT    2048.0f     // the lower ones have less mist

struct PoolFalls {

    struct Foot {
        vec3  a, b; // the edge at the water
        vec3  out;  // off the wall, 0 - a fall with water on both sides
        float size; // 0..1
        float dist;
    };

    struct Drop { // a steep face: its lower edge and the middle of its upper one
        vec3  a, b, top, normal;
    };

    Array<Foot> feet;

    static bool isPool(const TR::Level &level, const vec3 &p) {
        for (int i = 0; i < level.roomsCount; i++) {
            const TR::Room &room = level.rooms[i];
            if (!room.flags.water || room.lava || fabsf(float(room.info.yTop) - p.y) > 64.0f || isAlternate(level, i)) continue;
            int x = int(p.x) - room.info.x, z = int(p.z) - room.info.z;
            if (x < 1024 || z < 1024) continue;
            x /= 1024;
            z /= 1024;
            if (x >= room.xSectors - 1 || z >= room.zSectors - 1) continue;
            const TR::Room::Sector &s = room.sectors[x * room.zSectors + z];
            if (s.floor != TR::NO_FLOOR && s.roomAbove != TR::NO_ROOM && !level.rooms[s.roomAbove].flags.water)
                return true;
        }
        return false;
    }

    // the other state of a room of a flip map, out of the level now
    static bool isAlternate(const TR::Level &level, int index) {
        for (int i = 0; i < level.roomsCount; i++)
            if (level.rooms[i].alternateRoom == index)
                return true;
        return false;
    }

    static bool hasItem(const TR::Level &level, const vec3 &p) {
        for (int i = 0; i < level.entitiesBaseCount; i++) {
            const TR::Entity &e = level.entities[i];
            if (e.type == TR::Entity::WATERFALL && fabsf(e.x - p.x) < POOL_FALL_ITEM && fabsf(e.z - p.z) < POOL_FALL_ITEM && fabsf(e.y - p.y) < POOL_FALL_ITEM)
                return true;
        }
        return false;
    }

    void init(const TR::Level &level, const uint16 *animTexNext) {
        feet.clear();
        if (!(level.version & TR::VER_TR3) || level.getDeathTile() == TR::HIT_RAPIDS || !animTexNext)
            return;

        Array<Drop> drops;

        for (int r = 0; r < level.roomsCount; r++) {
            const TR::Room &room = level.rooms[r];
            if (room.flags.water || isAlternate(level, r)) continue;
            for (int i = 0; i < room.data.fCount; i++) {
                const TR::Face &f = room.data.faces[i];
                if (f.triangle || RapidsMist::getFrames(animTexNext, f.flags.texture) <= 3)
                    continue;
                vec3 n = RapidsMist::getNormal(room, f);
                if (fabsf(n.y) > POOL_FALL_STEEP) continue;

                vec3 p[4];
                int  low = 0;
                for (int j = 0; j < 4; j++) {
                    const short3 &v = room.data.vertices[f.vertices[j]].pos;
                    p[j] = room.getOffset() + vec3(float(v.x), float(v.y), float(v.z));
                }
                for (int j = 1; j < 4; j++)
                    if (p[j].y + p[(j + 1) % 4].y > p[low].y + p[(low + 1) % 4].y)
                        low = j;

                Drop d;
                d.a      = p[low];
                d.b      = p[(low + 1) % 4];
                d.top    = (p[(low + 2) % 4] + p[(low + 3) % 4]) * 0.5f;
                d.normal = vec3(n.x, 0.0f, n.z).normal();
                if (fabsf(d.a.y - d.b.y) < 64.0f && (d.a - d.b).length() > 256.0f)
                    drops.push(d);
            }
        }

        for (int i = 0; i < drops.length; i++) {
            const Drop &d = drops[i];
            vec3 c = (d.a + d.b) * 0.5f;
            bool front = isPool(level, c + d.normal * 64.0f);
            bool back  = isPool(level, c - d.normal * 64.0f);
            if ((!front && !back) || hasItem(level, c))
                continue;

            bool same = false; // the back of it or a layer over it
            for (int j = 0; j < feet.length && !same; j++)
                same = ((feet[j].a + feet[j].b) * 0.5f - c).length2() < SQR(64.0f);
            if (same) continue;

        // up the faces it goes on with
            vec3 top = d.top;
            for (int step = 0; step < 32; step++) {
                int next = -1;
                for (int j = 0; j < drops.length && next < 0; j++)
                    if (drops[j].top.y < top.y - 1.0f && ((drops[j].a + drops[j].b) * 0.5f - top).length2() < SQR(64.0f))
                        next = j;
                if (next < 0) break;
                top = drops[next].top;
            }

            Foot foot;
            foot.a    = d.a;
            foot.b    = d.b;
            foot.out  = front == back ? vec3(0.0f) : (front ? d.normal : -d.normal);
            foot.size = clamp((c.y - top.y) / POOL_FALL_HEIGHT, 0.0f, 1.0f);
            foot.dist = 0.0f;
            feet.push(foot);
        }
    }

// called every frame after WaterFX::update, it counts the ticks
    void update(IGame *game, WaterFX &fx, const vec3 &viewPos) {
        if (!feet.length || !fx.isActive() || !WaterFX::isHigh() || !fx.due)
            return;

        int list[POOL_FALL_COUNT], count = 0;
        for (int i = 0; i < feet.length; i++) {
            feet[i].dist = ((feet[i].a + feet[i].b) * 0.5f - viewPos).length();
            if (feet[i].dist > POOL_FALL_RANGE) continue;
            int j = min(count, POOL_FALL_COUNT - 1);
            if (count == POOL_FALL_COUNT && feet[list[j]].dist <= feet[i].dist) continue;
            for (; j > 0 && feet[list[j - 1]].dist > feet[i].dist; j--)
                list[j] = list[j - 1];
            list[j] = i;
            count = min(count + 1, POOL_FALL_COUNT);
        }

        for (int k = 0; k < fx.due; k++)
            for (int i = 0; i < count; i++) {
                const Foot &foot = feet[list[i]];
                int   f     = fx.frame - k + i;
                float scale = 0.4f + 0.6f * foot.size;
                vec3  side  = foot.b - foot.a;

                if (!(f & 3))
                    for (int j = 0; j < 4; j++) // the mist, as WaterFX::addFallMist
                        fx.addPuff(foot.a + side * ((j + 0.5f) * 0.25f + WaterFX::spread(0.03f)) + foot.out * POOL_FALL_OUT + vec3(WaterFX::spread(8.0f), WaterFX::spread(8.0f), WaterFX::spread(8.0f)), vec3(0.0f),
                                   float((rand() & 7) + 12) * 32.0f * scale, POOL_FALL_BRIGHT, (rand() & 3) + 6, true);

                if ((f & 3) == 2) // the spray
                    for (int j = 0; j < 2; j++)
                        fx.addPuff(foot.a + side * randf() + foot.out * (randf() * 96.0f), side * WaterFX::spread(0.005f) + foot.out * (6.0f + randf() * 10.0f) - vec3(0.0f, (10.0f + randf() * 16.0f) * scale, 0.0f),
                                   float((rand() & 7) + 14) * 32.0f * scale, 72.0f, (rand() & 7) + 16, true);

                if (!(f & 3)) { // the waves
                    float radius = 96.0f + randf() * 96.0f;
                    game->waterDrop(foot.a + side * randf() + foot.out * (radius * randf()), radius, (0.04f + randf() * 0.08f) * scale);
                }
            }
    }
};

#endif
