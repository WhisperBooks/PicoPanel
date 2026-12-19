/* aim.h - the ResTouch's foils calibrated: four crosses to touch, and a fifth to
   prove it (deliveries 80, 82; touch.h). NOT product code.

   Before the first use of a panel that is touch_blind; what it learns is kept in
   the board's flash. The screen is its own while it goes on. */

#ifndef AIM_H
#define AIM_H

/* Where it is. */
typedef enum {
    /* Going on: call aim_step again. */
    AIM_GOING = 0,
    /* Proved, and kept. */
    AIM_DONE,
    /* Nothing was touched for two minutes: given up, the calibration as it was
       before. */
    AIM_LEFT
} aim_t;

/* Begins, from the first cross. */
void aim_start(void);

/* Each time round the loop: the panel read, the screen kept up. */
aim_t aim_step(void);

/* Given up from outside: the calibration as it was before. */
void aim_stop(void);

#endif
