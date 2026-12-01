#include "safe.h"

#include <stdio.h>

static int s_dir = 0;     // the direction of the digit being entered; 0 before the first click
static int s_digit = 0;   // the digit being entered, 0..9

void safe_start(void)
{
    s_dir = 0;
    s_digit = 0;
    printf("Code: ");
    fflush(stdout);   // no '\n', so without the flush the text waits in the buffer
}

void safe_tick(int dir)
{
    if (dir == s_dir) {
        // The same direction: the next value, 9 wraps to 0. '\b' moves the cursor back onto the old digit
        s_digit = (s_digit + 1) % 10;
        printf("\b%d", s_digit);
    } else {
        // The first click or a new direction: the digit before stays as it is, a new one starts at 0
        s_dir = dir;
        s_digit = 0;
        printf("%d", s_digit);
    }
    fflush(stdout);
}
