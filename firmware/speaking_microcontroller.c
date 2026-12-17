/*
 * Speaking Microcontroller for Deaf & Dumb
 *
 * Target   : ATmega328P (Arduino Uno compatible), 16 MHz
 * Toolchain: avr-gcc / avr-libc
 * Audio    : DFPlayer Mini (microSD MP3 player) driven over UART at 9600 baud
 *
 * Eight push buttons are each tied to one pre-recorded phrase stored on the
 * microSD card as /0001.mp3 ... /0008.mp3. Pressing a button plays the matching
 * phrase through the speaker. Replace the MP3 files on the card to change the
 * spoken messages; no code change is needed.
 */

#define F_CPU 16000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

/* ---------- Configuration ---------- */
#define BAUD            9600UL
#define UBRR_VALUE      ((F_CPU / (16UL * BAUD)) - 1)

#define NUM_BUTTONS     8
#define DEBOUNCE_MS     25
#define DEFAULT_VOLUME  24            /* DFPlayer range: 0..30 */
#define PLAY_TIMEOUT_MS 15000         /* safety limit while waiting for BUSY */

/* ---------- Pin map (see docs/pinout_and_wiring.md) ----------
 * Buttons 1..6 : PD2..PD7   (active low, internal pull-ups)
 * Buttons 7..8 : PB0, PB1   (active low, internal pull-ups)
 * DFPlayer RX  : PD1 (TXD, through 1k resistor)
 * DFPlayer BUSY: PC0        (low while a track is playing)
 * Status LED   : PB5
 */
#define LED_PIN         PB5
#define BUSY_PIN        PC0

/* ---------- DFPlayer Mini protocol ---------- */
#define DF_START        0x7E
#define DF_VERSION      0xFF
#define DF_LENGTH       0x06
#define DF_NO_FEEDBACK  0x00
#define DF_END          0xEF

#define DF_CMD_PLAY_TRACK  0x03
#define DF_CMD_VOLUME      0x06
#define DF_CMD_SELECT_DEV  0x09
#define DF_CMD_RESET       0x0C

#define DF_DEVICE_SD       0x02

/* ---------- UART ---------- */
static void uart_init(void)
{
  UBRR0H = (uint8_t)(UBRR_VALUE >> 8);
  UBRR0L = (uint8_t)(UBRR_VALUE & 0xFF);
  UCSR0B = (1 << TXEN0);                      /* transmit only */
  UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);     /* 8 data bits, 1 stop bit */
}

static void uart_send(uint8_t byte)
{
  while (!(UCSR0A & (1 << UDRE0)))
    ;
  UDR0 = byte;
}

/* ---------- DFPlayer helpers ---------- */
static void df_send(uint8_t cmd, uint16_t param)
{
  uint8_t frame[10];
  uint16_t sum = 0;
  uint8_t i;

  frame[0] = DF_START;
  frame[1] = DF_VERSION;
  frame[2] = DF_LENGTH;
  frame[3] = cmd;
  frame[4] = DF_NO_FEEDBACK;
  frame[5] = (uint8_t)(param >> 8);
  frame[6] = (uint8_t)(param & 0xFF);

  for (i = 1; i <= 6; i++)
    sum += frame[i];
  sum = (uint16_t)(0 - sum);                  /* two's complement checksum */

  frame[7] = (uint8_t)(sum >> 8);
  frame[8] = (uint8_t)(sum & 0xFF);
  frame[9] = DF_END;

  for (i = 0; i < 10; i++)
    uart_send(frame[i]);
}

static uint8_t df_busy(void)
{
  return !(PINC & (1 << BUSY_PIN));           /* BUSY is low while playing */
}

static void df_init(void)
{
  _delay_ms(1500);                            /* let the module boot and mount the card */
  df_send(DF_CMD_RESET, 0);
  _delay_ms(1500);
  df_send(DF_CMD_SELECT_DEV, DF_DEVICE_SD);
  _delay_ms(300);
  df_send(DF_CMD_VOLUME, DEFAULT_VOLUME);
  _delay_ms(100);
}

static void df_play(uint8_t track)
{
  df_send(DF_CMD_PLAY_TRACK, track);
}

/* ---------- Buttons ---------- */
static void buttons_init(void)
{
  DDRD  &= ~0xFC;                             /* PD2..PD7 inputs */
  PORTD |=  0xFC;                             /* pull-ups on */
  DDRB  &= ~0x03;                             /* PB0..PB1 inputs */
  PORTB |=  0x03;                             /* pull-ups on */
}

static uint8_t button_down(uint8_t index)
{
  if (index < 6)
    return !(PIND & (1 << (index + 2)));
  return !(PINB & (1 << (index - 6)));
}

/* Returns 1..NUM_BUTTONS for a debounced press, or 0 if none. */
static uint8_t buttons_scan(void)
{
  uint8_t i;

  for (i = 0; i < NUM_BUTTONS; i++) {
    if (button_down(i)) {
      _delay_ms(DEBOUNCE_MS);
      if (button_down(i))
        return (uint8_t)(i + 1);
    }
  }
  return 0;
}

static void wait_for_release(void)
{
  uint8_t i;
  uint8_t any;

  do {
    any = 0;
    for (i = 0; i < NUM_BUTTONS; i++) {
      if (button_down(i))
        any = 1;
    }
    _delay_ms(10);
  } while (any);
  _delay_ms(DEBOUNCE_MS);
}

/* ---------- Main ---------- */
int main(void)
{
  uint8_t button;
  uint16_t waited;

  DDRB  |= (1 << LED_PIN);                    /* status LED output */
  PORTB &= ~(1 << LED_PIN);
  DDRC  &= ~(1 << BUSY_PIN);                  /* BUSY input */
  PORTC |=  (1 << BUSY_PIN);                  /* pull-up, DFPlayer BUSY is active low */

  buttons_init();
  uart_init();
  df_init();

  for (;;) {
    button = buttons_scan();
    if (button == 0)
      continue;

    PORTB |= (1 << LED_PIN);
    df_play(button);                          /* button N plays /000N.mp3 */

    /* BUSY goes low shortly after the command; wait for that, then for the end. */
    _delay_ms(200);
    waited = 200;
    while (df_busy() && waited < PLAY_TIMEOUT_MS) {
      _delay_ms(10);
      waited += 10;
    }

    wait_for_release();
    PORTB &= ~(1 << LED_PIN);
  }

  return 0;
}
