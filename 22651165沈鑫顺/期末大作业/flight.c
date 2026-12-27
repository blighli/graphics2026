#include "flight.h"
#include <math.h>

Flight initialFlight(void)
{
    return (Flight){.x=2.6f, .y=-1.6f, .range=32, .yaw=6, .pitch=-4};
}

float offset(const Flight *f) { return hypotf(f->x, f->y); }
float attitude(const Flight *f) { return hypotf(f->yaw, f->pitch); }
float drift(const Flight *f) { return hypotf(f->vx, f->vy); }

static float clamp(float x, float lo, float hi) { return fminf(hi, fmaxf(lo, x)); }
static float approach(float value, float target, float rate)
{
    return value + clamp(target-value, -rate*STEP, rate*STEP);
}

static void correctAxis(float *position, float *velocity, float target)
{
    *velocity = approach(*velocity, target, 1.6f);
    *position += *velocity * STEP;
}

static void guidance(Flight *f, Input input)
{
    float vx = input.horizontal * .8f, vy = input.vertical * .8f;
    if (f->automatic) {
        vx = clamp(-f->x * .85f, -1, 1);
        vy = clamp(-f->y * .85f, -1, 1);
        f->yaw = approach(f->yaw, 0, 5);
        f->pitch = approach(f->pitch, 0, 5);
        // Keep a stopping reserve for final alignment. Never teleport the craft.
        float remaining = fmaxf(0, f->range - 1.2f);
        f->targetSpeed = fminf(3.2f, sqrtf(2.f * .72f * remaining) + .19f);
        if (f->range < 5 && (offset(f) > .24f || attitude(f) > 2 || drift(f) > .14f))
            f->targetSpeed = 0;
    } else {
        f->yaw = clamp(f->yaw + input.yaw * 8 * STEP, -18, 18);
        f->pitch = clamp(f->pitch + input.pitch * 8 * STEP, -18, 18);
        f->targetSpeed = clamp(f->targetSpeed + input.throttle * 1.15f * STEP, -1, 4);
    }
    if (input.brake) {
        f->targetSpeed = 0;
        vx = vy = 0;
    }
    correctAxis(&f->x, &f->vx, vx);
    correctAxis(&f->y, &f->vy, vy);
    float previous = f->speed;
    f->speed = approach(f->speed, f->targetSpeed, input.brake ? 2.4f : 1.25f);
    f->thrust = (f->speed - previous) / STEP;
    f->range -= f->speed * STEP;
}

void stepFlight(Flight *f, Input input)
{
    if (f->stage == CAPTURE) {
        f->latch = fminf(1, f->latch + STEP/1.6f);
        if (f->latch >= 1) f->stage = DOCKED;
        return;
    }
    if (f->stage != APPROACH) return;
    f->elapsed += STEP;
    if (input.brake || input.horizontal || input.vertical || input.throttle || input.pitch || input.yaw)
        f->automatic = 0;
    guidance(f, input);
    if (offset(f) > 10 || f->range > 48) {
        f->stage = MISSED;
    } else if (f->range <= 0) {
        // Use the forward contact plane and circular capture envelope, in port coordinates.
        f->range = 0;
        if (offset(f) > 3.0f) f->stage = MISSED;
        else if (offset(f) > MAX_OFFSET || attitude(f) > MAX_ANGLE ||
                 f->speed > MAX_SPEED || drift(f) > MAX_DRIFT) f->stage = IMPACT;
        else f->stage = CAPTURE;
    }
    if (f->stage != APPROACH) {
        f->thrust = 0;
        f->automatic = 0;
    }
}
