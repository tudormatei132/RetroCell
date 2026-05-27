#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <stdio.h>
#include <util/atomic.h>
#include "display.h"
#include "adc.h"
#include "timer.h"
#include "main_menu.h"
#include "buzzer.h"
#include "keyboard.h"
#include "utils.h"
#include "scheduler.h"
#include "ds3231.h"
#include "gsm.h"

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define  a3f    208     // 208 Hz
#define  b3f    233     // 233 Hz
#define  b3     247     // 247 Hz
#define  c4     261     // 261 Hz MIDDLE C
#define  c4s    277     // 277 Hz
#define  e4f    311     // 311 Hz    
#define  f4     349     // 349 Hz 
#define  a4f    415     // 415 Hz  
#define  b4f    466     // 466 Hz 
#define  b4     493     //  493 Hz 
#define  c5     523     // 523 Hz 
#define  c5s    554     // 554  Hz
#define  e5f    622     // 622 Hz  
#define  f5     698     // 698 Hz 
#define  f5s    740     // 740 Hz
#define  a5f    831     // 831 Hz 
#define rest -1


// int song1_intro_melody[] =
// {c5s, e5f, e5f, f5, a5f, f5s, f5, e5f, c5s, e5f, rest, a4f, a4f};

// int song1_intro_rhythmn[] =
// {6, 10, 6, 6, 1, 1, 1, 1, 6, 10, 4, 2, 10};


// int  song1_verse1_melody[] =
// { rest, c4s, c4s, c4s, c4s, e4f, rest, c4, b3f, a3f,
// rest, b3f, b3f, c4, c4s, a3f, a4f, a4f, e4f,
// rest, b3f, b3f, c4, c4s, b3f,  c4s, e4f, rest, c4, b3f, b3f, a3f,
// rest, b3f, b3f, c4, c4s, a3f, a3f, e4f,  e4f, e4f, f4, e4f,
// c4s, e4f, f4, c4s, e4f, e4f, e4f, f4, e4f, a3f,
// rest,  b3f, c4, c4s, a3f, rest, e4f, f4, e4f
// };

// int song1_verse1_rhythmn[] =
// {  2, 1, 1, 1, 1, 2, 1, 1, 1, 5,
// 1, 1, 1, 1, 3, 1, 2, 1, 5,
// 1, 1, 1, 1, 1,  1, 1, 2, 1, 1, 1, 1, 3,
// 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 4,
// 5, 1, 1, 1,  1, 1, 1, 1, 2, 2,
// 2, 1, 1, 1, 3, 1, 1, 1, 3
// };


#define rest -1

const uint16_t song_melody[] PROGMEM = {1319, 1175, 740,  831,  1109, 988,  587,  659,  988,  880,  554,  659,  880};
const uint16_t song_rhythm[] PROGMEM = {
150,  150,  300,  300,  150,  150,  300,  300,  150,  150,  300,  300,  600
};


#define SONG_LEN1 sizeof(song1_verse1_melody) / sizeof(song_melody[0])

#define BEAT_MS 1
#define SONG_LEN (sizeof(song_melody) / sizeof(int))






volatile display_driver_t display;
#ifdef NOKIA_DISPLAY
nokia_context ctx;
uint8_t display_pins[5] = {PB2, PD6, PB3, PB5, PD7};
volatile uint8_t* ddrs[5] = {&DDRB, &DDRD, &DDRB, &DDRB, &DDRD};
volatile uint8_t* ports[3] = {&PORTB, &PORTD, &PORTD};
#endif

volatile main_menu_t menu;

volatile uint16_t brightness;

volatile uint64_t inactive_ticks = 0;
volatile uint8_t inactive_seconds = 0;


volatile uint64_t ticks = 0;

volatile uint16_t note_index = 0;
volatile uint64_t note_end_time = 0;

button_t      current_btn        = BUTTON_NONE;
button_t      button_event       = BUTTON_NONE;
ds3231_time_t current_time       = {0};
uint8_t       brightness_adaptive = 1;
uint8_t       brightness_manual   = 128;
volatile uint8_t btn_fast_sample  = 0;  // single read sufficient after wake from sleep
scheduler_t   scheduler;


uint16_t music_note_index = 0;
uint32_t music_note_end_time = 0;
uint8_t music_is_silent = 0;
uint8_t music_playing = 0;
uint8_t incoming_call = 0;

void music_play_step() {
    static uint8_t was_playing = 0;
    if (!music_playing) {
        if (was_playing) {
            buzzer_set_frequency(0);
            was_playing = 0;
        }
        return;
    }
    was_playing = 1;

    if (ticks >= music_note_end_time) {
        if (!music_is_silent) {
            buzzer_set_frequency(0);
            music_is_silent = 1;
            music_note_end_time = ticks + 10;
        } else {
            music_is_silent = 0;

            if (music_note_index >= SONG_LEN)
                music_note_index = 0;

            uint16_t freq = pgm_read_word(&song_melody[music_note_index]);
            uint16_t dur  = pgm_read_word(&song_rhythm[music_note_index]);

            buzzer_set_frequency(freq);
            music_note_end_time = ticks + ((uint32_t)dur * BEAT_MS);
            music_note_index++;
        }
    }
}





ISR(TIMER1_COMPA_vect, ISR_NOBLOCK)
{
  ticks++;
  
}




ISR(PCINT2_vect)
{
  inactive_ticks = ticks;
  menu.state = UNLOCKED;
}

// Wake from sleep on PC0 button press — screen unlock requires a button press from the lockscreen
ISR(PCINT1_vect)
{
  inactive_ticks = ticks;
}


void task_gsm_poll(void)
{
    static uint8_t no_ring_cnt = 0;

    if (menu.dial_calling) return;

    if (incoming_call) {
        if (gsm_has_ring()) {
            no_ring_cnt = 0;
        } else if (++no_ring_cnt >= 8) {
            // RING stopped for ~8 s — caller hung up
            incoming_call = 0;
            music_playing = 0;
            no_ring_cnt   = 0;
        }
    } else {
        if (gsm_has_ring()) {
            incoming_call = 1;
            music_playing = 1;
            no_ring_cnt   = 0;
        }
    }
}

void task_clock(void)
{
    ds3231_read(&current_time);
}

void task_music(void)
{
    music_play_step();
}

void task_read_button(void)
{
#define DEBOUNCE_READS 2   // 2 × 50ms debounce window

    static button_t confirmed  = BUTTON_NONE;
    static button_t candidate  = BUTTON_NONE;
    static uint8_t  stable_cnt = 0;

    button_t raw = keyboard_read();

    if (raw == candidate) {
        if (stable_cnt < DEBOUNCE_READS) stable_cnt++;
    } else {
        candidate  = raw;
        stable_cnt = 1;
    }

    uint8_t threshold = btn_fast_sample ? 1 : DEBOUNCE_READS;
    if (stable_cnt >= threshold && candidate != confirmed) {
        confirmed = candidate;
        btn_fast_sample = 0;
        if (confirmed != BUTTON_NONE) {
            button_event   = confirmed;
            inactive_ticks = ticks;
        }
    }

    current_btn = confirmed;
}

void task_brightness(void)
{
    if (brightness_adaptive) {
        brightness = myAnalogRead(1);
        OCR0B = (uint8_t)min(min(max(brightness - 100, 0), 600) / 2, 0xFF);
    } else {
        OCR0B = brightness_manual;
    }
}

void task_display(void)
{
    uint32_t idle_limit = (menu.screen == SCREEN_MUSIC  ||
                           menu.screen == SCREEN_SNAKE   ||
                           menu.screen == SCREEN_DIALER) ? 300000UL : 10000UL;
    if (ticks - inactive_ticks > idle_limit && !menu.dial_calling)
        menu.state = LOCKED;

    display_clear((display_driver_t *)&display);
    menu.run((main_menu_t *)&menu, (display_driver_t *)&display, (uint32_t)ticks);
    display_setUpdate((display_driver_t *)&display);
    display_update((display_driver_t *)&display);
}

void enable_pcint1_pc0(void)
{
  PCMSK1 |= (1 << PCINT8);
  PCICR  |= (1 << PCIE1);
}

void set_pcint2()
{
  
  DDRD &= ~(1 << PD0);
  PORTD |= (1 << PD0);
  PCMSK2 |= (1 << PCINT16);
  PCICR |= (1 << PCIE2);
}

int main()
{

  #ifdef NOKIA_DISPLAY
  nokia_context_create(&ctx, display_pins, ddrs, ports);
  create_display_driver((display_driver_t *)&display, &ctx, nokia_init, nokia_clear, nokia_set_pixel, nokia_update);
  #endif
  display_init((display_driver_t *)&display);
  display_clear((display_driver_t *)&display);

  display_put_string((display_driver_t *)&display, 0, 10, (unsigned char *)"Hello World!", 0);
  display_update((display_driver_t *)&display);


  // set_pcint2() disabled: PD0 is used as UART RX for the GSM module
  PCMSK1 |= (1 << PCINT8);   // PC0 in PCINT1 mask (PCICR.PCIE1 stays disabled until sleep)
  sei();
  timer0_init();
  timer1_init();
  timer2_init();
  adc_init();
  keyboard_init();
  ds3231_init();
  gsm_init();

  scheduler_init(&scheduler);
  scheduler_add_task(&scheduler, task_music,        1);
  scheduler_add_task(&scheduler, task_clock,        1000);
  scheduler_add_task(&scheduler, task_read_button,  50);
  scheduler_add_task(&scheduler, task_brightness,   300);
  scheduler_add_task(&scheduler, task_display,      15);
  scheduler_add_task(&scheduler, task_gsm_poll,     1000);

  menu_init((main_menu_t *)&menu, 10);
  while(1) {
    if (menu.state == LOCKED &&
        (uint32_t)ticks - (uint32_t)inactive_ticks > 30000UL) {
      OCR0B = 0;
      display_clear((display_driver_t *)&display);
      display_setUpdate((display_driver_t *)&display);
      display_update((display_driver_t *)&display);
      set_sleep_mode(SLEEP_MODE_PWR_DOWN);
      PCICR |= (1 << PCIE1);   // enable PCINT1 only for sleep wake-up
      sleep_enable();
      sleep_cpu();
      sleep_disable();
      PCICR &= ~(1 << PCIE1);  // disable immediately — must not interfere with button polling
      btn_fast_sample = 1;     // first button after wake needs only 1 stable read
    }
    scheduler_run(&scheduler, (uint32_t)ticks);
  }
}