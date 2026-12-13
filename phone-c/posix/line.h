/* The hook switch and ringer on the Pi's GPIO pins (the AG1171 line board).
 *
 * A thread samples SHK every 2 ms and drives RM and F/R, using the pure logic
 * in core/hp_line.c. Hook changes and dialled digits are posted as events.
 * It talks to the kernel's GPIO character device directly (no library), so it
 * works on Raspberry Pi OS Bookworm and Trixie alike.
 *
 * Pins (BCM): SHK 17 (input), RM 27, F/R 22 (outputs), as in the build guide
 * and scripts/linetest.py. */
#ifndef HP_LINE_LINUX_H
#define HP_LINE_LINUX_H

typedef struct {
  const char *chip;   /* "/dev/gpiochip0" */
  int hook_pin;       /* 17 */
  int rm_pin;         /* 27 */
  int fr_pin;         /* 22 */
  int off_hook_high;  /* 1: pin high means lifted (AG1171 SHK, the default) */
  int hook_mock;      /* no GPIO for the hook: driven by line_mock_hook() */
  int ringer_mock;    /* no GPIO for the ringer: just log it */
} line_config;

int line_start(const line_config *cfg);
void line_stop(void);
void line_ring(int on);
int line_ringing(void);
void line_mock_hook(int off_hook); /* mock hook: lift / hang up */

#endif
