#ifndef H_ANIMATION
#define H_ANIMATION

#include "utils.h"
#include "format.h"

struct Animation {
    TR::Level       *level;
    const TR::Model *model;
    TR::Animation   *anims;
    int             state;
    float           time, timeMax, delta, dir;
    int             index, prev, next;
    int             frameIndex, framePrev, framesCount;

    TR::AnimFrame   *frameA, *frameB;
    vec3            offset, jump;
    float           rot;
    bool            isEnded, isPrepareToNext;
    bool            smooth;

    quat            *overrides;   // left & right arms animation frames
    int             overrideMask;

    Animation() : level(NULL), model(NULL), anims(NULL), frameA(NULL), frameB(NULL), overrides(NULL) {}

    Animation(TR::Level *level, const TR::Model *model, bool smooth = true) : level(level), model(NULL), anims(NULL), frameA(NULL), frameB(NULL), smooth(smooth), overrides(NULL), overrideMask(0) {
        setModel(model);
    }

    ~Animation() {
        delete[] overrides;
    }
    
    void setModel(const TR::Model *model) {
        if (this->model == model) {
            overrideMask = 0;
            if (anims && index < 0)
                setAnim(0);
            return;
        }

        time = 0;
        delta = 0;
        dir = 1.0f;
        index = -1;
        prev = 0;
        next = 0;
        overrideMask = 0;

        this->model = model;
        anims = (model && model->animation < level->animsCount) ? &level->anims[model->animation] : NULL; // some models (TR2 flare flame) have no animations

        if (overrides) {
            delete[] overrides;
            overrides = NULL;
            initOverrides();
        }

        if (anims) {
            setAnim(0);
            return;
        }

        // a model with no animations (the inventory model of the prayer wheel of Barkhang in TR2) still has
        // a frame of its own to stand in, the original draws it from there
        frameA = frameB = (model && model->frame / 2 < uint32(level->frameDataSize)) ? (TR::AnimFrame*)&level->frameData[model->frame / 2] : NULL;
        isEnded = true;
        isPrepareToNext = false;
        state = frameIndex = framePrev = 0;
        framesCount = 1;
        timeMax = 0.0f;
        rot = 0.0f;
        offset = jump = vec3(0.0f);
    }

    inline operator TR::Animation* () const { return anims + index; }

    void initOverrides() {
        ASSERT(model);
        ASSERT(!overrides)
        overrides    = new quat[model->mCount];
        overrideMask = 0;
    }

    void update() {
        if (!anims) return;
        if (!isEnded) {
            time += dir * Core::deltaTime;
            isEnded = time <= 0.0f || time >= timeMax;
            time = clamp(time, 0.0f, timeMax - EPS);
        }
        updateInfo();
    }

    int setAnim(int animIndex, int animFrame = 0, bool lerpToNext = true) {
        ASSERT(model);
        if (!anims) return state = 0;
        if (animIndex < 0 || int(model->animation) + animIndex >= level->animsCount) {
            LOG("! animation out of bounds: model %d anim %d (base %d / %d)\n", int(model->type), animIndex, int(model->animation), int(level->animsCount));
            ASSERT(false);
            return state;
        }
        TR::Animation *anim = anims + animIndex;
        isEnded     = isPrepareToNext = false;
        offset      = jump = vec3(0.0f);
        prev        = index;
        index       = animIndex;
        next        = anims[index].nextAnimation - model->animation;
        dir         = 1.0f;
        int span    = max(0, anim->frameEnd - anim->frameStart);
        time        = clamp((animFrame <= 0 ? -animFrame : (animFrame - anim->frameStart)) / 30.0f, 0.0f, span / 30.0f);
        timeMax     = (span + lerpToNext) / 30.0f;
        framesCount = span + 1;
        updateInfo();
        framePrev   = frameIndex - 1;
        getCommand(anim, frameIndex, &offset, &jump, NULL);
        return state = anim->state;
    }

    void playNext() {
        if (!anims) return;
        setAnim(next, anims[index].nextFrame);
    }

    TR::AnimFrame* getFrame(TR::Animation *anim, int index) {
        int frameSize = anim->frameSize;
        if (!frameSize) {
            ASSERT(level->version & TR::VER_TR1);
            frameSize = sizeof(TR::AnimFrame) / 2 + model->mCount * 2;
        }
        uint32 offset = anim->frameOffset / 2 + uint32(max(index, 0)) * uint32(frameSize);
        if (offset >= uint32(level->frameDataSize))
            return NULL;
        return (TR::AnimFrame*)&level->frameData[offset]; // >> 1 (div 2) because frameData is array of shorts
    }

    void goEnd(bool lerpToNext = true) {
        setAnim(index, -(framesCount - 1), lerpToNext);
    }

    void updateInfo() {
        ASSERT(model);
        if (!anims) return;
        if (index < 0 || int(model->animation) + index >= level->animsCount) {
            LOG("! updateInfo out of bounds: model %d anim %d (base %d / %d)\n", int(model->type), index, int(model->animation), int(level->animsCount));
            ASSERT(false);
            return;
        }
        TR::Animation *anim = anims + index;

    //    framePrev  = frameIndex;
        frameIndex = max(0, int(time * 30.0f));

        int rate = max((int)anim->frameRate, 1);
    // get count of real frames
        int fCount = max((anim->frameEnd - anim->frameStart) / rate + 1, 1);
    // real frame index & lerp delta
        int fIndex = frameIndex / rate;
        int k = fIndex * anim->frameRate;
        delta = (time * 30.0f - k) / max(1, min((int)anim->frameRate, framesCount - k)); // min is because in some cases framesCount > realFramesCount / frameRate * frameRate

        int fIndexA =  fIndex % fCount,
            fIndexB = (fIndex + 1) % fCount;

        frameA = getFrame(anim, fIndexA);
 
        int frameNext = frameIndex + 1;
        isPrepareToNext = !fIndexB;
        if (isPrepareToNext) {
            if (anim->nextAnimation < level->animsCount) {
                frameNext  = anim->nextFrame;
                anim       = &level->anims[anim->nextAnimation];
                int nRate  = max((int)anim->frameRate, 1);
                int nCount = max((anim->frameEnd - anim->frameStart) / nRate + 1, 1);
                frameNext -= anim->frameStart;
                fIndexB    = clamp(frameNext / nRate, 0, nCount - 1);
            } else {
                isPrepareToNext = false;
            }
        }

        getCommand(anim, frameNext, NULL, NULL, &rot);

        if (smooth)
            frameB = getFrame(anim, fIndexB);
        else
            frameB = frameA;
        if (!frameB)
            frameB = frameA;
    }

    bool isFrameActive(int index) {
        return index > framePrev && index <= frameIndex;
    }

    bool canSetState(int state) {
        if (!anims) return false;
        TR::Animation *anim = anims + index;

        if (state == anim->state)
            return true;

        for (int i = 0; i < anim->scCount; i++) {
            TR::AnimState &s = level->states[anim->scOffset + i];
            if (s.state == state)
                for (int j = 0; j < s.rangesCount; j++) {
                    TR::AnimRange &range = level->ranges[s.rangesOffset + j];
                    if (anim->frameStart + frameIndex >= range.low && anim->frameStart + frameIndex <= range.high)
                        return true;
                }
        }

        return false;
    }

    bool setState(int state, int animIndex = -1) {
        ASSERT(model);
        if (!anims) return false;
        TR::Animation *anim = anims + index;

        if (state == anim->state)
            return true;

        bool exists = false;

        for (int i = 0; i < anim->scCount; i++) {
            TR::AnimState &s = level->states[anim->scOffset + i];
            if (s.state == state) {
                exists = true;
                for (int j = 0; j < s.rangesCount; j++) {
                    TR::AnimRange &range = level->ranges[s.rangesOffset + j];
                    if (anim->frameStart + frameIndex >= range.low && anim->frameStart + frameIndex <= range.high) {
                        if (animIndex != -1)
                            setAnim(animIndex);
                        else
                            setAnim(range.nextAnimation - model->animation, range.nextFrame);
                        return true;
                    }
                }
            }
        }

        return exists;
    }

    float getSpeed() {
        if (!anims) return 0.0f;
        TR::Animation *anim = anims + index;
        return anim->speed + anim->accel * (time * 30.0f);
    }

    float getDist() {
        if (!anims) return 0.0f;
        TR::Animation *anim = anims + index;
        float t = time * anim->frameRate * 30.0f;
        return anim->speed + anim->accel * t * t * 0.5f;
    }

    void getCommand(TR::Animation *anim, int frameIndex, vec3 *offset, vec3 *jump, float *rot) {
        int16 *ptr = &level->commands[anim->animCommand];

        if (offset) *offset = vec3(0.0f);
        if (rot)    *rot    = 0.0f;

        for (int i = 0; i < anim->acCount; i++) {
            int cmd = *ptr++; 
            switch (cmd) {
                case TR::ANIM_CMD_OFFSET :
                    if (offset) {
                        offset->x = (float)*ptr++;
                        offset->y = (float)*ptr++;
                        offset->z = (float)*ptr++;
                    } else
                        ptr += 3;
                    break;
                case TR::ANIM_CMD_JUMP :
                    if (jump) {
                        jump->y = (float)*ptr++;
                        jump->z = (float)*ptr++;
                    } else
                        ptr += 2;
                    break;                
                case TR::ANIM_CMD_SOUND  : ptr += 2; break;
                case TR::ANIM_CMD_EFFECT :
                    if (rot) {
                        int frame = (*ptr++) - anim->frameStart;
                        int fx    = (*ptr++) & 0x3FFF;
                        *rot      = (fx == TR::Effect::ROTATE_180 && frame == frameIndex) ? PI : 0.0f;
                    } else
                        ptr += 2;
                    break;
            }
        }
    }

    quat getJointRot(int joint) {
        if (!frameA) return quat(0, 0, 0, 1); // a model with no animations (the inventory model of a pickup) stands as built
        return lerpAngle(frameA->getAngle(level->version, joint), frameB->getAngle(level->version, joint), delta);
    }

    Basis getJoints(const mat4 &matrix, int joint, bool postRot = false, Basis *joints = NULL) {
        Basis basis(matrix);

        ASSERT(model);
        vec3 offset = isPrepareToNext ? this->offset : vec3(0.0f);
        if (frameA) // none for a model with no animations, e.g. the prayer wheel of Barkhang (TR2) shown as a 3D pickup
            basis.translate(((vec3)frameA->pos).lerp(offset + frameB->pos, delta));

        TR::Node *node = (int)model->node < level->nodesDataSize ? (TR::Node*)&level->nodesData[model->node] : NULL;

        int sIndex = 0;
        Basis stack[16];

        int cursorA = 0;
        int cursorB = 0;
        bool sameFrame = (frameA == frameB || delta <= 0.0f);

        for (int i = 0; i < model->mCount; i++) {

            if (i > 0 && node) {
                TR::Node &t = node[i - 1];

                if (t.flags & 0x01) basis = stack[--sIndex];
                if (t.flags & 0x02) stack[sIndex++] = basis;

                ASSERT(sIndex >= 0 && sIndex < COUNT(stack));

                basis.translate(vec3((float)t.x, (float)t.y, (float)t.z));
            }

            if (i == joint && !postRot)
                return basis;

            quat q;
            if (frameA) {
                vec3 angA = frameA->nextAngle(level->version, cursorA);
                vec3 angB = sameFrame ? angA : frameB->nextAngle(level->version, cursorB);
                if (overrideMask & (1 << i))
                    q = overrides[i];
                else
                    q = sameFrame ? rotYXZ(angA) : lerpAngle(angA, angB, delta);
            } else {
                q = (overrideMask & (1 << i)) ? overrides[i] : quat(0, 0, 0, 1);
            }

            basis.rotate(q);

            if (i == joint && postRot)
                return basis;

            if (joints)
                joints[i] = basis;
        }

        return basis;
    }

    Box getBoundingBox(const vec3 &pos, int dir) {
        if (!model || !frameA)
            return Box(pos, pos);

        vec3 nextMin = frameB->box.min();
        vec3 nextMax = frameB->box.max();

        if (isPrepareToNext) {
            nextMin += offset;
            nextMax += offset;
        }

        vec3 min = frameA->box.min().lerp(nextMin, delta);
        vec3 max = frameA->box.max().lerp(nextMax, delta);
        Box box(min, max);
        box.rotate90(dir);
        box.min += pos;
        box.max += pos;
        return box;
    }
};

#endif