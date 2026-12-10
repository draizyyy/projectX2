import csv
import math
import tkinter as tk

from pathlib import Path
from matplotlib.figure import Figure
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
from matplotlib.ticker import FixedLocator, FuncFormatter

project = Path(__file__).resolve().parent.parent

with open(project / "benchmark.csv", encoding="utf-8") as file:
    rows = [
        tuple(map(float, row))
        for row in list(csv.reader(file))[1:]
    ]

if len(rows) != 20:
    raise ValueError("Эксперимент не завершён: ожидается 20 точек")

(
    n,
    unique_build,
    repeated_build,
    existing_linear,
    existing_indexed,
    missing_linear,
    missing_indexed,
    repeated_linear,
    repeated_indexed,
    ascending,
    descending,
    random
) = zip(*rows)

scenarios = [
    (
        "Существующий файл",
        existing_linear,
        existing_indexed,
        unique_build
    ),
    (
        "Отсутствующий файл",
        missing_linear,
        missing_indexed,
        unique_build
    ),
    (
        "Повторяющиеся имена",
        repeated_linear,
        repeated_indexed,
        repeated_build
    )
]

fig = Figure(
    figsize=(13, 17),
    dpi=100,
    constrained_layout=True
)

axes = fig.subplots(4, 2).ravel()

for i, (name, linear, indexed, build) in enumerate(scenarios):
    ax = axes[i]

    ax.plot(n, linear, "-o", label="Линейный поиск")
    ax.plot(n, indexed, "--o", label="Индексированный поиск")

    ax.set_title(name)
    ax.set_ylabel("Время запроса, мкс")
    ax.set_yscale("log")

    ax.set_ylim(
        min(existing_indexed + missing_indexed + repeated_indexed) * 0.7,
        max(existing_linear + missing_linear + repeated_linear) * 1.5
    )

axes[3].plot(n, unique_build, "-o",
             label="Уникальные имена")

axes[3].plot(n, repeated_build, "--o",
             label="Повторяющиеся имена")

axes[3].set_title("Построение индекса")
axes[3].set_ylabel("Время, мс")

for name, linear, indexed, build in scenarios:
    speedup = [
        a / b if b > 0 else math.nan
        for a, b in zip(linear, indexed)
    ]

    break_even = [
        math.ceil(t * 1000 / (a - b))
        if a > b else math.nan
        for t, a, b in zip(build, linear, indexed)
    ]

    axes[4].plot(n, speedup, "-o", label=name)
    axes[5].plot(n, break_even, "-o", label=name)

axes[4].set_title("Ускорение индексированного поиска")
axes[4].set_ylabel("Коэффициент ускорения")
axes[4].set_yscale("log")

axes[5].set_title("Окупаемость построения индекса")
axes[5].set_ylabel("Количество запросов")

orders = [
    ("Прямой порядок", ascending),
    ("Обратный порядок", descending),
    ("Случайный порядок", random)
]

for name, times in orders:
    axes[6].plot(n, times, "-o", label=name)

    per_operation = [
        t * 1e6 / count
        for t, count in zip(times, n)
    ]

    axes[7].plot(n, per_operation, "-o", label=name)

axes[6].set_title("Построение индекса: порядок вставки")
axes[6].set_ylabel("Суммарное время, мс")

axes[7].set_title("Среднее время вставки")
axes[7].set_ylabel("Время, нс/файл")

ticks = [
    100, 200, 500,
    1000, 2000, 5000,
    10000, 20000, 50000, 100000
]

for ax in axes:
    ax.set_xscale("log")
    ax.set_xlabel("Количество файлов")

    ax.xaxis.set_major_locator(FixedLocator(ticks))

    ax.xaxis.set_major_formatter(
        FuncFormatter(
            lambda x, pos:
            f"{x / 1000:g}k" if x >= 1000 else f"{x:g}"
        )
    )

    ax.grid(alpha=0.3)
    ax.legend(fontsize=9)
    ax.tick_params(labelsize=10)

fig.suptitle(
    "Исследование эффективности индексирования файлов\n"
    "20 точек, 5 повторов, 1000 запросов за повтор",
    fontsize=18
)

fig.savefig(project / "benchmark.png", dpi=200)

window = tk.Tk()
window.title("Исследование производительности")
window.geometry("1350x850")

frame = tk.Frame(window)
frame.pack(fill=tk.BOTH, expand=True)

canvas = tk.Canvas(frame, highlightthickness=0)

vertical = tk.Scrollbar(
    frame,
    orient=tk.VERTICAL,
    command=canvas.yview
)

horizontal = tk.Scrollbar(
    frame,
    orient=tk.HORIZONTAL,
    command=canvas.xview
)

canvas.configure(
    yscrollcommand=vertical.set,
    xscrollcommand=horizontal.set
)

vertical.pack(side=tk.RIGHT, fill=tk.Y)
horizontal.pack(side=tk.BOTTOM, fill=tk.X)
canvas.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)

plot = FigureCanvasTkAgg(fig, master=canvas)
plot.draw()

widget = plot.get_tk_widget()

canvas.create_window(
    (0, 0),
    window=widget,
    anchor="nw",
    width=1300,
    height=1700
)

canvas.configure(scrollregion=(0, 0, 1300, 1700))

window.bind_all(
    "<MouseWheel>",
    lambda event: canvas.yview_scroll(
        -int(event.delta / 120) * 3,
        "units"
    )
)

window.mainloop()