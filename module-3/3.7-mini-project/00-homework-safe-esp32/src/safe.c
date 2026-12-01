#include "safe.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define CODE_LEN 4   // digits in the code: 10^4 combinations

static const int SECRET_CODE[CODE_LEN] = {4, 2, 7, 1};

static int s_dir = 0;            // the direction of the digit being entered; 0 before the first click
static int s_code[CODE_LEN];     // the digits entered so far
static int s_len = 0;            // how many digits are started; the last one still changes

void safe_start(void)
{
    s_dir = 0;
    s_len = 0;
    printf("Code: ");
    fflush(stdout);   // no '\n', so without the flush the text waits in the buffer
}

void safe_tick(int dir)
{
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
        // The first click back after the last digit: the code is complete, check it and start over
        bool open = memcmp(s_code, SECRET_CODE, sizeof s_code) == 0;   // compares the arrays byte by byte
        printf("  %s\n", open ? "OPEN" : "WRONG");
        safe_start();
        return;
    }
    s_code[s_len] = 0;   // a new digit starts at 0
    s_len++;
    printf("0");
    fflush(stdout);
}

void safe_reset(void)
{
    printf("  RESET\n");
    safe_start();
}
