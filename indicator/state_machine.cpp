#include "state_machine.h"
#include "src/shared/vehicle.h"

enum fsm_state {
    s_INIT_IDLE,
    s_NORMAL_MODE,
    s_RACE_MODE,
    s_END
};

// Execute one step of the indicator extended state machine.
// Inputs: currState (current state), newCanFrame (frame availability),
//         receivedRPM, receivedGear (vehicle data), button (button level),
//         clock (current time in milliseconds).
// Output: Updated full_state.
// Side effects: None; caller state and hardware are not modified.
full_state updateSM(full_state currState, bool newCanFrame, uint32_t receivedRPM,
                    uint8_t receivedGear, bool button, uint32_t clock) {
    full_state ret = currState;
    const bool buttonPressed = button && !currState.previousButton;
    // Action on every transition: remember the current button level.
    ret.previousButton = button;

    const bool validFrame = newCanFrame && receivedRPM <= REDLINE_RPM &&
                            receivedGear >= 1 && receivedGear <= NUM_GEARS;

    fsm_state state;
    if (currState.ended) {
        state = s_END;
    } else if (!currState.activated) {
        state = s_INIT_IDLE;
    } else if (currState.mode == NORMAL) {
        state = s_NORMAL_MODE;
    } else {
        state = s_RACE_MODE;
    }

    switch (state) {
        case s_INIT_IDLE:
            // s_INIT_IDLE -> s_NORMAL_MODE
            // Guard: validFrame && data changed && resulting mode == NORMAL
            // Action: ret.activated = true
            // s_INIT_IDLE -> s_RACE_MODE
            // Guard: validFrame && data changed && resulting mode == RACE
            // Action: ret.activated = true
            // Resulting mode includes any button press in this step.
            // s_INIT_IDLE -> s_INIT_IDLE
            // Guard: no valid changed data && no timeout
            // Action: remain inactive; update mode and frame data as applicable.
            if (validFrame && (receivedRPM != currState.rpm ||
                               receivedGear != currState.gear)) {
                ret.activated = true;
            }

            // Action: toggle selected mode on a button rising edge.
            if (buttonPressed) {
                ret.mode = currState.mode == NORMAL ? RACE : NORMAL;
            }
            break;

        case s_NORMAL_MODE:
            // s_NORMAL_MODE -> s_RACE_MODE
            // Guard: buttonPressed && no timeout
            // Action: ret.mode = RACE
            // s_NORMAL_MODE -> s_NORMAL_MODE
            // Guard: !buttonPressed && no timeout
            // Action: retain mode; update frame data if valid.
            if (buttonPressed) {
                ret.mode = RACE;
            }
            break;

        case s_RACE_MODE:
            // s_RACE_MODE -> s_NORMAL_MODE
            // Guard: buttonPressed && no timeout
            // Action: ret.mode = NORMAL
            // s_RACE_MODE -> s_RACE_MODE
            // Guard: !buttonPressed && no timeout
            // Action: retain mode; update frame data if valid.
            if (buttonPressed) {
                ret.mode = NORMAL;
            }
            break;

        case s_END:
            // s_END -> s_NORMAL_MODE
            // Guard: validFrame && resulting mode == NORMAL
            // Action: ret.ended = false; ret.activated = true
            // s_END -> s_RACE_MODE
            // Guard: validFrame && resulting mode == RACE
            // Action: ret.ended = false; ret.activated = true
            // s_END -> s_END
            // Guard: !validFrame
            // Action: remain ended; toggle selected mode if buttonPressed.
            if (validFrame) {
                ret.ended = false;
                ret.activated = true;
            }

            if (buttonPressed) {
                ret.mode = currState.mode == NORMAL ? RACE : NORMAL;
            }
            break;
    }

    // Shared action on every valid-frame transition:
    // Guard: validFrame
    // Action: store RPM, gear, and last valid frame timestamp.
    if (validFrame) {
        ret.rpm = receivedRPM;
        ret.gear = receivedGear;
        ret.savedClock = clock;
    // s_INIT_IDLE -> s_END
    // s_NORMAL_MODE -> s_END
    // s_RACE_MODE -> s_END
    // Guard: !validFrame && elapsed time >= DATA_TIMEOUT_MS
    // Action: ret.ended = true
    // Timeout takes precedence over button-driven mode transitions.
    } else if (uint32_t(clock - currState.savedClock) >= DATA_TIMEOUT_MS) {
        ret.ended = true;
    }

    return ret;
}
