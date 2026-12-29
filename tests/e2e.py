#!/usr/bin/env python3
"""動いている fcitx5 にキーを送り、確定した文字列を確かめる。tests/e2e.sh から呼ぶ。"""
import subprocess
import sys
import time

from gi.repository import Gio, GLib

CONTROLLER = "org.fcitx.Fcitx.Controller1"
CONTEXT = "org.fcitx.Fcitx.InputContext1"
CAPS_LOCK = 2
PREEDIT, FORMATTED_PREEDIT, SURROUNDING_TEXT = 1 << 1, 1 << 4, 1 << 6
KEYS = {"<sp>": 0x20, "<cr>": 0xFF0D, "<esc>": 0xFF1B, "<tab>": 0xFF09, "<left>": 0xFF51,
        "<shift>": 0xFFE1, "<kp3>": 0xFFB3}

bus = Gio.bus_get_sync(Gio.BusType.SESSION)
loop = GLib.MainContext.default()
commits = []
failures = 0


def call(path, interface, method, args=None):
    return bus.call_sync("org.fcitx.Fcitx5", path, interface, method, args, None, 0, 20000, None)


def pump():
    for _ in range(4):
        while loop.pending():
            loop.iteration(False)
        time.sleep(0.005)


def on_signal(_bus, _sender, _path, _interface, name, args):
    if name == "CommitString":
        commits.append(args.unpack()[0])


def connect():
    for _ in range(200):
        try:
            call("/controller", CONTROLLER, "CurrentInputMethod")
            break
        except GLib.Error:
            time.sleep(0.1)
    bus.signal_subscribe(None, CONTEXT, None, None, None, 0, on_signal)
    path, _ = call("/org/freedesktop/portal/inputmethod", "org.fcitx.Fcitx.InputMethod1",
                   "CreateInputContext", GLib.Variant("(a(ss))", ([("program", "omakana-e2e")],))).unpack()
    call(path, CONTEXT, "SetCapability",
         GLib.Variant("(t)", (PREEDIT | FORMATTED_PREEDIT | SURROUNDING_TEXT,)))
    call(path, CONTEXT, "FocusIn")
    call("/controller", CONTROLLER, "SetCurrentIM", GLib.Variant("(s)", ("omakana",)))
    call("/controller", CONTROLLER, "Activate")
    return path


def around(text):
    """カーソルの前にある文字を、アプリの代わりに知らせる。"""
    call(context, CONTEXT, "SetSurroundingText", GLib.Variant("(suu)", (text, len(text), len(text))))


def check(want, *keys, passed="", caps=False):
    """keys を打ち、確定した文字列と、アプリに素通しした文字を確かめる。"""
    global failures
    commits.clear()
    through = ""
    for group in keys:
        for symbol in [KEYS[group]] if group in KEYS else map(ord, group):
            state = CAPS_LOCK if caps else 0
            handled = call(context, CONTEXT, "ProcessKeyEvent",
                           GLib.Variant("(uuubu)", (symbol, 0, state, False, 0))).unpack()[0]
            if not handled and symbol < 128:
                through += chr(symbol)
            pump()
    if commits != want or through != passed:
        failures += 1
        print("NG", " ".join(keys), "want", want, repr(passed), "got", commits, repr(through))


def test_conversion():
    check(["githubの"], "githubno", "<cr>")
    check(["githubの草"], "githubnokusa", "<sp>", "<cr>")
    check(["apiを呼ぶ"], "apiwoyobu", "<sp>", "<cr>")
    check(["slackで連絡する"], "slackderennrakusuru", "<sp>", "<cr>")
    check(["にほんごかしないkとがある"], "nihonngokasinaiktogaaru", "<cr>")
    check(["日本語化しないことがある"], "nihonngokasinaikotogaaru", "<sp>", "<cr>")
    check(["こんにちは"], "konnnichiha", "<sp>", "<cr>")
    check(["富士山"], "fujisann", "<sp>", "<cr>")
    check(["githubの後ろ/前"], "githubnousiro/mae", "<sp>", "<cr>")
    check(["会議:10時"], "kaigi:10ji", "<sp>", "<cr>")
    check(["使う（仮）"], "tukau(kari)", "<sp>", "<cr>")
    check(["使う", "（仮）"], "tukau", "<sp>", "(kari)", "<sp>", "<cr>")
    check(["仮)"], "(", "kari)", "<sp>", "<cr>", passed="(")
    check(["API（カリ）を使う"], "API(kari)wotukau", "<sp>", "<cr>")
    check(["main() "], "main()", "<sp>")
    check(["file_name "], "file_name", "<sp>")
    check(["don't "], "don't", "<sp>")
    check(["src/main "], "src/main", "<sp>")
    check(["GitHub "], "GitHub", "<sp>")
    around("hello ")
    check(["を使う"], "wotukau", "<sp>", "<cr>")
    check(["wotukau"], "wotukau", "<tab>", "<cr>")
    around("")
    check(["朝7時に起きる"], "asa7jiniokiru", "<sp>", "<cr>")
    check(["MP3を聴く"], "MP3wokiku", "<sp>", "<cr>")
    check(["バージョン2.0"], "ba-jonn2.0", "<sp>", "<cr>")
    check(["IMEを使っている認識できる？"], "IMEwotukatteiruninnsikidekiru?", "<sp>", "<cr>")
    check(["汽車"], "kisya", "<sp>", "2")
    check(["汽車で"], "kisyade", "<sp>", "<sp>", "<cr>")
    check(["熱かった"], "atukatta", "<sp>", "2")
    check(["帰る"], "kaeru", "<sp>", "4")
    check(["言った"], "itta", "<sp>", "<cr>")
    check(["githubの汽車"], "githubnokisya", "<sp>", "2")
    check(["robloxの"], "robloxno", "<cr>")
    check(["robloxの本は"], "robloxnohonnha", "<sp>", "<cr>")
    check(["コミット"], "komitto", "<sp>", "<cr>")
    check(["こういうことも起こる"], "kouiukotomookoru", "<sp>", "<cr>")
    check(["進めてください"], "susumetekudsai", "<sp>", "<cr>")
    check(["日本語化しないことがある"], "nihonngokasinaiktogaaru", "<sp>", "<cr>")
    check(["IDE的な"], "IDEtekna", "<sp>", "<cr>")
    check(["ください"], "kudsai", "<sp>", "<cr>")
    check(["ありがとう"], "arigtaou", "<sp>", "<cr>")
    check(["このpcに入ってる"], "konopcnihaitteru", "<sp>", "<cr>")
    check(["kudsai"], "kudsai", "<sp>", "2")
    check(["kubectl "], "kubectl", "<sp>")
    check(["svelte "], "svelte", "<sp>")
    check(["robloxの"], "robloxno", "<sp>", "<cr>")
    check(["日本語"], "NIHONNGO", "<sp>", "<cr>", caps=True)
    check(["にほんご"], "NIHONNGO", "<cr>", caps=True)
    check(["NPM "], "NPM", "<sp>", caps=True)
    check(["githubの草"], "GITHUBNOKUSA", "<sp>", "<cr>", caps=True)
    check(["進めてください"], "SUSUMETEKUDSAI", "<sp>", "<cr>", caps=True)
    check(["IMEを使う"], "imeWOTUKAU", "<sp>", "<cr>", caps=True)
    check(["NPM "], "NPM", "<sp>")
    check(["API"], "API", "<cr>")
    check(["npm "], "npm", "<sp>")
    check(["順位"], "junni", "<sp>", "<cr>")
    check(["順位は"], "junniha", "<sp>", "<cr>")
    check(["日本の順位は"], "nihonnnojunniha", "<sp>", "<cr>")
    check(["プラグインに"], "puraguinnni", "<sp>", "<cr>")
    check(["自分の"], "jibunnno", "<sp>", "<cr>")
    check(["todo系"], "todokei", "<sp>", "<cr>")
    check(["todo "], "todo", "<sp>")
    check(["todoを追加"], "todowotuika", "<sp>", "<cr>")
    check(["todoリスト"], "todorisuto", "<sp>", "<cr>")
    check(["iPhone版"], "iPhonebann", "<sp>", "<cr>")
    check(["file名"], "filemei", "<sp>", "<cr>")
    check(["server側"], "servergawa", "<sp>", "<cr>")
    check(["commit前"], "commitmae", "<sp>", "<cr>")
    check(["届かない"], "todokanai", "<sp>", "<cr>")
    check(["届けて"], "todokete", "<sp>", "<cr>")
    check(["このPCだと"], "konoPCdato", "<sp>", "<cr>")
    # 知っている英単語とファイル名は、打ち間違いとして直さない
    check(["このgitの部分だけ"], "konogitnobubunndake", "<sp>", "<cr>")
    check(["操作にhookをかけて"], "sousanihookwokakete", "<sp>", "<cr>")
    check(["git操作の度に"], "gitsousanotabini", "<sp>", "<cr>")
    check(["llam.cppの"], "llam.cppno", "<cr>")
    check(["llam.cpp "], "llam.cpp", "<sp>")
    # 読みと合わない変換は、区切って変換し直す。元の変換も候補に残す
    check(["それは消しておいて"], "sorehakesiteoite", "<sp>", "<cr>")
    check(["数字分析関連"], "suujibunnsekikannrenn", "<sp>", "<cr>")
    check(["数自分説明関連"], "suujibunnsekikannrenn", "<sp>", "2")
    check(["アナログ時計"], "anarogudokei", "<sp>", "<cr>")
    # かなとして読める打ち間違い。変換が読みどおりなら、直した案は2番目
    check(["ダウンロード数"], "daunnrodo-suu", "<sp>", "<cr>")
    check(["表示してほしい"], "hyoujisitehoii", "<sp>", "2")
    check(["ソースの"], "so-sunno", "<sp>", "2")
    check(["縮む"], "tijimu", "<sp>", "2")
    check(["プッシュしておいて"], "pussyusiteoiet", "<sp>", "<cr>")
    check(["重なってるプラグインがあれば"], "kasanatterupuraguinngaareba", "<sp>", "<cr>")
    check(["ツールということもあるよ"], "tu-rutoiukotomoaruyo", "<sp>", "<cr>")
    check(["使う", "。"], "tukau", "<sp>", ".")
    check(["使う", "、", "使う", "。"], "tukau", "<sp>", "<cr>", ",", "tukau", "<sp>", "<cr>", ".")
    check(["つかう", "！", "？"], "tukau", "<cr>", "!", "<shift>", "?")
    check(["GitHub "], "GitHub", "<sp>", ".", passed=".")
    check(["API"], "API", "<cr>", ".", passed=".")
    check(["使う"], "tukau", "<sp>", "<cr>", " ", ".", passed=" .")
    check([], "3.5", passed="3.5")
    check(["つかう。"], "tukau.", "<cr>")
    check(["使う", "（仮）", "。"], "tukau", "<sp>", "(kari)", "<sp>", ".")
    around("日本語")
    check(["。"], "<left>", ".")
    around("abc")
    check([], "<left>", ".", passed=".")
    around("")
    check([], "<left>", ".", passed=".")


def test_learning():
    check(["記者"], "kisya", "<sp>", "<cr>")
    check(["汽車"], "kisya", "<sp>", "2")
    check(["汽車"], "kisya", "<sp>", "<cr>")
    check(["記者に"], "kisyani", "<sp>", "<cr>")
    check(["汽車に"], "kisyani", "<sp>", "2")


def test_learned():
    """test_learning のあと、fcitx5 を起動し直しても覚えているか。"""
    check(["汽車"], "kisya", "<sp>", "<cr>")
    check(["記者"], "kisya", "<sp>", "2")
    check(["記者"], "kisya", "<sp>", "<cr>")


def test_words():
    """自分の辞書に加えた語が、fcitx5 を起動し直さなくても、単独でも文の中でも出るか。"""
    words = lambda *args: subprocess.run(["scripts/omakana", "words", *args], check=True, stdout=subprocess.DEVNULL)
    check(["オマーキー"], "oma-ki-", "<sp>", "<cr>")
    words("add", "おまーきー", "Omarchy")
    words("add", "ぜんず", "zenz")
    words("add", "ので", "Node")
    check(["Omarchy"], "oma-ki-", "<sp>", "<cr>")
    check(["Omarchyの設定"], "oma-ki-nosettei", "<sp>", "<cr>")
    check(["新しいOmarchyを使う"], "atarasiioma-ki-wotukau", "<sp>", "<cr>")
    check(["githubのOmarchy"], "githubnooma-ki-", "<sp>", "<cr>")
    check(["Omarchyでzenzを使う"], "oma-ki-dezennzuwotukau", "<sp>", "<cr>")
    check(["Node"], "node", "<sp>", "<cr>")
    check(["使うので"], "tukaunode", "<sp>", "<cr>")  # 短い語は文の中では使わない
    # 選び直したものは、辞書より先に出す
    check(["オマーキー"], "oma-ki-", "<sp>", "2")
    check(["オマーキー"], "oma-ki-", "<sp>", "<cr>")
    words("remove", "ぜんず")
    check(["全図"], "zennzu", "<sp>", "<cr>")


context = connect()
{"conversion": test_conversion, "learning": test_learning, "learned": test_learned, "words": test_words}[sys.argv[1]]()
print(f"{sys.argv[1]}: {failures} failures")
sys.exit(failures != 0)
