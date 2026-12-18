/* Portable SIMA logic: no ROS, no ESP-IDF. */
#include <math.h>
#define N 7
/* on[i] = 1 if sensor i (left to right) sees the line */
void sima_step(float t, float start_t, const int on[N], float dist, float range,
               float *v, float *w)
{
    static float last_err = 0;
    *v = 0; *w = 0;
    if (t < start_t || t >= start_t + 15.0f) return;  /* attack window */
    if (dist >= 2.08f) return;                        /* in the opposing moat */
    if (range < 0.12f) return;                        /* obstacle */
    float sum = 0; int n = 0;
    for (int i = 0; i < N; i++)
        if (on[i]) { sum += (N / 2 - i) * 0.012f; n++; }
    float err = n ? sum / n : last_err;               /* metres, + = left */
    last_err = err;
    *v = 0.22f;
    *w = 60.0f * err;
}
