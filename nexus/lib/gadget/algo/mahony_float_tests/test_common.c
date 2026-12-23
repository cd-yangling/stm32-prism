#include "../mahony_float.h"

static volatile float sens[10] = {
    0.0f, 0.0f, 9.81f,   /* ax, ay, az (静止: 仅重力) */
    0.1f, 0.2f, 0.3f,    /* gx, gy, gz (rad/s) */
    0.4f, 0.5f, 0.6f     /* mx, my, mz */
};

void test_update(struct mahony_filter *mf)
{
    mahony_filter_update_9dof(mf,
        sens[0], sens[1], sens[2],
        sens[3], sens[4], sens[5],
        sens[6], sens[7], sens[8],
        0.001f, MAHONY_DEFAULT_KP, MAHONY_DEFAULT_KI);
}

void test_update_6dof(struct mahony_filter *mf)
{
    mahony_filter_update(mf,
        sens[0], sens[1], sens[2],
        sens[3], sens[4], sens[5],
        0.001f, MAHONY_DEFAULT_KP, MAHONY_DEFAULT_KI);
}
