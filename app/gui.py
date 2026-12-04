"Оконное приложение для вычисления расстояния редактирования."

import tkinter as tk
from tkinter import ttk, messagebox

import engine

TAGS = {0: ("keep", "#666666"), 1: ("replace", "#b36b00"),
        2: ("delete", "#b00020"), 3: ("insert", "#1b7f3b")}


class App:
    def __init__(self, root):
        self.root = root
        root.title("Расстояние редактирования")
        root.minsize(520, 460)

        self.var1 = tk.StringVar()
        self.var2 = tk.StringVar()
        self.var_case = tk.BooleanVar(value=False)
        self.var_dp = tk.StringVar(value="—")
        self.var_bit = tk.StringVar(value="—")
        self.var_msg = tk.StringVar(value="")

        frame = ttk.Frame(root, padding=12)
        frame.pack(fill="both", expand=True)
        frame.columnconfigure(1, weight=1)
        frame.rowconfigure(6, weight=1)

        ttk.Label(frame, text="Строка 1:").grid(row=0, column=0, sticky="w", pady=3)
        self.entry1 = ttk.Entry(frame, textvariable=self.var1, font=("Segoe UI", 12))
        self.entry1.grid(row=0, column=1, sticky="ew", pady=3)
        ttk.Label(frame, text="Строка 2:").grid(row=1, column=0, sticky="w", pady=3)
        self.entry2 = ttk.Entry(frame, textvariable=self.var2, font=("Segoe UI", 12))
        self.entry2.grid(row=1, column=1, sticky="ew", pady=3)

        buttons = ttk.Frame(frame)
        buttons.grid(row=3, column=0, columnspan=2, sticky="w", pady=6)
        ttk.Button(buttons, text="Рассчитать", command=self.calculate).pack(side="left")
        ttk.Button(buttons, text="Поменять местами", command=self.swap).pack(side="left", padx=6)
        ttk.Button(buttons, text="Очистить", command=self.clear).pack(side="left")

        ttk.Label(frame, text="Динамическое программирование:").grid(row=4, column=0, columnspan=2, sticky="w")
        ttk.Label(frame, textvariable=self.var_dp, font=("Segoe UI", 14, "bold")).grid(row=4, column=1, sticky="e")
        ttk.Label(frame, text="Битовый алгоритм Майерса:").grid(row=5, column=0, columnspan=2, sticky="w")
        ttk.Label(frame, textvariable=self.var_bit, font=("Segoe UI", 14, "bold")).grid(row=5, column=1, sticky="e")

        table = ttk.Frame(frame)
        table.grid(row=6, column=0, columnspan=2, sticky="nsew", pady=(8, 4))
        table.columnconfigure(0, weight=1)
        table.rowconfigure(0, weight=1)
        self.tree = ttk.Treeview(table, columns=("n", "op", "chars"), show="headings", height=8)
        self.tree.heading("n", text="№")
        self.tree.heading("op", text="Операция")
        self.tree.heading("chars", text="Символы")
        self.tree.column("n", width=50, anchor="center")
        self.tree.column("op", width=140)
        self.tree.column("chars", width=200)
        for name, color in TAGS.values():
            self.tree.tag_configure(name, foreground=color)
        scroll = ttk.Scrollbar(table, orient="vertical", command=self.tree.yview)
        self.tree.configure(yscrollcommand=scroll.set)
        self.tree.grid(row=0, column=0, sticky="nsew")
        scroll.grid(row=0, column=1, sticky="ns")

        ttk.Label(frame, textvariable=self.var_msg, foreground="#b00020",
                  wraplength=480).grid(row=7, column=0, columnspan=2, sticky="w")

        root.bind("<Return>", lambda event: self.calculate())
        self.entry1.focus_set()

    def _clear_result(self):
        for item in self.tree.get_children():
            self.tree.delete(item)
        self.var_dp.set("—")
        self.var_bit.set("—")
        self.var_msg.set("")

    def calculate(self):
        self._clear_result()
        try:
            res = engine.compute(self.var1.get(), self.var2.get(), self.var_case.get())
        except engine.EngineError as err:
            self.var_msg.set(str(err))
            return
        self.var_dp.set(str(res["dp"]))
        if res["bit"] is None:
            self.var_bit.set("недоступно")
            self.var_msg.set("Битовый алгоритм: " + res["bit_note"] + ".")
        else:
            self.var_bit.set(str(res["bit"]))
        for number, (name, op, src, dst) in enumerate(res["steps"], start=1):
            if op == 1:
                chars = "'%s' → '%s'" % (src, dst)
            elif op == 3:
                chars = "'%s'" % dst
            else:
                chars = "'%s'" % src
            self.tree.insert("", "end", values=(number, name, chars), tags=(TAGS[op][0],))

    def swap(self):
        first, second = self.var1.get(), self.var2.get()
        self.var1.set(second)
        self.var2.set(first)
        self.calculate()

    def clear(self):
        self.var1.set("")
        self.var2.set("")
        self._clear_result()
        self.entry1.focus_set()


def main():
    try:
        engine.get_library()
    except engine.EngineError as err:
        root = tk.Tk()
        root.withdraw()
        messagebox.showerror("Ошибка запуска", str(err))
        return
    root = tk.Tk()
    App(root)
    root.mainloop()


if __name__ == "__main__":
    main()
