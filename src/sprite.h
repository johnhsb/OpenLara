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

// TR3 blood: soft mist + varied circular crimson droplets using MISC_SPRITES puffs (no dedicated blood sprite in TR3)
#define BLOOD_SPRAY_MAX   8
#define BLOOD_SPRAY_MIST  2
#define BLOOD_SPRAY_LIFE  24
#define BLOOD_SPRAY_FADE  10

// in the water it is a red cloud lying level, that spreads for 6 seconds (TriggerUnderwaterBlood), so many at once
#define BLOOD_CLOUD_MAX   16
#define BLOOD_CLOUD_FULL  60    // frames before it starts to fade
#define BLOOD_CLOUD_LIFE  180

struct BloodSpray : Sprite {

    struct Particle {
        vec3  pos, prev, vel;
        float gravity, sizeStart, sizeEnd;
        int   life, lifeMax;
    } particles[BLOOD_SPRAY_MAX];

    struct Mist {
        vec3  pos, vel;
        float sizeStart, sizeEnd;
        int   life, lifeMax;
    } mists[BLOOD_SPRAY_MIST];

    int   count;
    int   life;
    float tick;
    bool  cloud;
    int   cloudLight, cloudSize;

    BloodSpray(IGame *game, int entity) : Sprite(game, entity, true, FRAME_ANIMATED), count(0), life(BLOOD_SPRAY_LIFE), tick(0.0f), cloud(false), cloudLight(0), cloudSize(0) {}

    virtual ~BloodSpray() {
        if (cloud)
            cloudsCount()--;
    }

    static int& cloudsCount() {
        static int value = 0;
        return value;
    }

    void initCloud() {
        count = 1;
        if (cloudsCount() >= BLOOD_CLOUD_MAX) {
            life = 0; // no more of them, gone at the next frame
            return;
        }
        cloud = true;
        cloudsCount()++;
        life       = BLOOD_CLOUD_LIFE;
        cloudLight = 240 + (rand() & 7);
        cloudSize  = rand() & 7;
        pos.x += float((rand() & 63) - 32);
        pos.z += float((rand() & 63) - 32);
    }

    void init() {
        if (getRoom().flags.water) {
            initCloud();
            return;
        }

        float angle = (velocity.x != 0.0f || velocity.z != 0.0f) ? atan2f(velocity.x, velocity.z) : (randf() * PI * 2.0f);

        for (int i = 0; i < BLOOD_SPRAY_MIST; i++) {
            Mist &m = mists[i];
            float a = angle + (randf() - 0.5f) * 1.8f;
            float s = 4.0f + randf() * 8.0f;
            m.pos       = pos + vec3((randf() - 0.5f) * 28.0f, (randf() - 0.5f) * 28.0f, (randf() - 0.5f) * 28.0f);
            m.vel       = vec3(sinf(a) * s, -3.0f - randf() * 4.0f, cosf(a) * s);
            m.sizeStart = 96.0f + randf() * 40.0f;
            m.sizeEnd   = 190.0f + randf() * 70.0f;
            m.lifeMax   = 15 + (rand() % 6);
            m.life      = m.lifeMax;
        }

        count = 5 + (rand() % (BLOOD_SPRAY_MAX - 4));
        for (int i = 0; i < count; i++) {
            Particle &p = particles[i];
            float a = angle + (randf() - 0.5f) * 1.4f;
            float d = 14.0f + randf() * 32.0f;
            p.pos       = pos + vec3((randf() - 0.5f) * 24.0f, (randf() - 0.5f) * 24.0f, (randf() - 0.5f) * 24.0f);
            p.prev      = p.pos;
            p.vel       = vec3(sinf(a) * d, -float(136 + (rand() & 223)) / 32.0f, cosf(a) * d);
            p.gravity   = float(34 + (rand() & 31)) / 32.0f;
            p.sizeStart = 46.0f + randf() * 26.0f;
            p.sizeEnd   = 20.0f + randf() * 12.0f;
            p.lifeMax   = 16 + (rand() % (BLOOD_SPRAY_LIFE - 15));
            p.life      = p.lifeMax;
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

            if (cloud) {
                cloudSize = min(cloudSize + 2, 254);
                if (life < BLOOD_CLOUD_LIFE - BLOOD_CLOUD_FULL)
                    cloudLight = max(cloudLight - 2, 0);
                continue;
            }

            for (int i = 0; i < BLOOD_SPRAY_MIST; i++) {
                Mist &m = mists[i];
                if (m.life <= 0)
                    continue;
                m.life--;
                m.vel *= 0.88f;
                m.pos += m.vel;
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
        if (!count || getEntity().modelIndex >= 0)
            return;

        const TR::SpriteSequence &seq = getSequence();
        int maxFrame = min(3, int(seq.sCount) - 1);

        if (cloud || life <= 0) {
            vec3 v = pos - Core::viewPos.xyz();
            if (cloud && fabsf(v.x) < 30000.0f && fabsf(v.y) < 30000.0f && fabsf(v.z) < 30000.0f)
                mesh->addDynSpriteFlat(seq.sStart, short3(int16(v.x), int16(v.y), int16(v.z)), int16(cloudSize * 4), Color32(cloudLight / 2, 0, 0, 255));
            return;
        }

        // soft crimson mist puff at impact center
        for (int i = 0; i < BLOOD_SPRAY_MIST; i++) {
            Mist &m = mists[i];
            if (m.life <= 0)
                continue;
            float lived = float(m.lifeMax - m.life) + tick;
            float k     = clamp(lived / float(m.lifeMax), 0.0f, 1.0f);
            float fade  = (k < 0.15f ? (k / 0.15f) : (1.0f - (k - 0.15f) / 0.85f));
            vec3  c     = vec3(64.0f, 2.0f, 4.0f) * fade;
            vec3  v     = m.pos - Core::viewPos.xyz();
            if (fabsf(v.x) > 30000.0f || fabsf(v.y) > 30000.0f || fabsf(v.z) > 30000.0f)
                continue;
            float s     = lerp(m.sizeStart, m.sizeEnd, k);
            int   f     = clamp(int(k * float(maxFrame)), 0, maxFrame);
            Color32 col(uint8(clamp(c.x, 0.0f, 255.0f)), uint8(clamp(c.y, 0.0f, 255.0f)), uint8(clamp(c.z, 0.0f, 255.0f)), 255);
            mesh->addDynSpriteSized(seq.sStart + f, short3(int16(v.x), int16(v.y), int16(v.z)), int16(max(2.0f, s)), col);
        }

        // varied circular droplets
        for (int i = 0; i < count; i++) {
            Particle &p = particles[i];
            if (p.life <= 0)
                continue;
            float lived = float(p.lifeMax - p.life) + tick;
            float left  = float(p.life) - tick;
            float k     = clamp(lived / float(p.lifeMax), 0.0f, 1.0f);
            float fade  = left < float(BLOOD_SPRAY_FADE) ? max(0.0f, left / float(BLOOD_SPRAY_FADE)) : 1.0f;

            // deep dark crimson fading out cleanly (sprite shader doubles vertex color)
            vec3 c = vec3(78.0f, 3.0f, 6.0f).lerp(vec3(42.0f, 1.0f, 3.0f), k) * fade;
            vec3 v = p.prev.lerp(p.pos, tick) - Core::viewPos.xyz();
            if (fabsf(v.x) > 30000.0f || fabsf(v.y) > 30000.0f || fabsf(v.z) > 30000.0f)
                continue;

            float s = lerp(p.sizeStart, p.sizeEnd, k);
            Color32 col(uint8(clamp(c.x, 0.0f, 255.0f)), uint8(clamp(c.y, 0.0f, 255.0f)), uint8(clamp(c.z, 0.0f, 255.0f)), 255);
            mesh->addDynSpriteSized(seq.sStart, short3(int16(v.x), int16(v.y), int16(v.z)), int16(max(2.0f, s)), col);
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
