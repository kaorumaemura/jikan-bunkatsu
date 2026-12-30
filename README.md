# 時間分割処理

小さなマイコン 1 つで、いくつもの仕事を同時に動かすしくみです。C 言語で、全部で 498 バイトです。

**ホームページと教科書: https://kaorumaemura.github.io/jikan-bunkatsu/**

仕事は関数 1 つで書きます。少し働いて、「次は何ミリ秒後に呼んでほしいか」を返します。

```c
static uint16_t blink(void)
{
    PINB = _BV(LED);     /* LED を反対にする */
    return 500;          /* 500 ミリ秒後に、また呼んで */
}
```

## 使い方

| すること | コマンド |
|---|---|
| 作る | `make CHIP=168p MHZ=1` |
| PC で試す（simavr） | `make sim CHIP=168p MHZ=1` |
| チップに書く（HIDaspx） | `make flash CHIP=168p MHZ=1` |
| Arduino に書く（USB ケーブル） | `make upload`（Nano は `BOARD=nano`） |
| ホームページを作る | `python3 site/build.py` |

`MHZ` は 1・8・16 のどれか。チップのクロックに合わせます。
Arduino に HIDaspx で書くと、ブートローダーが消えます。`make upload` を使ってください。

つなぎ方は `main.c` のはじめ、しくみは [教科書.md](教科書.md) にあります。

## 確かめたこと

- 実機: ATmega168P（内蔵 1MHz）で、LED・ボタン・圧電スピーカーが動いた（2026-12-30）
- シミュレーター: ATmega168P（1・8MHz）と 328P（16MHz）
- Arduino の基板は、実機ではまだ試していない

## 作例: ラーメンタイマー（`ramen/`）

同じ部品のまま、押した回数が分の数になるタイマーです（1〜6 分）。ATmega168P（内蔵 1MHz）用、1298 バイト。
[動くページ](https://kaorumaemura.github.io/jikan-bunkatsu/ramen.html)、[教科書](ramen/教科書.md)。`ramen` フォルダで `make sim`・`make flash`。
シミュレーターで全部の操作を確認ずみ。実機では 1 分のタイマーを確認（2〜6 分・取り消し・時計のずれはまだ）。

## お礼

「タイマーで数えて、仕事を順番に呼ぶ」という考え方は、大湯健介さんの RTOS [USO](https://okgnz.web.fc2.com/uso2/index.htm) で学びました。プログラムと教科書は、新しく書いたものです。

## ライセンス

[MIT](LICENSE)。自由に使えます。使って起きたことの責任は負いません。

プログラムと教科書は、AI の Claude Code といっしょに作りました。
