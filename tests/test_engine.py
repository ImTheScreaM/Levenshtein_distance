# -*- coding: utf-8 -*-
"""Тесты прикладного слоя (app/engine.py)."""
import os, sys, unittest
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "app"))
import engine


def ref(a, b):
    prev = list(range(len(b) + 1))
    for i in range(1, len(a) + 1):
        cur = [i] + [0] * len(b)
        for j in range(1, len(b) + 1):
            cur[j] = min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (a[i - 1] != b[j - 1]))
        prev = cur
    return prev[-1]


def apply_steps(a, steps):
    out, used, cost = "", 0, 0
    for name, op, src, dst in steps:
        if op in (0, 1): out += dst; used += 1; cost += op
        elif op == 2: used += 1; cost += 1
        else: out += dst; cost += 1
    return out, used, cost


class EngineTests(unittest.TestCase):
    def test_latin(self):
        r = engine.compute("kitten", "sitting")
        self.assertEqual((r["dp"], r["bit"]), (3, 3))

    def test_cyrillic_counts_symbols_not_bytes(self):
        r = engine.compute("КОТ", "КОТЫ")
        self.assertEqual((r["dp"], r["bit"]), (1, 1))
        self.assertEqual([s[0] for s in r["steps"]], ["оставить"] * 3 + ["вставить"])
        self.assertEqual(r["steps"][-1][3], "Ы")

    def test_cyrillic_replace_shows_real_chars(self):
        r = engine.compute("кот", "кит")
        self.assertEqual(r["dp"], 1)
        self.assertEqual([(s[2], s[3]) for s in r["steps"] if s[1] == 1], [("о", "и")])

    def test_case_sensitive_by_default(self):
        self.assertEqual(engine.compute("Alexey", "alexey")["dp"], 1)

    def test_ignore_case(self):
        r = engine.compute("Alexey", "alexey", ignore_case=True)
        self.assertEqual((r["dp"], r["bit"]), (0, 0))

    def test_empty(self):
        self.assertEqual(engine.compute("", "")["dp"], 0)
        self.assertEqual(engine.compute("", "абв")["dp"], 3)
        self.assertEqual(engine.compute("абв", "")["steps"][0][0], "удалить")

    def test_emoji_and_unicode(self):
        r = engine.compute("a😀b", "ab")
        self.assertEqual(r["dp"], 1)

    def test_long_first_short_second_uses_symmetry(self):
        a, b = "a" * 100, "a" * 60
        r = engine.compute(a, b)
        self.assertEqual((r["dp"], r["bit"]), (40, 40))

    def test_both_longer_than_64(self):
        r = engine.compute("a" * 70, "b" * 80)
        self.assertEqual(r["dp"], 80)
        self.assertIsNone(r["bit"])
        self.assertTrue(r["bit_note"])

    def test_too_long_input(self):
        with self.assertRaises(engine.EngineError):
            engine.compute("a" * (engine.MAX_LEN + 1), "a")

    def test_too_many_distinct_symbols(self):
        s = "".join(chr(0x400 + i) for i in range(256))
        with self.assertRaises(engine.EngineError):
            engine.compute(s, "a")

    def test_random_against_reference(self):
        import random
        random.seed(5)
        alpha = "абвгдabcё😀"
        for _ in range(1500):
            a = "".join(random.choice(alpha) for _ in range(random.randint(0, 40)))
            b = "".join(random.choice(alpha) for _ in range(random.randint(0, 70)))
            r = engine.compute(a, b)
            self.assertEqual(r["dp"], ref(a, b))
            self.assertEqual(r["bit"], ref(a, b))
            out, used, cost = apply_steps(a, r["steps"])
            self.assertEqual((out, used, cost), (b, len(a), r["dp"]))


if __name__ == "__main__":
    unittest.main(verbosity=2)
