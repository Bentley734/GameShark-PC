#ifndef IFRUIT_GAMESHARK_COMMAND_H
#define IFRUIT_GAMESHARK_COMMAND_H

#include <stdint.h>

/* Hold a reference to ifruit_gameshark.dll until the call returns. Resolve
 * both exports afresh after Menyoo unloads or reloads plugins.
 * Pass a writable three-float buffer. Unused arguments are zero.
 *   0 ready check     1 heal         2 clean player   3 clear wanted
 *   4 get god mode in out[0]         5 set god mode (arg 0 or 1)
 *   6 repair vehicle  7 clean vehicle   8 flip vehicle   9 refill fuel
 *  10 waypoint       11 get position in out[0..2]    12 go to out[0..2]
 *  13 time (minutes after midnight)  14 weather (0..9, unlocked)
 *  15 game speed (25, 50, 75, or 100 percent)
 * Result is 0 applied, 1 queued, -1 unsupported, -2 unavailable,
 * -3 incompatible mode, -4 invalid, -5 plugin inactive, -6 vehicle required.
 */
typedef int32_t (*gameshark_command_fn_v1)(int32_t action, int32_t arg, float *out);

/* gameshark_spawn_vehicle_v1 accepts a full 64-bit ID from assets/vehicles.tsv.
 * warp_inside is 0 to stay outside or 1 to enter the driver's seat.
 * Returns 1 when Menyoo queues the spawn, or a negative result as above.
 */
typedef int32_t (*gameshark_spawn_vehicle_fn_v1)(uint64_t model, int32_t warp_inside);

#endif
