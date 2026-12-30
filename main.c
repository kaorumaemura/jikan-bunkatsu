/*
 * 時間分割処理 — 1 ミリ秒の時計で、いくつもの仕事を順番に動かす小さなしくみ
 *
 * 対象: ATmega168P / 168 / 328P（1MHz・8MHz・16MHz）
 *
 * つなぎ方（DIP-28 の足の番号。かっこの中は Arduino Uno / Nano）
 *   7, 20 = VCC   8, 22 = GND（7 と 8 の間に 0.1uF）   1 = RESET（10k で VCC へ）
 *   19 (D13) --- 330Ω --- LED --- GND
 *    4 (D2)  --- ボタン --- GND        （押すと 0。プルアップは中のものを使う）
 *   14 (D8)  --- 圧電スピーカー --- GND
 *
 * 考え方
 *   ・仕事は関数 1 つ。短く働いて「次は何ミリ秒後に呼んでほしいか」を返す
 *   ・STOP を返すと、だれかが start_job で起こすまで呼ばれない
 *   ・時計は割り込みが進める。仕事は割り込みの外で動く
 *
 * タイマーで数えて仕事を順番に呼ぶという考え方は、大湯健介さんの RTOS「USO」
 * （okgnz.web.fc2.com/uso2）で学んだ。プログラムは新しく書いた。
 *
 * MIT ライセンス。Copyright (c) 2026 kaorumaemura
 */
#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
#include <stdbool.h>
#include <stdint.h>
#include <util/atomic.h>

/* ---------- 足 ---------- */
#define LED     PB5
#define SPEAKER PB0
#define BUTTON  PD2

/* ---------- 仕事の表 ---------- */
#define STOP 0                      /* 仕事がこれを返すと、寝る */

typedef struct {
    uint16_t (*work)(void);         /* 仕事の関数。次までのミリ秒（1〜30000）か STOP を返す */
    bool     awake;                 /* 起きているか */
    uint16_t due;                   /* 次に呼ぶ時刻 */
} job_t;

static uint16_t blink(void);
static uint16_t watch_button(void);
static uint16_t beep(void);

enum { BLINK, WATCH_BUTTON, BEEP, JOBS };   /* JOBS は仕事の数になる */

static job_t jobs[JOBS] = {
    [BLINK]        = { blink,        true,  0 },
    [WATCH_BUTTON] = { watch_button, true,  0 },
    [BEEP]         = { beep,         false, 0 },   /* ボタンが押されるまで寝ている */
};

/* ---------- 時計 ---------- */
static volatile uint16_t clock_ms;  /* 電源を入れてからのミリ秒。65535 の次は 0 */

ISR(TIMER1_COMPA_vect)
{
    clock_ms++;
}

static uint16_t now_ms(void)
{
    uint16_t t;
    /* 8 ビットのマイコンは 16 ビットを 2 回に分けて読む。途中で変わらないように止める */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { t = clock_ms; }
    return t;
}

static void start_clock(void)
{
    OCR1A  = F_CPU / 1000 - 1;               /* 1 ミリ秒ぶんのクロックを数える */
    TCCR1B = _BV(WGM12) | _BV(CS10);         /* OCR1A まで来たら 0 にもどる。分周なし */
    TIMSK1 = _BV(OCIE1A);
    sei();
}

/* ---------- 仕事を起こす・止める ---------- */
static void start_job(uint8_t id)
{
    jobs[id].due   = now_ms();
    jobs[id].awake = true;
}

static inline void stop_job(uint8_t id)
{
    jobs[id].awake = false;
}

/* ---------- 順番に動かす ---------- */
static void run_due_jobs(uint16_t now)
{
    for (job_t *j = jobs; j < jobs + JOBS; j++) {
        /* 引き算の答えを符号つきで見ると、時計が 0 にもどっても正しく比べられる */
        if (!j->awake || (int16_t)(now - j->due) < 0)
            continue;

        uint16_t rest = j->work();
        if (rest == STOP) {
            j->awake = false;
            continue;
        }
        j->due += rest;                      /* 予定の時刻から数えるので、ずれがたまらない */
        if ((int16_t)(now - j->due) >= 0)
            j->due = now + rest;             /* 遅れすぎたら、今から数えなおす */
    }
}

/* 時計が進むまで眠る */
static void sleep_until_tick(uint16_t seen)
{
    cli();
    while (clock_ms == seen) {
        sleep_enable();
        sei();                               /* sei の次の 1 命令は割り込まれない */
        sleep_cpu();
        sleep_disable();
        cli();
    }
    sei();
}

int main(void)
{
    DDRB  = _BV(LED) | _BV(SPEAKER);
    PORTD = _BV(BUTTON);                     /* プルアップ */
    set_sleep_mode(SLEEP_MODE_IDLE);         /* 眠ってもタイマーは動く */
    start_clock();

    for (;;) {
        uint16_t now = now_ms();
        run_due_jobs(now);
        sleep_until_tick(now);
    }
}

/* ---------- ここから下が、作りたいものに合わせて書く仕事 ---------- */

/* 0.5 秒ごとに LED を反対にする */
static uint16_t blink(void)
{
    PINB = _BV(LED);                         /* PINB に 1 を書くと、その足が反対になる */
    return 500;
}

/* 5 ミリ秒ごとにボタンを見る。4 回続けて押されていたら、1 度だけ beep を起こす */
static uint16_t watch_button(void)
{
    static uint8_t history;                  /* 新しい順に右から並ぶ。1 = 押されていた */

    history <<= 1;
    if (bit_is_clear(PIND, BUTTON))
        history |= 1;
    if ((history & 0b11111) == 0b01111)      /* 離れていた → 4 回続けて押された */
        start_job(BEEP);
    return 5;
}

/* 1 ミリ秒ごとに足を反対にして 500Hz を鳴らす。100 回で終わり */
static uint16_t beep(void)
{
    static uint8_t left = 100;

    PINB = _BV(SPEAKER);
    if (--left)
        return 1;
    left = 100;                              /* 次のために戻しておく。足は 0 で終わる */
    return STOP;
}
