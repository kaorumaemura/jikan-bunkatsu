#!/usr/bin/env python3
"""ホームページを作る: 教科書.md・main.c と site/ から docs/ へ。  python3 site/build.py"""
import html, re, shutil
from pathlib import Path
R = Path(__file__).resolve().parent.parent; OUT = R / 'docs'; OUT.mkdir(exist_ok=True)
E = lambda s: html.escape(s, quote=False)
MOTO = 'https://okgnz.web.fc2.com/uso2/index.htm'

def inline(s):
    o = ''
    for p in re.split(r'(`[^`]+`)', s):
        o += f'<code>{E(p[1:-1]).replace(chr(92) + "|", "|")}</code>' if p[:1] == '`' else re.sub(r'\*\*(.+?)\*\*', r'<strong>\1</strong>', E(p))
    return o

def md(text):
    L = text.split('\n'); o = []; i = 0
    while i < len(L):
        l = L[i]; j = i + 1
        if l.startswith('```'):
            while not L[j].startswith('```'): j += 1
            o.append('<pre tabindex="0"><code>' + E('\n'.join(L[i + 1:j])) + '</code></pre>'); j += 1
        elif l.startswith('|'):
            while j < len(L) and L[j].startswith('|'): j += 1
            r = [[inline(c.strip()) for c in re.split(r'(?<!\\)\|', x)[1:-1]] for x in L[i:j]]
            assert len({len(x) for x in r}) == 1, r
            row = lambda x, t: '<tr>' + ''.join(f'<{t}>{c}</{t}>' for c in x) + '</tr>'
            o.append('<div class="scroll"><table><thead>' + row(r[0], 'th') + '</thead><tbody>' + ''.join(row(x, 'td') for x in r[2:]) + '</tbody></table></div>')
        elif m := re.match(r'(#+) (?:(\d+)\. )?(.*)', l):
            k = len(m[1]); o.append(f'<h{k}' + (f' id="k{m[2]}"' if m[2] else '') + f'>{m[2] + ". " if m[2] else ""}{inline(m[3])}</h{k}>')
        elif re.match(r'\d+\. ', l):
            while j < len(L) and re.match(r'\d+\. ', L[j]): j += 1
            o.append('<ol>' + ''.join('<li>' + inline(x.split('. ', 1)[1]) + '</li>' for x in L[i:j]) + '</ol>')
        elif l.strip() and l != '---':
            while j < len(L) and L[j].strip() and not re.match(r'```|\||#|\d+\. ', L[j]): j += 1
            o.append('<p>' + inline(''.join(L[i:j])) + '</p>')
        i = j
    return '\n'.join(o)

def page(name, title, body, js=''):
    nav = ''.join(f'<a href="{u}"{" aria-current=page" if u == name or name.startswith("ramen") and u == "ramen.html" else ""}>{t}</a>' for u, t in [('index.html', 'はじめ'), ('kyokasho.html', '教科書'), ('code.html', 'プログラム'), ('ramen.html', '作例: ラーメンタイマー')])
    (OUT / name).write_text(f'''<!DOCTYPE html>
<html lang="ja"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{title}</title><link rel="stylesheet" href="style.css"></head><body>
{body.replace("<!--nav-->", f"<nav>{nav}</nav>")}
<footer class="band y"><div class="in">「タイマーで数えて、仕事を順番に呼ぶ」という考え方は、大湯健介さんの RTOS <a href="{MOTO}">USO</a> で学びました。プログラムと教科書は、新しく書いたものです。<br>MIT ライセンス。自由に使えます。使って起きたことの責任は負いません。<a href="https://github.com/kaorumaemura/jikan-bunkatsu">GitHub</a><br>作った人: kaorumaemura。AI の Claude Code といっしょに作りました。</div></footer>
{js}</body></html>
''')

px = lambda n: 100 + 34 * (n - 1 if n < 15 else 28 - n)
pins = ''.join(f'<rect x="{px(n) - 5}" y="{250 if n < 15 else 150}" width="10" height="20" fill="#b9bcc0"/><text x="{px(n)}" y="{243 if n < 15 else 184}" fill="#cfcabb" font-size="13" text-anchor="middle">{n}</text>' for n in range(1, 29))
gnd = lambda x, y: f'<path d="M{x - 12} {y}h24M{x - 7} {y + 6}h14M{x - 3} {y + 12}h6" stroke="#17150c" stroke-width="3"/>'
SVG = f'''<svg viewBox="60 0 540 430" role="img" aria-label="ATmega168P に LED、ボタン、圧電スピーカーをつないだ図">
<defs><radialGradient id="g"><stop offset="0" stop-color="#ff3b2e" stop-opacity=".85"/><stop offset="1" stop-color="#ff3b2e" stop-opacity="0"/></radialGradient></defs>
<g fill="none" stroke="#17150c" stroke-width="3"><path d="M{px(19)} 150V72H376M346 72H300V96"/><path d="M{px(4)} 270V318M{px(4)} 368V384"/><path d="M{px(14)} 270V312M{px(14)} 372V384"/></g>
{gnd(300, 96)}{gnd(px(4), 384)}{gnd(px(14), 384)}
<rect x="{px(19) - 9}" y="92" width="18" height="40" rx="5" fill="#e8d3a2" stroke="#17150c" stroke-width="2"/><path d="M{px(19) - 8} 102h16M{px(19) - 8} 110h16" stroke="#e07a1f" stroke-width="4"/><path d="M{px(19) - 8} 118h16" stroke="#7a4a21" stroke-width="4"/>
<text x="{px(19) + 18}" y="118" font-size="16" fill="#17150c">330Ω</text>
<circle id="glow" cx="361" cy="58" r="58" fill="url(#g)"/>
<path id="dome" d="M341 78V50a20 20 0 0 1 40 0V78z" fill="#8f2a22"/><path d="M349 70V50a12 12 0 0 1 6-10" stroke="#fff" stroke-opacity=".6" stroke-width="4" fill="none" stroke-linecap="round"/><rect x="336" y="76" width="50" height="8" rx="2" fill="#6d1d17"/>
<text x="428" y="64" font-size="18" font-weight="700" fill="#17150c">LED</text>
{pins}<rect x="78" y="168" width="486" height="84" rx="5" fill="none"/>
<text x="321" y="219" font-size="23" fill="#e9e5d6" text-anchor="middle" letter-spacing="2">ATMEGA168P</text>
<g id="sw" role="button" tabindex="0" aria-label="ボタン" style="cursor:pointer;touch-action:none"><rect x="{px(4) - 34}" y="318" width="68" height="50" rx="5" fill="#3a3a3d"/><g id="cap"><rect x="{px(4) - 19}" y="306" width="38" height="28" rx="5" fill="#d2261b"/><rect x="{px(4) - 19}" y="306" width="38" height="8" rx="4" fill="#ff6a5c"/></g></g>
<text x="{px(4) + 46}" y="350" font-size="18" font-weight="700" fill="#17150c">ボタン</text>
<circle cx="{px(14)}" cy="342" r="32" fill="#b98a2b"/><circle id="disc" cx="{px(14)}" cy="342" r="21" fill="#e9dfae"/>
<g id="wave" fill="none" stroke="#d2261b" stroke-width="5" stroke-linecap="round" style="opacity:0"><path d="M{px(14) - 44} 322a30 30 0 0 0 0 40M{px(14) - 57} 312a48 48 0 0 0 0 60"/></g>
<text x="{px(14) - 82}" y="406" font-size="18" font-weight="700" fill="#17150c" text-anchor="middle">圧電スピーカー</text></svg>'''
SVG = SVG.replace(pins, f'<rect x="78" y="168" width="486" height="84" rx="5" fill="#26262a"/><path d="M78 198a12 12 0 0 1 0 24z" fill="#4a4a50"/><circle cx="92" cy="234" r="4" fill="#55555c"/>{pins}')

def load(path, page_, count):
    """教科書を読んで、(見出し, 目次を作る関数, 本文) を返す"""
    book = path.read_text(); ch = re.findall(r'^## (\d+)\. (.*)$', book, re.M); assert len(ch) == count, len(ch)
    h1, rest = md(re.sub(r'\| 章 \| 内容 \|\n(\|.*\n)+', '', book)).split('</h1>', 1)
    toc = lambda p: '<ul class="toc">' + ''.join(f'<li><a href="{p}#k{n}">{n}. {inline(t)}</a></li>' for n, t in ch) + '</ul>'
    return h1, toc, rest

h1, toc, rest = load(R / '教科書.md', 'kyokasho.html', 11)
HERO = """static uint16_t blink(void)
{
    PINB = _BV(LED);     /* LED を反対にする */
    return 500;          /* 500 ミリ秒後に、また呼んで */
}"""
page('index.html', '時間分割処理', f'''
<header class="band y"><div class="in"><!--nav--><div class="hero"><div><h1>時間分割処理</h1>
<p>小さなマイコン 1 つで、LED とボタンとスピーカーを同時に動かします。プログラムは全部で 498 バイトです。</p>
<p>赤いボタンを押してみてください。本物のマイコンと同じ順番で動きます。</p>
<div class="go"><a class="btn main" href="kyokasho.html">教科書を読む</a><a class="btn" href="code.html">プログラムを見る</a></div></div>
<div>{SVG}<div class="ctl"><button type="button" id="press">ボタンを押す</button><button type="button" id="slow" aria-pressed="false">50 倍ゆっくり</button></div>
<ul class="tasks">{"".join(f'<li id="t{i}"><span>{n}</span><b></b></li>' for i, n in enumerate(["LED を反対にする仕事", "ボタンを見る仕事", "音を鳴らす仕事"]))}</ul></div></div></div></header>
<main><section class="band"><div class="in two"><div><h2>決まりは 1 つだけ</h2>
<p>少し働いて、「次は何ミリ秒後に呼んでほしいか」を返す。それだけです。</p>
<p>待っているあいだ、マイコンは空いています。その時間に、ほかの仕事が動きます。</p></div>
<pre tabindex="0"><code>{E(HERO)}</code></pre></div></section>
<section class="band" style="padding-top:0"><div class="in"><h2>教科書</h2><p>前の半分は使い方、後ろの半分は中のしくみです。練習問題と答えもあります。</p>{toc("kyokasho.html")}</div></section>
<section class="band y"><div class="in saku"><div><h2>作例: ラーメンタイマー</h2><p style="margin:0">同じ部品のまま、押した回数が分の数になるタイマーです（1 分から 6 分まで）。できあがりはチャルメラでお知らせします。</p></div><a class="btn main" href="ramen.html">動かしてみる</a></div></section>
<section class="band"><div class="in two"><div><h2>つなぎ方</h2>{md("""| 足 | つなぐもの |
|---|---|
| 7、20 | VCC（7 と 8 の間に 0.1µF） |
| 8、22 | GND |
| 1 | 10kΩ を通して VCC |
| 19 | 330Ω と LED を通して GND |
| 4 | ボタンを通して GND |
| 14 | 圧電スピーカーを通して GND |""")}<p>ATmega168 と 328P も同じ足です。</p></div>
<div><h2>確かめたこと</h2>{md((R / 'site/kakunin.md').read_text())}</div></div></section></main>''', '<script src="app.js"></script>')
page('kyokasho.html', '時間分割処理の教科書', f'<header class="band y"><div class="in"><!--nav-->{h1}</h1>{toc("")}</div></header><main class="band"><article class="book">{rest}</article></main>')
page('code.html', '時間分割処理のプログラム', f'<header class="band y"><div class="in"><!--nav--><h1>プログラム（main.c）</h1><p>このファイル 1 つで全部です。後ろの 3 つの関数が「仕事」です。</p><a class="btn main" href="main.c" download>main.c を保存する</a></div></header><main class="band"><div class="in"><pre tabindex="0"><code>{E((R / "main.c").read_text())}</code></pre></div></main>')

CUP = '''<svg class="cup" viewBox="0 0 250 190" role="img" aria-label="カップラーメン"><path d="M40 62h170l-22 118a10 10 0 0 1-10 8H72a10 10 0 0 1-10-8z" fill="#d2261b"/><path d="M160 62h50l-22 118a10 10 0 0 1-10 8h-32z" fill="#a81a12"/><path d="M47 98h156l-6 32H53z" fill="#fff"/><path d="M152 98h51l-6 32h-49z" fill="#e6e0cf"/><text x="123" y="122" text-anchor="middle" font-size="23" font-weight="700" fill="#17150c">ラーメン</text>
<g id="men" style="display:none"><ellipse cx="125" cy="62" rx="85" ry="17" fill="#7a3b12"/><path d="M62 62q12-12 24 0t24 0 24 0 24 0 24 0M72 70q12-9 24 0t24 0 24 0 24 0" fill="none" stroke="#ffe59a" stroke-width="6" stroke-linecap="round"/><circle cx="160" cy="58" r="11" fill="#fff"/><circle cx="160" cy="58" r="5" fill="#ff9d3b"/><path d="M95 38q-10-12 0-22M125 34q-10-13 0-26M155 38q-10-12 0-22" fill="none" stroke="#fff" stroke-width="6" stroke-linecap="round"/></g>
<g id="lid"><ellipse cx="125" cy="62" rx="89" ry="18" fill="#17150c"/><ellipse cx="125" cy="59" rx="89" ry="18" fill="#fff"/><ellipse cx="125" cy="59" rx="70" ry="12" fill="none" stroke="#d2261b" stroke-width="4"/></g></svg>'''
rh, rtoc, rrest = load(R / 'ramen/教科書.md', 'ramen-kyokasho.html', 10)
page('ramen.html', 'ラーメンタイマー', f'''
<header class="band y"><div class="in"><!--nav--><div class="hero"><div><h1>ラーメンタイマー</h1>
<p>ボタン 1 つ、LED 1 つ、圧電スピーカー 1 つ。押した回数が、そのまま分の数になります。1 分から 6 分まで選べます。できあがりはチャルメラでお知らせします。</p>
<div class="go"><a class="btn main" href="ramen-kyokasho.html">教科書を読む</a><a class="btn" href="ramen-code.html">プログラムを見る</a></div>{CUP}</div>
<div>{SVG}<div class="ctl"><button type="button" id="press">ボタンを押す</button><button type="button" id="fast" aria-pressed="false">60 倍はやく</button></div>
<p class="now"><b id="st">休み</b><span id="nt">ボタンを押すと始まります</span></p></div></div></div></header>
<main><section class="band"><div class="in two"><div><h2>使い方</h2>{md("""| 操作 | 動き |
|---|---|
| 続けて 2 回押す | 2 分 |
| 続けて 3 回押す | 3 分 |
| 続けて 6 回押す | 6 分（これがいちばん長い時間） |
| 動いているときに 1 秒押しつづける | 取り消し |
| チャルメラ中に押す | 音が止まる |

決まると、「ピッ」が分の数だけ鳴ります。動いているあいだは、LED が残りの分の数だけ光ります。""")}</div>
<div><h2>確かめたこと</h2>{md((R / "site/ramen-kakunin.md").read_text())}</div></div></section>
<section class="band" style="padding-top:0"><div class="in"><h2>ラーメンタイマーの教科書</h2><p>つなぎ方、ボタン 1 つで時間を選ぶ方法、チャルメラの楽譜、電池の節約まで。練習問題と答えもあります。</p>{rtoc("ramen-kyokasho.html")}</div></section></main>''', '<script src="ramen.js"></script>')
page('ramen-kyokasho.html', 'ラーメンタイマーの教科書', f'<header class="band y"><div class="in"><!--nav-->{rh}</h1>{rtoc("")}</div></header><main class="band"><article class="book">{rrest}</article></main>')
page('ramen-code.html', 'ラーメンタイマーのプログラム', f'<header class="band y"><div class="in"><!--nav--><h1>ラーメンタイマーのプログラム</h1><p>このファイル 1 つで全部です。</p><a class="btn main" href="ramen-main.c" download="main.c">main.c を保存する</a></div></header><main class="band"><div class="in"><pre tabindex="0"><code>{E((R / "ramen/main.c").read_text())}</code></pre></div></main>')
shutil.copy(R / 'ramen/main.c', OUT / 'ramen-main.c'); shutil.copy(R / 'site/ramen.js', OUT)
for f in (R / 'site/style.css', R / 'site/app.js', R / 'main.c'): shutil.copy(f, OUT)
for f in OUT.glob('*.html'):   # リンク切れを調べる
    for u in re.findall(r'(?:href|src)="([^"]+)"', f.read_text()):
        if u.startswith('http'): continue
        a, _, k = u.partition('#'); t = OUT / (a or f.name)
        assert t.exists() and (not k or f'id="{k}"' in t.read_text()), (f.name, u)
print('OK', *sorted(p.name for p in OUT.iterdir()))
