"Прикладной слой: подключение библиотеки edit_distance через ctypes."

import ctypes
import os
import subprocess
import sys

ED_OK, ED_ERR_NULL_ARG, ED_ERR_MALLOC, ED_ERR_TOO_LONG = 0, 1, 2, 3
OP_NAMES = {0: "оставить", 1: "заменить", 2: "удалить", 3: "вставить"}
MAX_PATTERN = 64        # ограничение битового алгоритма
MAX_LEN = 3000          # ограничение длины строки в приложении
MAX_ALPHABET = 255      # различных символов в паре строк (1 байт на символ)


class EngineError(Exception):
    """Ошибка, текст которой можно показать пользователю."""


class Step(ctypes.Structure):          # соответствует ed_step_t
    _fields_ = [("op", ctypes.c_int),
                ("src", ctypes.c_ubyte),
                ("dst", ctypes.c_ubyte)]


class Path(ctypes.Structure):          # соответствует ed_path_t
    _fields_ = [("items", ctypes.POINTER(Step)),
                ("count", ctypes.c_size_t)]


# ---------- загрузка библиотеки ----------
def _library_name():
    if sys.platform.startswith("win"):
        return "edit_distance.dll"
    if sys.platform == "darwin":
        return "libedit_distance.dylib"
    return "libedit_distance.so"


def _search_dirs():
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.dirname(here)
    dirs = [here, os.path.join(here, "build"), os.path.join(root, "build"), root]
    if getattr(sys, "frozen", False) and hasattr(sys, "_MEIPASS"):
        dirs.insert(0, sys._MEIPASS)
    return dirs


def _try_build(target):
    """Если библиотеки нет, пробуем собрать её установленным компилятором."""
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    src = [os.path.join(root, "src", n) for n in ("ed_common.c", "ed_dp.c", "ed_bitpar.c")]
    if not all(os.path.exists(s) for s in src):
        return False
    os.makedirs(os.path.dirname(target), exist_ok=True)
    flags = ["-shared", "-DED_BUILD_DLL", "-static-libgcc"] if sys.platform.startswith("win") \
        else (["-dynamiclib", "-fPIC"] if sys.platform == "darwin" else ["-shared", "-fPIC"])
    for cc in ("gcc", "cc", "clang"):
        try:
            cmd = [cc, "-std=c11", "-O2", "-I" + os.path.join(root, "include"),
                   "-I" + os.path.join(root, "src")] + flags + src + ["-o", target]
            if subprocess.run(cmd, capture_output=True).returncode == 0:
                return True
        except OSError:
            continue
    return False


def load_library():
    name = _library_name()
    for d in _search_dirs():
        path = os.path.join(d, name)
        if os.path.exists(path):
            return _bind(ctypes.CDLL(path))
    target = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build", name)
    if _try_build(target):
        return _bind(ctypes.CDLL(target))
    raise EngineError("Не найдена библиотека %s.\nСоберите её командой make shared "
                      "(или build_windows.bat в Windows)." % name)


def _bind(lib):
    """Описание сигнатур функций: без него ctypes не знает типов аргументов."""
    lib.ed_levenshtein_distance.argtypes = [ctypes.c_char_p, ctypes.c_char_p,
                                            ctypes.POINTER(ctypes.c_uint32)]
    lib.ed_levenshtein_distance.restype = ctypes.c_int
    lib.ed_levenshtein_path.argtypes = [ctypes.c_char_p, ctypes.c_char_p,
                                        ctypes.POINTER(Path), ctypes.POINTER(ctypes.c_uint32)]
    lib.ed_levenshtein_path.restype = ctypes.c_int
    lib.ed_bitparallel_distance.argtypes = [ctypes.c_char_p, ctypes.c_char_p,
                                            ctypes.POINTER(ctypes.c_uint32)]
    lib.ed_bitparallel_distance.restype = ctypes.c_int
    lib.ed_path_free.argtypes = [ctypes.POINTER(Path)]
    lib.ed_path_free.restype = None
    lib.ed_status_message.argtypes = [ctypes.c_int]
    lib.ed_status_message.restype = ctypes.c_char_p
    return lib


_lib = None


def get_library():
    global _lib
    if _lib is None:
        _lib = load_library()
    return _lib


# ---------- подготовка данных ----------
def normalize(text, ignore_case):
    if not ignore_case:
        return text
    return "".join(c.lower() if len(c.lower()) == 1 else c for c in text)


def encode_pair(a, b):
    """Библиотека работает с байтами. Чтобы кириллица и любые другие символы
    считались как один символ, каждому различному символу пары строк
    назначается свой однобайтовый код (1..255)."""
    alphabet = sorted(set(a) | set(b))
    if len(alphabet) > MAX_ALPHABET:
        raise EngineError("В двух строках более %d различных символов." % MAX_ALPHABET)
    code = {ch: i + 1 for i, ch in enumerate(alphabet)}
    back = {v: k for k, v in code.items()}
    return bytes(code[c] for c in a), bytes(code[c] for c in b), back


def _check(lib, status):
    if status != ED_OK:
        raise EngineError(lib.ed_status_message(status).decode("utf-8"))


# ---------- основная функция ----------
def compute(a, b, ignore_case=False):
    """Возвращает словарь: dp, bit (или None), bit_note, steps [(операция, символы)]."""
    if len(a) > MAX_LEN or len(b) > MAX_LEN:
        raise EngineError("Строка длиннее %d символов." % MAX_LEN)
    a, b = normalize(a, ignore_case), normalize(b, ignore_case)
    lib = get_library()
    ea, eb, back = encode_pair(a, b)

    dist = ctypes.c_uint32(0)
    path = Path(None, 0)
    _check(lib, lib.ed_levenshtein_path(ea, eb, ctypes.byref(path), ctypes.byref(dist)))
    steps = []
    try:
        for i in range(path.count):
            s = path.items[i]
            steps.append((OP_NAMES[s.op], s.op, back.get(s.src, ""), back.get(s.dst, "")))
    finally:
        lib.ed_path_free(ctypes.byref(path))

    # расстояние симметрично: образцом берём более короткую строку
    pat, txt = (ea, eb) if len(ea) <= len(eb) else (eb, ea)
    bit, note = None, ""
    if len(pat) > MAX_PATTERN:
        note = "обе строки длиннее %d символов" % MAX_PATTERN
    else:
        bd = ctypes.c_uint32(0)
        _check(lib, lib.ed_bitparallel_distance(pat, txt, ctypes.byref(bd)))
        bit = bd.value
    return {"dp": dist.value, "bit": bit, "bit_note": note, "steps": steps}
