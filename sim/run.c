// 時間分割処理の試験（make sim から使う。simavr + libsimavr-dev）
// - PD2（ボタン）を、決めた時刻に押す・離す
// - PB5（LED）と PB0（ブザー）が変わった時刻と間隔を調べる
// 使い方: run <elf> <全体の秒> [押す秒:離す秒 ...]
#include <stdio.h>
#include <stdlib.h>
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/avr_ioport.h>

static avr_t *avr;

typedef struct {
	const char *name;
	int seen;
	double last, min, max;   // 前に変わった時刻と、間隔の最小・最大（ms）
	unsigned long n;         // 変わった回数
} pin_t;

static pin_t led = { .name = "LED" }, buz = { .name = "ブザー" };

static double now_ms(void)
{
	return avr->cycle * 1000.0 / avr->frequency;
}

static void show_beep(void)
{
	if (buz.n)
		printf("%9.3f ms  ブザー終わり: %lu 回変化、間隔 %.4f〜%.4f ms\n",
		       buz.last, buz.n, buz.min, buz.max);
	buz.n = 0;
	buz.seen = 0;
}

static void changed(struct avr_irq_t *irq, uint32_t value, void *param)
{
	pin_t *p = param;
	double t = now_ms();
	if (avr->cycle == 0 || irq->value == value) return;
	if (p->seen) {
		double d = t - p->last;
		if (p->n == 1 || d < p->min) p->min = d;
		if (p->n == 1 || d > p->max) p->max = d;
	} else if (p == &buz) {
		printf("%9.3f ms  ブザー始まり\n", t);
	}
	if (p == &led) printf("%9.3f ms  LED = %u\n", t, value);
	p->seen = 1;
	p->last = t;
	p->n++;
}

int main(int argc, char *argv[])
{
	elf_firmware_t fw = {0};
	if (argc < 3 || elf_read_firmware(argv[1], &fw) != 0) {
		fprintf(stderr, "使い方: %s elf 全体の秒 [押す秒:離す秒 ...]\n", argv[0]);
		return 1;
	}
	avr = avr_make_mcu_by_name(getenv("SIM_MCU") ? getenv("SIM_MCU") : "atmega328p");
	if (!avr) return 1;
	avr_init(avr);
	avr_load_firmware(avr, &fw);
	avr->frequency = getenv("SIM_FREQ") ? atol(getenv("SIM_FREQ")) : 16000000;
	avr->log = LOG_ERROR;

	avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 5), changed, &led);
	avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 0), changed, &buz);
	avr_irq_t *btn = avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 2);
	avr_raise_irq(btn, 1);

	double end = atof(argv[2]) * 1000, on = 0, off = 0;
	int next = 3, step = 0;   // step: 0 = 次を読む、1 = 押すのを待つ、2 = 離すのを待つ
	while (now_ms() < end) {
		if (step == 0 && next < argc && sscanf(argv[next++], "%lf:%lf", &on, &off) == 2) step = 1;
		if (step == 1 && now_ms() >= on * 1000) {
			printf("%9.3f ms  ---- ボタンを押す（%.0f ms 間）\n", now_ms(), (off - on) * 1000);
			avr_raise_irq(btn, 0);
			step = 2;
		}
		if (step == 2 && now_ms() >= off * 1000) {
			avr_raise_irq(btn, 1);
			step = 0;
		}
		int s = avr_run(avr);
		if (s == cpu_Done || s == cpu_Crashed) {
			printf("マイコンが止まりました\n");
			return 1;
		}
		if (buz.n && now_ms() - buz.last > 10) show_beep();
	}
	printf("LED の間隔 %.4f〜%.4f ms（%lu 回）\n", led.min, led.max, led.n);
	return 0;
}
