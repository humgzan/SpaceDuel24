/* Public-API regression for review #4762185405; no firmware/test main here.
 * Generated with OpenAI Codex assistance. Run with test_fire_reset.py.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../code/joystick/joystick.h"

static void sample(JoystickState *state, JoystickRawInput raw[2], uint16_t now)
{
    assert(joystick_update(state,raw,now));
}
static JoystickPlayerInput get(const JoystickState *state, uint16_t player)
{
    JoystickPlayerInput out;
    assert(joystick_get_player(state,player,&out));
    return out;
}
static void start(JoystickState *state, JoystickRawInput raw[2], uint16_t now)
{
    JoystickConfig config;
    joystick_default_config(&config);
    config.centerSamples=0u;
    raw[0]=(JoystickRawInput){507u,504u,1u};
    raw[1]=(JoystickRawInput){512u,512u,1u};
    assert(joystick_init(state,&config,raw,now));
}
static void held_with_high_bounce_at_reset(uint16_t origin)
{
    JoystickState state;
    JoystickConfig calibration;
    JoystickRawInput raw[2];
    start(&state,raw,origin);
    raw[0].fireLevel=raw[1].fireLevel=0u;
    sample(&state,raw,(uint16_t)(origin+1u));
    sample(&state,raw,(uint16_t)(origin+21u));
    assert(get(&state,0).pendingFire==1u && get(&state,1).pendingFire==1u);
    assert(get(&state,0).fireDown);
    calibration=state.config;

    // Still held: one contact-bounce high sample exactly when the match resets.
    raw[0].fireLevel=1u;
    sample(&state,raw,(uint16_t)(origin+22u));
    assert(get(&state,0).fireDown); // The release has not been debounced.
    assert(joystick_reset_fire(&state,0));
    raw[0].fireLevel=0u;
    sample(&state,raw,(uint16_t)(origin+23u));
    sample(&state,raw,(uint16_t)(origin+43u));
    assert(get(&state,0).pendingFire==0u); // Fails on the old implementation.
    assert(get(&state,0).fireDown && get(&state,0).totalFirePresses==1u);
    assert(get(&state,1).pendingFire==1u); // Other player's queue is untouched.
    assert(memcmp(&calibration,&state.config,sizeof calibration)==0);

    // A new press is enabled only after a stable release, then debounced press.
    raw[0].fireLevel=1u;
    sample(&state,raw,(uint16_t)(origin+44u));
    sample(&state,raw,(uint16_t)(origin+63u));
    assert(get(&state,0).fireDown && get(&state,0).pendingFire==0u);
    sample(&state,raw,(uint16_t)(origin+64u));
    assert(!get(&state,0).fireDown);
    raw[0].fireLevel=0u;
    sample(&state,raw,(uint16_t)(origin+65u));
    sample(&state,raw,(uint16_t)(origin+84u));
    assert(get(&state,0).pendingFire==0u);
    sample(&state,raw,(uint16_t)(origin+85u));
    sample(&state,raw,(uint16_t)(origin+200u));
    assert(get(&state,0).pendingFire==1u && get(&state,0).totalFirePresses==2u);
    assert(joystick_take_fire(&state,0));
    assert(!joystick_take_fire(&state,0));
}
static void pending_press_and_short_release(void)
{
    JoystickState state;
    JoystickRawInput raw[2];
    start(&state,raw,0u);
    raw[0].fireLevel=0u; sample(&state,raw,1u);
    assert(joystick_reset_fire(&state,0));
    sample(&state,raw,21u);
    assert(get(&state,0).pendingFire==0u);
    raw[0].fireLevel=1u; sample(&state,raw,22u);
    assert(joystick_reset_fire(&state,0)); // Repeated reset cannot rearm a bounce.
    raw[0].fireLevel=0u; sample(&state,raw,23u);
    sample(&state,raw,43u);
    assert(get(&state,0).pendingFire==0u);
    raw[0].fireLevel=1u; sample(&state,raw,44u); sample(&state,raw,64u);
    raw[0].fireLevel=0u; sample(&state,raw,65u); sample(&state,raw,85u);
    assert(get(&state,0).pendingFire==1u);
}
static void repeated_reset_during_pending_press(void)
{
    JoystickState state;
    JoystickRawInput raw[2];
    start(&state,raw,0u);
    raw[0].fireLevel=0u; sample(&state,raw,1u);
    assert(joystick_reset_fire(&state,0));
    // stableLevel is still high: do not treat a short bounce as a release.
    raw[0].fireLevel=1u; sample(&state,raw,2u);
    assert(joystick_reset_fire(&state,0));
    raw[0].fireLevel=0u; sample(&state,raw,3u); sample(&state,raw,23u);
    assert(get(&state,0).pendingFire==0u);
    raw[0].fireLevel=1u; sample(&state,raw,24u); sample(&state,raw,44u);
    raw[0].fireLevel=0u; sample(&state,raw,45u); sample(&state,raw,65u);
    assert(get(&state,0).pendingFire==1u);
}
static void already_released_and_invalid_calls(void)
{
    JoystickState state,before;
    JoystickRawInput raw[2];
    start(&state,raw,0u);
    sample(&state,raw,20u);
    assert(joystick_reset_fire(&state,0)); // Already stably released.
    raw[0].fireLevel=0u; sample(&state,raw,21u); sample(&state,raw,41u);
    assert(get(&state,0).pendingFire==1u);
    // A release confirmed long ago remains valid when its timestamp wraps.
    start(&state,raw,0u);
    for (uint32_t ms=5u;ms<=65545u;ms+=5u) sample(&state,raw,(uint16_t)ms);
    assert(joystick_reset_fire(&state,0));
    raw[0].fireLevel=0u; sample(&state,raw,10u); sample(&state,raw,30u);
    assert(get(&state,0).pendingFire==1u);
    before=state;
    assert(!joystick_reset_fire(&state,2u));
    assert(memcmp(&state,&before,sizeof state)==0);
    assert(!joystick_reset_fire(NULL,0u));
}
int joystick_fire_reset_regression(void)
{
    held_with_high_bounce_at_reset(0u);
    held_with_high_bounce_at_reset(65510u); // Same edge case across clock wrap.
    pending_press_and_short_release();
    repeated_reset_during_pending_press();
    already_released_and_invalid_calls();
    puts("PASS fire reset: held bounce, stable release/repress, pending press, independent queues, diagnostics and timestamp wrap");
    return 0;
}
