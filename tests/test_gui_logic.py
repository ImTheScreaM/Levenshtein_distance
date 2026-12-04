# -*- coding: utf-8 -*-
"""Проверка логики окна без графической среды: модуль tkinter заменяется заглушкой."""
import os, sys, types, unittest
from unittest.mock import MagicMock

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "app"))


class Var:
    def __init__(self, master=None, value=None): self.v = value
    def get(self): return self.v
    def set(self, x): self.v = x


tk = types.ModuleType("tkinter")
tk.StringVar, tk.BooleanVar = Var, Var
tk.Tk = MagicMock()
tk.messagebox = MagicMock()
ttk = types.ModuleType("tkinter.ttk")
for name in ("Frame", "Label", "Entry", "Button", "Checkbutton", "Treeview", "Scrollbar"):
    setattr(ttk, name, MagicMock())
tk.ttk = ttk
sys.modules.update({"tkinter": tk, "tkinter.ttk": ttk, "tkinter.messagebox": tk.messagebox})
import gui  # noqa: E402


class GuiLogic(unittest.TestCase):
    def setUp(self):
        self.app = gui.App(MagicMock())

    def rows(self):
        return [c.kwargs["values"] for c in self.app.tree.insert.call_args_list]

    def test_calculate(self):
        self.app.var1.set("kitten"); self.app.var2.set("sitting")
        self.app.calculate()
        self.assertEqual((self.app.var_dp.get(), self.app.var_bit.get()), ("3", "3"))
        self.assertEqual(self.rows()[0], (1, "заменить", "'k' → 's'"))
        self.assertEqual(self.rows()[-1], (7, "вставить", "'g'"))

    def test_cyrillic_and_ignore_case(self):
        self.app.var1.set("КОТ"); self.app.var2.set("кот"); self.app.var_case.set(True)
        self.app.calculate()
        self.assertEqual(self.app.var_dp.get(), "0")

    def test_swap_and_clear(self):
        self.app.var1.set("a"); self.app.var2.set("bb")
        self.app.swap()
        self.assertEqual((self.app.var1.get(), self.app.var2.get()), ("bb", "a"))
        self.app.clear()
        self.assertEqual((self.app.var1.get(), self.app.var2.get(), self.app.var_dp.get()), ("", "", "—"))

    def test_long_strings_show_note(self):
        self.app.var1.set("a" * 70); self.app.var2.set("b" * 70)
        self.app.calculate()
        self.assertEqual(self.app.var_bit.get(), "недоступно")
        self.assertIn("64", self.app.var_msg.get())

    def test_error_message(self):
        self.app.var1.set("a" * 5000); self.app.var2.set("b")
        self.app.calculate()
        self.assertIn("3000", self.app.var_msg.get())
        self.assertEqual(self.app.var_dp.get(), "—")


if __name__ == "__main__":
    unittest.main(verbosity=2)
