Библиотека edit_distance: расстояние редактирования и предписание преобразования
=============================================================================

Запуск приложения (окно):
  Windows : двойной щелчок по run_app.bat  (нужны Python 3 с Tkinter и gcc/MinGW)
  Linux   : ./run_app.sh                   (пакет python3-tk, gcc)
  macOS   : ./run_app.sh

Если библиотека ещё не собрана, приложение попытается собрать её само.
Вручную:  make shared   (или build_windows.bat в Windows без make)

Сборка и тесты:
  make            библиотека, консольная утилита, динамическая библиотека
  make test       фиксированные и случайные тесты
  make bench      измерение времени работы
  make build      Сборка всего проэкта,а потом запуск через консоль ./build/ed
  make sanitize   проверка на утечки памяти и неопределённое поведение
  python3 tests/test_engine.py       тесты прикладного слоя
  python3 tests/test_gui_logic.py    проверка логики окна без графики

Один исполняемый файл (Windows), по желанию:
  pip install pyinstaller
  pyinstaller --onefile --windowed --name EditDistance --add-binary "build\edit_distance.dll;." app\gui.py
