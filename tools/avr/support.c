/* support.c -- linked into each test on AVR under simavr (tools/avr/avr.py,
 * VERIFY-213), with -Wl,--wrap=exit -Wl,--wrap=abort.
 *
 * avr-libc's stdout and stderr are null until a program gives them a
 * stream. Before main, a constructor sets USART0 to transmit at its
 * fastest (U2X, UBRR 0) and makes both a stream that writes each
 * character there; simavr prints the USART's output, a line at a time.
 *
 * avr-libc's exit, which main's return reaches too, ends in an endless
 * loop with interrupts off, which simavr does not stop. Its wrapper here
 * prints "canon-avr: exit N", N the status, and its abort's wrapper
 * "canon-avr: abort", each at the start of a line; then the core sleeps
 * with interrupts off, which simavr ends the run on. avr.py reads the
 * status from that line.
 */
#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
#include <stdio.h>

static unsigned char canon_avr_at_line_start = 1;

static int canon_avr_put(char c, FILE *f)
{
    (void)f;
    while (!(UCSR0A & _BV(UDRE0)))
        ;
    UDR0 = (unsigned char)c;
    canon_avr_at_line_start = (c == '\n');
    return 0;
}

static FILE canon_avr_uart = FDEV_SETUP_STREAM(canon_avr_put, NULL, _FDEV_SETUP_WRITE);

__attribute__((constructor)) static void canon_avr_start(void)
{
    UCSR0A = _BV(U2X0);
    UBRR0 = 0;
    UCSR0B = _BV(TXEN0);
    stdout = &canon_avr_uart;
    stderr = &canon_avr_uart;
}

static void canon_avr_stop(void) __attribute__((noreturn));
static void canon_avr_stop(void)
{
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    cli();
    for (;;)
        sleep_cpu();
}

void __wrap_exit(int status) __attribute__((noreturn));
void __wrap_exit(int status)
{
    if (!canon_avr_at_line_start)
        (void)fputc('\n', stdout);
    (void)printf("canon-avr: exit %d\n", status);
    canon_avr_stop();
}

void __wrap_abort(void) __attribute__((noreturn));
void __wrap_abort(void)
{
    if (!canon_avr_at_line_start)
        (void)fputc('\n', stdout);
    (void)printf("canon-avr: abort\n");
    canon_avr_stop();
}
