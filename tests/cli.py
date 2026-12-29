#!/usr/bin/env python3
"""scripts/omakana の履歴、辞書、最適化を、一時フォルダと偽のエージェントで確かめる。"""
import fcntl
import json
import os
import subprocess
import tempfile
import time
import unittest
from datetime import datetime, timedelta, timezone
from pathlib import Path

CLI = Path(__file__).resolve().parent.parent / "scripts/omakana"


class Cli(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.home = Path(folder.name)
        self.state = self.home / "state/omakana"
        self.words = self.home / "data/omakana/words.tsv"
        self.prompt = self.home / "prompt"
        self.answer("[]")
        self.start = datetime(2026, 1, 5, 9, tzinfo=timezone(timedelta(hours=9)))
        self.count = 0

    def environment(self, agent=True):
        env = {k: v for k, v in os.environ.items() if not k.startswith("OMAKANA_")}
        env |= {"HOME": str(self.home), "XDG_STATE_HOME": str(self.home / "state"),
                "XDG_DATA_HOME": str(self.home / "data"), "DBUS_SESSION_BUS_ADDRESS": "unix:path=/nonexistent"}
        if agent:
            env["OMAKANA_AGENT"] = f"cat > '{self.prompt}'; . '{self.home}/agent'"
        return env

    def run_cli(self, *args, ok=True, agent=True):
        result = subprocess.run([str(CLI), *args], env=self.environment(agent), capture_output=True, text=True, timeout=30)
        self.assertEqual(result.returncode == 0, ok, result.stdout + result.stderr)
        return result.stdout + result.stderr

    def answer(self, text):
        (self.home / "answer").write_text(text)
        (self.home / "agent").write_text(f"cat '{self.home}/answer'")

    def type(self, raw, text="", candidates=(), selected=-1, event="commit", backspaces=0, app="foot"):
        self.state.mkdir(parents=True, exist_ok=True)
        self.count += 1
        entry = {"ts": (self.start + timedelta(minutes=self.count)).strftime("%Y-%m-%dT%H:%M:%S%z"),
                 "event": event, "raw": raw, "text": text, "candidates": list(candidates),
                 "selected": selected, "backspaces": backspaces, "app": app}
        with open(self.state / "history-2026-01.jsonl", "a") as file:
            file.write(json.dumps(entry, ensure_ascii=False) + "\n")

    def pick(self):
        self.type("oma-ki-", "Omarchy", ["オマーキー", "Omarchy", "おまーきー"], 1)

    def optimize_state(self):
        return json.loads(self.run_cli("status", "--json"))["optimize"]

    def test_report(self):
        self.type("kisya", "汽車", ["記者", "汽車", "きしゃ"], 1)
        self.type("junni", "順に", ["順に"], 0)
        self.type("jun'i", "順位", ["順位"], 0, backspaces=3)
        self.type("hasi", "", ["橋", "箸"], 0, event="cancel_convert")
        self.type("abc", event="cancel")
        groups = json.loads(self.run_cli("history", "report", "--json"))["groups"]
        self.assertEqual(groups["chosen"], [{"raw": "kisya", "text": "汽車", "note": "先頭: 記者", "count": 1}])
        self.assertEqual(groups["retyped"],
                         [{"raw": "junni", "text": "順に", "note": "次の入力: jun'i → 順位", "count": 1}])
        self.assertEqual(groups["cancelled"], [{"raw": "hasi", "text": "", "note": "候補: 橋 / 箸", "count": 1}])
        self.assertEqual(groups["abandoned"], [{"raw": "abc", "text": "", "note": "", "count": 1}])

    def test_words(self):
        self.run_cli("words", "add", "オマーキー", "Omarchy")
        self.run_cli("words", "add", "おまかな", "Omakana")
        self.assertEqual(self.words.read_text(), "おまかな\tOmakana\nおまーきー\tOmarchy\n")
        self.assertEqual(self.words.stat().st_mode & 0o777, 0o600)
        self.run_cli("words", "remove", "おまかな")
        self.assertEqual(self.run_cli("words"), "おまーきー\tOmarchy\n")
        self.run_cli("words", "remove", "おまかな", ok=False)
        for reading, text in [("omaki", "x"), ("あ", "x"), ("あい", "x\ty"), ("あい", "x\ny"), ("あい", ""),
                              ("あい", "あい"), ("あい", "x" * 41), ("あ" * 25, "x")]:
            self.run_cli("words", "add", reading, text, ok=False)
        self.assertEqual(self.run_cli("words"), "おまーきー\tOmarchy\n")

    def test_optimize_adds_checked_words(self):
        self.run_cli("words", "add", "じぶんの", "自分ノ")
        self.pick()
        self.answer('考えます [1] \n```json\n' + json.dumps([
            {"reading": "おまーきー", "text": "Omarchy"},
            {"reading": "おまーきー", "text": "二つ目"},
            {"reading": "じぶんの", "text": "上書き"},
            {"reading": "bad", "text": "x"}, {"reading": "あい", "text": "a\tb"}, {"text": "読みなし"},
            {"reading": ["あい"], "text": 3}]) + "\n```\n")
        self.assertIn("1語を辞書に加えました", self.run_cli("optimize"))
        self.assertEqual(self.run_cli("words"), "じぶんの\t自分ノ\nおまーきー\tOmarchy\n")
        state = self.optimize_state()
        self.assertEqual((state["result"], state["count"], state["added"], state["pending"], state["running"]),
                         ("ok", 1, [["おまーきー", "Omarchy"]], 0, False))
        # 見せた入力は、もう見せない
        self.prompt.unlink()
        self.assertIn("増えた入力がありません", self.run_cli("optimize"))
        self.assertFalse(self.prompt.exists())
        # 何も加えなかった回のあとでも、最後に加えた語を外せる
        self.pick()
        self.answer("[]")
        self.run_cli("optimize")
        self.assertEqual(self.optimize_state()["count"], 0)
        self.run_cli("optimize", "--undo")
        self.assertEqual(self.run_cli("words"), "じぶんの\t自分ノ\n")

    def test_what_the_agent_sees(self):
        self.pick()
        self.type("himitunoapuri", "普通に確定した", ["普通に確定した"], 0, app="secret-app")
        self.type("hunter2", "hunter2", backspaces=4, app="secret-app")
        self.type("password1", event="cancel")
        self.type("hasi", "", ["橋", "箸", "端", "梯"], 0, event="cancel_convert")
        shown = self.run_cli("optimize", "--show")
        self.assertFalse(self.prompt.exists())
        self.run_cli("optimize")
        self.assertEqual(shown.strip(), self.prompt.read_text().strip())
        records = shown.split("\n記録:\n")[1].split()
        self.assertEqual([json.loads(line)["kind"] for line in shown.split("\n記録:\n")[1].strip().splitlines()],
                         ["chosen", "cancelled"], records)
        for secret in ("secret-app", "hunter2", "password1", "普通に確定した", "2026-"):
            self.assertNotIn(secret, shown)

    def test_automatic_run(self):
        due = lambda: (self.prompt.unlink(missing_ok=True), self.run_cli("optimize", "--if-due"),
                       self.prompt.exists())[-1]
        for _ in range(9):
            self.pick()
        (self.state / "enabled").touch()
        self.assertFalse(due(), "初めは止まっている")
        self.run_cli("optimize", "--auto", "10")
        self.assertFalse(due(), "まだ9件")
        self.pick()
        (self.state / "enabled").unlink()
        self.assertFalse(due(), "履歴を残していない")
        (self.state / "enabled").touch()
        self.assertTrue(due())
        self.assertFalse(due(), "数え直す")
        for _ in range(10):
            self.pick()
        self.run_cli("optimize", "--auto", "off")
        self.assertFalse(due())
        for bad in ("0", "9", "-5", "many", "9999999"):
            self.run_cli("optimize", f"--auto={bad}", ok=False)

    def test_failure(self):
        (self.state).mkdir(parents=True)
        (self.state / "enabled").touch()
        self.run_cli("optimize", "--auto", "10")
        for _ in range(10):
            self.pick()
        (self.home / "agent").write_text("echo 'not signed in' >&2; exit 3")
        self.assertIn("not signed in", self.run_cli("optimize", "--if-due", ok=False))
        state = self.optimize_state()
        self.assertEqual((state["result"], state["reason"], state["error"], state["pending"]),
                         ("failed", "agent", "not signed in", 10))
        self.answer("[]")
        self.prompt.unlink()
        self.run_cli("optimize", "--if-due")
        self.assertFalse(self.prompt.exists(), "自動では、しばらく試さない")
        self.run_cli("optimize")
        self.assertEqual(self.optimize_state()["result"], "ok")
        self.pick()
        for text in ("I could not find any.", "[1, 2", '{"reading": "あい"}'):
            self.answer(text)
            self.assertIn("答えを読めませんでした", self.run_cli("optimize", ok=False))
            self.assertEqual(self.optimize_state()["reason"], "unreadable")
        self.assertEqual(self.run_cli("words"), "")

    def test_one_at_a_time(self):
        self.pick()
        with open(self.state / "optimize.lock", "w") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            self.assertTrue(self.optimize_state()["running"])
            self.assertIn("もう動いています", self.run_cli("optimize", ok=False))
            self.run_cli("optimize", "--if-due")
            self.run_cli("optimize", "--undo", ok=False)
        self.assertFalse(self.prompt.exists())

    def test_stopping_also_stops_the_agent(self):
        self.pick()
        (self.home / "agent").write_text(f"echo $$ > '{self.home}/pid'; sleep 20")
        process = subprocess.Popen([str(CLI), "optimize"], env=self.environment(), stdout=subprocess.DEVNULL)
        pid = self.home / "pid"
        for _ in range(100):
            if pid.exists() and pid.read_text().strip():
                break
            time.sleep(0.05)
        self.assertTrue(self.optimize_state()["running"])
        process.terminate()
        process.wait(10)
        self.assertRaises(ProcessLookupError, os.killpg, int(pid.read_text()), 0)
        state = self.optimize_state()
        self.assertEqual((state["running"], state["pending"]), (False, 1))

    def test_removed_words_are_not_shown_as_added(self):
        self.pick()
        self.answer('[{"reading": "おまーきー", "text": "Omarchy"}, {"reading": "おまかな", "text": "Omakana"}]')
        self.assertEqual(self.optimize_state()["corrected"], 1)
        self.run_cli("optimize")
        self.run_cli("words", "remove", "おまーきー", "Omarchy")
        state = self.optimize_state()
        self.assertEqual((state["added"], state["corrected"]), ([["おまかな", "Omakana"]], 0))
        self.run_cli("optimize", "--undo")
        self.assertEqual(self.run_cli("words"), "")

    def test_nothing_to_send(self):
        self.assertIn("入力履歴がありません", self.run_cli("optimize"))
        self.type("konnnichiha", "こんにちは", ["こんにちは"], 0)
        self.assertIn("加える語はありませんでした", self.run_cli("optimize"))
        self.assertFalse(self.prompt.exists())
        self.assertEqual(self.optimize_state()["pending"], 0)

    def test_agent_that_cannot_run(self):
        tools = self.home / "bin"
        tools.mkdir()
        (tools / "omarchy-default-agent").write_text("#!/bin/sh\necho freebuff\n")
        (tools / "omarchy-default-agent").chmod(0o755)
        path = os.environ["PATH"]
        os.environ["PATH"] = f"{tools}:{path}"
        self.addCleanup(os.environ.__setitem__, "PATH", path)
        self.pick()
        self.assertIn("freebuff", self.run_cli("optimize", ok=False, agent=False))
        state = json.loads(self.run_cli("status", "--json", agent=False))["optimize"]
        self.assertEqual((state["agent"], state["supported"]), ("freebuff", False))


if __name__ == "__main__":
    unittest.main()
