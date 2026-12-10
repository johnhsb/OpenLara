#ifndef H_SPRITE
#define H_SPRITE

#include "controller.h"

struct Sprite : Controller {

    enum {
        FRAME_ANIMATED = -1,
        FRAME_RANDOM   = -2,
    };

    bool  instant;
    int   frame, flag;
    float time;
    vec3  velocity;

    Sprite(IGame *game, int entity, bool instant = true, int frame = FRAME_ANIMATED) : Controller(game, entity), instant(instant), flag(frame), time(0), velocity(0) {
        if (frame >= 0) { // specific frame
            this->frame = frame;
        } else if (frame == FRAME_RANDOM) { // random frame
            this->frame = rand() % getSequence().sCount;
        } else if (frame == FRAME_ANIMATED) { // animated
            this->frame = 0;
        }
    }

    TR::SpriteSequence& getSequence() {
        return level->spriteSequences[-(getEntity().modelIndex + 1)];
    }

    virtual void update() {
        if (flag >= 0) return;

        bool remove = false;
        time += Core::deltaTime;

        if (flag == FRAME_ANIMATED) {
            frame = int(time * SPRITE_FPS);
            TR::SpriteSequence &seq = getSequence();
            if (instant && frame >= seq.sCount)
                remove = true;
            else
                frame %= max(seq.sCount, int16(1));
        } else
            if (instant && time >= (1.0f / SPRITE_FPS))
                remove = true;

        pos += velocity * (30.0f * Core::deltaTime);

        if (remove)
            game->removeEntity(this);
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        renderSprite(frame);
    }
};

// blood of TR3 is a spray of small flat particles, the level has no sprite for it
#define BLOOD_SPRAY_MAX   13
#define BLOOD_SPRAY_LIFE  24
#define BLOOD_SPRAY_FADE  8
#define BLOOD_SPRAY_SIZE  8.0f

struct BloodSpray : Sprite {

    struct Particle {
        vec3  pos, prev, vel;
        float gravity, sizeEnd;
    } particles[BLOOD_SPRAY_MAX];

    int   count;
    int   life;
    float tick;

    BloodSpray(IGame *game, int entity) : Sprite(game, entity, true, FRAME_ANIMATED), count(0), life(BLOOD_SPRAY_LIFE), tick(0.0f) {}

    void init() {
        float angle = (velocity.x != 0.0f || velocity.z != 0.0f) ? atan2f(velocity.x, velocity.z) : (randf() * PI * 2.0f);

        count = 6 + (rand() & 7);
        for (int i = 0; i < count; i++) {
            Particle &p = particles[i];
            float a = angle + (randf() - 0.5f) * (PI * 2.0f * 32.0f / 4096.0f);
            float d = float(rand() & 15) * 4.0f;
            p.pos     = pos + vec3(float(rand() & 31) - 16.0f, float(rand() & 31) - 16.0f, float(rand() & 31) - 16.0f);
            p.prev    = p.pos;
            p.vel     = vec3(sinf(a) * d, -float(128 + (rand() & 255)) / 32.0f, cosf(a) * d);
            p.gravity = float(31 + (rand() & 31)) / 32.0f;
            p.sizeEnd = (rand() & 1) ? BLOOD_SPRAY_SIZE : (BLOOD_SPRAY_SIZE * 0.5f);
        }
    }

    virtual void update() {
        if (!count)
            init();

        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;

            if (--life <= 0) {
                game->removeEntity(this);
                return;
            }

            for (int i = 0; i < count; i++) {
                Particle &p = particles[i];
                p.prev   = p.pos;
                p.vel.y += p.gravity;
                p.vel.x -= p.vel.x / 16.0f;
                p.vel.z -= p.vel.z / 16.0f;
                p.pos   += p.vel;
            }
        }
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (!count) return;

        float lived = float(BLOOD_SPRAY_LIFE - life) + tick;
        float left  = float(life) - tick;

        // 224, 0, 32 at the start, 192, 0, 24 later, black at the end (the sprite shader doubles the color)
        float k = min(1.0f, lived / float(BLOOD_SPRAY_FADE));
        vec3  c = vec3(112.0f, 0.0f, 16.0f).lerp(vec3(96.0f, 0.0f, 12.0f), k);
        if (left < float(BLOOD_SPRAY_FADE))
            c = c * max(0.0f, left / float(BLOOD_SPRAY_FADE));
        Color32 color(uint8(c.x), uint8(c.y), uint8(c.z), 255);

        float t = min(1.0f, lived / float(BLOOD_SPRAY_LIFE));

        for (int i = 0; i < count; i++) {
            Particle &p = particles[i];
            vec3  v = p.prev.lerp(p.pos, tick) - Core::viewPos.xyz();
            float s = BLOOD_SPRAY_SIZE + (p.sizeEnd - BLOOD_SPRAY_SIZE) * t;
            mesh->addDynFlat(short3(int16(v.x), int16(v.y), int16(v.z)), int16(max(1.0f, s)), color);
        }
    }
};

// ricochet of TR3 is a brief flash plus metallic sparks flying off the surface (the level has no ricochet sprite)
#define RICOCHET_SPARK_MAX   12
#define RICOCHET_SPARK_LIFE  16
#define RICOCHET_FLASH_LIFE  4
#define RICOCHET_SPARK_SIZE  7.0f

struct RicochetSpark : Sprite {

    struct Particle {
        vec3  pos, prev, vel;
        float gravity, size;
        int   life, lifeMax;
    } particles[RICOCHET_SPARK_MAX];

    int   count;
    int   life;
    float tick;

    RicochetSpark(IGame *game, int entity) : Sprite(game, entity, true, FRAME_ANIMATED), count(0), life(RICOCHET_SPARK_LIFE), tick(0.0f) {}

    void init() {
        vec3 dir = (velocity.length2() > EPS) ? velocity.normal() : vec3(0.0f, -0.5f, 0.0f);
        vec3 up  = fabsf(dir.y) < 0.9f ? vec3(0.0f, 1.0f, 0.0f) : vec3(1.0f, 0.0f, 0.0f);
        vec3 right = dir.cross(up).normal();
        up = right.cross(dir).normal();

        count = 8 + (rand() & 3);
        for (int i = 0; i < count; i++) {
            Particle &p = particles[i];
            float spread = 0.25f + randf() * 0.95f;
            float phi    = randf() * PI * 2.0f;
            vec3  d      = (dir + (right * cosf(phi) + up * sinf(phi)) * spread).normal();
            float spd    = 22.0f + randf() * 34.0f;

            p.pos     = pos + d * (4.0f + randf() * 12.0f);
            p.prev    = p.pos;
            p.vel     = d * spd + vec3(0.0f, -6.0f - randf() * 12.0f, 0.0f);
            p.gravity = 2.0f + randf() * 2.0f;
            p.size    = 4.0f + randf() * (RICOCHET_SPARK_SIZE - 4.0f);
            p.lifeMax = 9 + (rand() % (RICOCHET_SPARK_LIFE - 8));
            p.life    = p.lifeMax;
        }
    }

    virtual void update() {
        if (!count)
            init();

        tick += Core::deltaTime * 30.0f;
        while (tick >= 1.0f) {
            tick -= 1.0f;

            if (--life <= 0) {
                game->removeEntity(this);
                return;
            }

            for (int i = 0; i < count; i++) {
                Particle &p = particles[i];
                if (p.life <= 0)
                    continue;
                p.life--;
                p.prev   = p.pos;
                p.vel.y += p.gravity;
                p.vel.x *= 0.92f;
                p.vel.z *= 0.92f;
                p.pos   += p.vel;
            }
        }
    }

    virtual void render(Frustum *frustum, MeshBuilder *mesh, Shader::Type type, bool caustics) {
        if (!count) return;

        float lived = float(RICOCHET_SPARK_LIFE - life) + tick;

        // brief bright impact flash using the soft puff at MISC_SPRITES[0]
        if (lived < float(RICOCHET_FLASH_LIFE) && getEntity().modelIndex < 0) {
            float fk = 1.0f - lived / float(RICOCHET_FLASH_LIFE);
            vec3  fc = vec3(128.0f, 112.0f, 64.0f) * fk;
            vec3  fv = pos - Core::viewPos.xyz();
            const TR::SpriteSequence &seq = getSequence();
            mesh->addDynSpriteSized(seq.sStart, short3(int16(fv.x), int16(fv.y), int16(fv.z)), int16(24.0f + 24.0f * (1.0f - fk)), Color32(uint8(fc.x), uint8(fc.y), uint8(fc.z), 255));
        }

        for (int i = 0; i < count; i++) {
            Particle &p = particles[i];
            if (p.life <= 0)
                continue;

            float age = float(p.lifeMax - p.life) + tick;
            float k   = clamp(age / float(p.lifeMax), 0.0f, 1.0f);
            // white-yellow -> gold-orange -> dark red -> black (sprite shader doubles color, additive blend)
            vec3 c = k < 0.35f ? vec3(128.0f, 124.0f, 88.0f).lerp(vec3(128.0f, 76.0f, 16.0f), k / 0.35f)
                               : vec3(128.0f, 76.0f, 16.0f).lerp(vec3(0.0f, 0.0f, 0.0f), (k - 0.35f) / 0.65f);

            vec3 cur  = p.prev.lerp(p.pos, tick);
            vec3 tail = cur - p.vel * 0.45f;
            float s   = max(2.0f, p.size * (1.0f - k * 0.5f));

            vec3 v0 = cur - Core::viewPos.xyz();
            mesh->addDynFlat(short3(int16(v0.x), int16(v0.y), int16(v0.z)), int16(s), Color32(uint8(c.x), uint8(c.y), uint8(c.z), 255));

            vec3 v1 = tail - Core::viewPos.xyz();
            vec3 ct = c * 0.55f;
            mesh->addDynFlat(short3(int16(v1.x), int16(v1.y), int16(v1.z)), int16(max(1.0f, s * 0.7f)), Color32(uint8(ct.x), uint8(ct.y), uint8(ct.z), 255));
        }
    }
};

#endif
