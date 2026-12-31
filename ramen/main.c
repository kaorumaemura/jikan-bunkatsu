/*
 * ラーメンタイマー（ボタン 1・LED 1・圧電スピーカー 1）
 *
 * 対象: ATmega168P（内蔵 1MHz、ヒューズは出荷時のまま）
 *
 * つなぎ方（DIP-28 の足の番号。時間分割処理の見本と同じ）
 *   7, 20 = VCC   8, 22 = GND（7 と 8 の間に 0.1uF）   1 = RESET（10k で VCC へ）
 *   19 (PB5) --- 330Ω --- LED --- GND
 *    4 (PD2) --- ボタン --- GND
 *   14 (PB0) --- 圧電スピーカー --- GND
 *
 * 使い方
 *   押した回数が、分の数になる。2 回 = 2 分、3 回 = 3 分、6 分まで（0.6 秒押さないと決まり）
 *   決まると「ピッ」が分の数だけ鳴る（3 分なら 3 回）
 *   動いているあいだ、LED が残りの分の数だけ光る（残り 2 分 10 秒なら 3 回）
 *   1 秒押しつづける = 取り消し（ピーー）
 *   時間が来るとチャルメラ 3 回。押すと止まる
 *   何もしていないときは、電池をほとんど使わない眠りに入る
 *
 * しくみは「時間分割処理」（https://github.com/kaorumaemura/jikan-bunkatsu）
 * MIT ライセンス。Copyright (c) 2026 kaorumaemura
 */
#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/sleep.h>
#include <stdbool.h>
#include <stdint.h>
#include <util/atomic.h>

#define LED     PB5
#define SPEAKER PB0
#define BUTTON  PD2

#ifndef MINUTE
#define MINUTE 60                   /* 1 分の秒数。make test では 1 にする */
#endif

#define MS_CLOCKS (F_CPU / 1000)    /* 1 ミリ秒のクロック数。時計がずれるときは、ここを直す */
#define MAX_MINUTES 6              /* いちばん長い時間 */
#define CLICK_MS 600                /* 次の 1 回を待つ時間 */
#define HOLD_MS  1000               /* 取り消しの長押し */

/* ================= 時間分割処理 ================= */
#define STOP 0

typedef struct {
    uint16_t (*work)(void);         /* 次までのミリ秒（1〜30000）か STOP を返す */
    bool     awake;
    uint16_t due;
} job_t;

static uint16_t watch_button(void);
static uint16_t decide(void);
static uint16_t count_down(void);
static uint16_t show_left(void);
static uint16_t play(void);

enum { WATCH_BUTTON, DECIDE, COUNT_DOWN, SHOW_LEFT, PLAY, JOBS };

static job_t jobs[JOBS] = {
    [WATCH_BUTTON] = { watch_button, true,  0 },
    [DECIDE]       = { decide,       false, 0 },
    [COUNT_DOWN]   = { count_down,   false, 0 },
    [SHOW_LEFT]    = { show_left,    false, 0 },
    [PLAY]         = { play,         false, 0 },
};

static volatile uint16_t clock_ms;

ISR(TIMER1_COMPA_vect) { clock_ms++; }

static uint16_t now_ms(void)
{
    uint16_t t;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { t = clock_ms; }
    return t;
}

static void start_job(uint8_t id, uint16_t after)
{
    jobs[id].due   = now_ms() + after;
    jobs[id].awake = true;
}

static void stop_job(uint8_t id) { jobs[id].awake = false; }

/* 時刻が来た仕事を呼ぶ。起きている仕事が 1 つもなければ false */
static bool run_due_jobs(uint16_t now)
{
    bool any = false;

    for (job_t *j = jobs; j < jobs + JOBS; j++) {
        if (j->awake && (int16_t)(now - j->due) >= 0) {
            uint16_t planned = j->due;
            uint16_t rest = j->work();
            if (rest == STOP) {
                j->awake = false;
            } else {
                j->due = planned + rest;
                if ((int16_t)(now - j->due) >= 0)
                    j->due = now + rest;
            }
        }
    }
    for (job_t *j = jobs; j < jobs + JOBS; j++)
        any |= j->awake;
    return any;
}

static void sleep_until_tick(uint16_t seen)
{
    set_sleep_mode(SLEEP_MODE_IDLE);
    cli();
    while (clock_ms == seen) {
        sleep_enable();
        sei();
        sleep_cpu();
        sleep_disable();
        cli();
    }
    sei();
}

/* ボタンの足が変わるまで、時計も止めて深く眠る */
EMPTY_INTERRUPT(PCINT2_vect);

static void sleep_until_button(void)
{
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    cli();
    PCIFR  = _BV(PCIF2);                     /* 前の印を消してから */
    PCMSK2 = _BV(PCINT18);                   /* ボタンの足（PD2）だけで起きる */
    PCICR  = _BV(PCIE2);
    if (bit_is_set(PIND, BUTTON)) {          /* もう押されていたら眠らない */
        sleep_enable();
#ifdef BODS
        sleep_bod_disable();
#endif
        sei();
        sleep_cpu();
        sleep_disable();
    }
    PCICR = 0;
    sei();
    start_job(WATCH_BUTTON, 0);
}

/* ================= 音 ================= */
/* Timer2 を 1MHz で数え、割り込みのたびに足を反対にする。数 = 1000000 / (2 × 高さ) */
#define HZ(f) (uint8_t)(500000UL / (f) - 1)
#if F_CPU == 1000000UL
#define T2_1MHZ _BV(CS20)
#elif F_CPU == 8000000UL
#define T2_1MHZ _BV(CS21)
#else
#error "F_CPU は 1MHz か 8MHz にする"
#endif

ISR(TIMER2_COMPA_vect) { PINB = _BV(SPEAKER); }

static void quiet(void)
{
    TIMSK2 = 0;
    TCCR2B = 0;
    PORTB &= ~(_BV(SPEAKER) | _BV(LED));
}

typedef struct { uint8_t tone, len; } note_t;   /* 長さは 10 ミリ秒単位。0 で終わり */

#define DO   HZ(3165)
#define RE   HZ(3521)
#define MI   HZ(4032)                /* 圧電スピーカーがいちばんよく鳴る高さ */
#define REST 0

static const note_t PIP[] PROGMEM = { { MI, 8 }, { REST, 17 }, { 0, 0 } };
static const note_t LONG_PIP[] PROGMEM = { { MI, 60 }, { 0, 0 } };
static const note_t CHARUMERA[] PROGMEM = {
    { DO, 25 }, { RE, 25 }, { MI, 50 }, { RE, 25 }, { DO, 25 }, { REST, 100 },
    { DO, 25 }, { RE, 25 }, { MI, 25 }, { RE, 25 }, { DO, 25 }, { RE, 100 },
    { REST, 100 }, { 0, 0 }
};

static const note_t *tune, *note;
static uint8_t       times;

static void start_tune(const note_t *t, uint8_t n)
{
    tune = note = t;
    times = n;
    start_job(PLAY, 0);
}

static void stop_tune(void)
{
    stop_job(PLAY);
    quiet();
}

/* ================= ラーメンタイマー ================= */
static enum { IDLE, CHOOSE, RUN, ALARM } state;
static uint8_t  minutes;             /* 1〜MAX_MINUTES */
static uint16_t left_s;              /* 残りの秒 */
static uint8_t  flashes;             /* この回に、あと何回光るか */

/* 音を 1 つずつ鳴らす。鳴っているあいだ LED も光る */
static uint16_t play(void)
{
    uint8_t tone = pgm_read_byte(&note->tone);
    uint8_t len  = pgm_read_byte(&note->len);

    quiet();
    if (len == 0) {
        if (--times) {                       /* もう 1 回、はじめから */
            note = tune;
            return 1;
        }
        if (state == RUN) {
            flashes = 0;
            start_job(SHOW_LEFT, 1000);      /* 「ピッ」が終わったら残りを光らせる */
        }
        if (state == ALARM)
            state = IDLE;
        return STOP;
    }
    note++;
    if (tone != REST) {
        TCNT2  = 0;
        OCR2A  = tone;
        TCCR2A = _BV(WGM21);
        TIMSK2 = _BV(OCIE2A);
        TCCR2B = T2_1MHZ;
        PORTB |= _BV(LED);
    }
    return len * 10;
}

/* 最後に押してから 0.6 秒たった。時間を決めて始める */
static uint16_t decide(void)
{
    state  = RUN;
    left_s = minutes * MINUTE;
    start_job(COUNT_DOWN, 1000 - CLICK_MS);  /* 最後に押した時から数える */
    start_tune(PIP, minutes);                /* 分の数だけ「ピッ」 */
    return STOP;
}

static uint16_t count_down(void)
{
    if (--left_s)
        return 1000;
    state = ALARM;
    stop_job(SHOW_LEFT);
    start_tune(CHARUMERA, 3);
    return STOP;
}

/* 残りの分の数だけ光って、2 秒休む */
static uint16_t show_left(void)
{
    if (PORTB & _BV(LED)) {
        PORTB &= ~_BV(LED);
        return --flashes ? 250 : 2000;
    }
    if (flashes == 0)
        flashes = (left_s + MINUTE - 1) / MINUTE;
    PORTB |= _BV(LED);
    return 50;
}

static void pressed(void)
{
    switch (state) {
    case IDLE:
        state   = CHOOSE;
        minutes = 0;
        /* 下へ続く */
        __attribute__((fallthrough));
    case CHOOSE:
        if (minutes < MAX_MINUTES)
            minutes++;
        start_tune(PIP, 1);
        start_job(DECIDE, CLICK_MS);
        break;
    case ALARM:
        stop_tune();
        state = IDLE;
        break;
    case RUN:
        break;                               /* まちがって触っても止まらない */
    }
}

static void held(void)
{
    if (state != RUN)
        return;
    stop_job(COUNT_DOWN);
    stop_job(SHOW_LEFT);
    state = IDLE;
    start_tune(LONG_PIP, 1);
}

/* 5 ミリ秒ごとにボタンを見る。4 回同じなら本物 */
static uint16_t watch_button(void)
{
    static uint8_t  history;
    static uint16_t down_ms;

    history <<= 1;
    if (bit_is_clear(PIND, BUTTON))
        history |= 1;

    if ((history & 0b11111) == 0b01111) {
        down_ms = 0;
        pressed();
    } else if ((history & 0b1111) == 0b1111 && down_ms < HOLD_MS) {
        down_ms += 5;
        if (down_ms == HOLD_MS)
            held();
    }
    /* 使っていなくて、ボタンも離れていて、音も終わっていたら、見るのをやめて眠る */
    return (state == IDLE && history == 0 && !jobs[PLAY].awake) ? STOP : 5;
}

int main(void)
{
    DDRB  = _BV(LED) | _BV(SPEAKER);
    PORTB = (uint8_t)~(_BV(LED) | _BV(SPEAKER));   /* 空いた足はプルアップ（電気のむだを防ぐ） */
    PORTC = 0xFF;
    PORTD = 0xFF;                                  /* ボタンのプルアップも入る */
    PRR   = _BV(PRTWI) | _BV(PRTIM0) | _BV(PRSPI) | _BV(PRUSART0) | _BV(PRADC);

    OCR1A  = MS_CLOCKS - 1;                        /* 1 ミリ秒の時計 */
    TCCR1B = _BV(WGM12) | _BV(CS10);
    TIMSK1 = _BV(OCIE1A);
    sei();

    for (;;) {
        uint16_t now = now_ms();
        if (run_due_jobs(now))
            sleep_until_tick(now);
        else
            sleep_until_button();
    }
}
