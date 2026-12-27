#ifndef FLIGHT_H
#define FLIGHT_H

#define MAX_OFFSET .35f
#define MAX_ANGLE 3.f
#define MAX_SPEED .30f
#define MAX_DRIFT .18f
#define STEP (1.f / 120.f)

typedef enum { APPROACH, CAPTURE, DOCKED, IMPACT, MISSED } Stage;
typedef struct {
    int horizontal, vertical, throttle, yaw, pitch, brake;
} Input;

typedef struct {
    Stage stage;
    int automatic;
    float x, y, range;                 /* metres from the docking axis and plane */
    float vx, vy, speed, targetSpeed;  /* positive speed closes the gap */
    float yaw, pitch, thrust, elapsed, latch;
} Flight;

Flight initialFlight(void);
float offset(const Flight *f);
float attitude(const Flight *f);
float drift(const Flight *f);
void stepFlight(Flight *f, Input input);
#endif
