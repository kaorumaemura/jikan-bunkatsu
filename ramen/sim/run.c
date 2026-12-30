// ラーメンタイマーの試験（simavr）。待ち時間を飛ばすので、数分のタイマーも数秒で終わる
// 使い方: run <elf> <全体の秒> [押す秒:離す秒 ...]
// 音は「高さ・長さ」、LED は「何回光ったか」にまとめて出す。ボタンは、はじめの 3ms だけ 1ms ごとにふるえる
#include <stdio.h>
#include <stdlib.h>
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/avr_ioport.h>

static avr_t *avr;
static double frozen;   // 深い眠りで時計が止まっていた秒
static double t_on, t_last, led_t;
static unsigned long n;
static int led_n;

static double now(void) { return (double)avr->cycle / avr->frequency + frozen; }
static void no_wait(avr_t *a, avr_cycle_count_t c) { (void)a; (void)c; }

static void speaker(struct avr_irq_t *i, uint32_t v, void *p)
{
	(void)p;
	if (i->value == v || !avr->cycle) return;
	if (!n++) t_on = now();
	t_last = now();
}
static void sound_end(void)
{
	if (n > 1) printf("%8.3f 秒  音 %4.0f Hz  %4.0f ms\n", t_on, (n - 1) / 2.0 / (t_last - t_on), (t_last - t_on) * 1000);
	n = 0;
}
static void led(struct avr_irq_t *i, uint32_t v, void *p)
{
	(void)p;
	if (i->value == v || !v || !avr->cycle) return;
	led_n++; led_t = now();
}

int main(int argc, char *argv[])
{
	elf_firmware_t fw = {0};
	if (argc < 3 || elf_read_firmware(argv[1], &fw)) return 1;
	avr = avr_make_mcu_by_name("atmega168p");
	avr_init(avr);
	avr_load_firmware(avr, &fw);
	avr->frequency = getenv("SIM_FREQ") ? atol(getenv("SIM_FREQ")) : 1000000;
	avr->sleep = no_wait;
	avr->log = LOG_ERROR;
	avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 0), speaker, NULL);
	avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 5), led, NULL);
	avr_irq_t *btn = avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 2);
	avr_raise_irq(btn, 1);

	double end = atof(argv[2]), a = 0, b = 0;
	int next = 3, have = 0, level = 1, deep = 0, woke;
	while (now() < end) {
		double t = now();
		if (!have && next < argc) have = sscanf(argv[next++], "%lf:%lf", &a, &b) == 2;
		int want = 1;
		if (have && t >= a && t < b) want = t - a < .003 ? (int)((t - a) * 1000) & 1 : 0;
		if (have && t >= b) have = 0;
		woke = 0;
		if (want != level) {
			if (!want && t - a >= .003) printf("%8.3f 秒  ---- ボタン %.0f ms\n", a, (b - a) * 1000);
			avr_raise_irq(btn, level = want);
			// PCICR（0x68）と PCMSK2（0x6D）の両方で PD2 を選んでいるときだけ起きる
			woke = (avr->data[0x68] & 4) && (avr->data[0x6D] & 4);
		}
		// 本物は深い眠りでタイマーも止まる。simavr は止めないので、ここで止める
		if (deep && !woke) { frozen += .0001; continue; }
		if (woke) deep = 0;
		int s = avr_run(avr);
		if (s == cpu_Done || s == cpu_Crashed) { printf("止まった\n"); return 1; }
		if (n && now() - t_last > .004) sound_end();
		if (led_n && now() - led_t > 1) { printf("%8.3f 秒  LED が %d 回光った\n", led_t, led_n); led_n = 0; }
		// 深い眠りの印: SMCR（0x53）の SM = 010
		int d = s == cpu_Sleeping && (avr->data[0x53] & 0x0E) == 0x04;
		if (d && !deep) printf("%8.3f 秒  深く眠る\n", now());
		if (s == cpu_Sleeping) deep = d;
	}
	return 0;
}
