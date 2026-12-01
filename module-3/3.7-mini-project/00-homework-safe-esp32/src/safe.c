#include "safe.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define CODE_LEN 4       // digits in the code: 10^4 combinations
#define MAX_ATTEMPTS 3   // WRONG and RESET each use one

static const int SECRET_CODE[CODE_LEN] = {4, 2, 7, 1};

static int s_dir = 0;            // the direction of the digit being entered; 0 before the first click
static int s_code[CODE_LEN];     // the digits entered so far
static int s_len = 0;            // how many digits are started; the last one still changes
static int s_attempts = 0;       // attempts used

// What the safe is doing: one of three, never two at once
typedef enum {
    SAFE_ENTERING,   // takes clicks and the button
    SAFE_OPEN,       // the right code was entered: stays open until a restart
    SAFE_LOCKED,     // all attempts used: ignores clicks and the button until a restart
} safe_state_t;

static safe_state_t s_state = SAFE_ENTERING;
static safe_event_t s_event = SAFE_EVENT_NONE;   // waits here until safe_take_event() picks it up

void safe_start(void)
{
    s_dir = 0;
    s_len = 0;
    printf("Code: ");
    fflush(stdout);   // no '\n', so without the flush the text waits in the buffer
}

// Ends an attempt that failed (WRONG or RESET): the next entry, or the lock after the last attempt
static void use_attempt(const char *result)
{
    s_attempts++;
    printf("  %s (attempt %d of %d)\n", result, s_attempts, MAX_ATTEMPTS);
    if (s_attempts == MAX_ATTEMPTS) {
        printf("No attempts left: locked until a restart\n");
        s_state = SAFE_LOCKED;
        s_event = SAFE_EVENT_LOCKED;   // replaces a WRONG from the same attempt: the lock matters more
        return;
    }
    safe_start();
}

void safe_tick(int dir)
{
    if (s_state != SAFE_ENTERING) {
        return;
    }
    if (dir == s_dir) {
        // The same direction: the next value, 9 wraps to 0. '\b' moves the cursor back onto the old digit
        s_code[s_len - 1] = (s_code[s_len - 1] + 1) % 10;
        printf("\b%d", s_code[s_len - 1]);
        fflush(stdout);
        return;
    }

    // The first click or a new direction: the digit before stays as it is
    s_dir = dir;
    if (s_len == CODE_LEN) {
        // The first click back after the last digit: the code is complete, check it
        if (memcmp(s_code, SECRET_CODE, sizeof s_code) == 0) {   // compares the arrays byte by byte
            printf("  OPEN\n");
            s_state = SAFE_OPEN;
            s_event = SAFE_EVENT_OPENED;
        } else {
            s_event = SAFE_EVENT_WRONG;
            use_attempt("WRONG");
        }
        return;
    }
    s_code[s_len] = 0;   // a new digit starts at 0
    s_len++;
    printf("0");
    fflush(stdout);
}

void safe_reset(void)
{
    if (s_state != SAFE_ENTERING) {
        return;
    }
    use_attempt("RESET");
}

safe_event_t safe_take_event(void)
{
    safe_event_t event = s_event;
    s_event = SAFE_EVENT_NONE;
    return event;
}
