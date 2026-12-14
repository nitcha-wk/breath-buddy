"""Graph simulated dust readings from fake_pms7003.ino. No board needed.

Run this file to open the graph. Hover over it to read exact values. Every run
is different because the readings are random.

INTERVAL_MS is read from the .ino. The formula in simulate() is a copy of
loop() in the .ino: if you edit loop(), edit simulate() to match.
"""

import math
import random
import re
import tkinter as tk
from pathlib import Path

SKETCH = Path(__file__).with_name("fake_pms7003.ino")
MINUTES = 10  # how much simulated time to show

SURFACE, GRID, AXIS = "#fcfcfb", "#e1e0d9", "#c3c2b7"
TEXT, MUTED = "#0b0b0b", "#52514e"
LEFT, RIGHT, TOP, BOTTOM = 65, 40, 100, 55  # margins around the plot

# (name, colour), in the order the values appear in each reading
SERIES = [("PM1.0", "#257de0"), ("PM2.5", "#f47230"), ("PM10", "#00b894")]


def read_interval_seconds():
    """Return INTERVAL_MS from the sketch, in seconds."""
    source = SKETCH.read_text(encoding="utf-8")
    match = re.search(r"^\s*const\s+[\w ]+?\s+INTERVAL_MS\s*=\s*(\d+)", source, re.M)
    if not match:
        raise SystemExit(f"INTERVAL_MS not found in {SKETCH}")
    return int(match.group(1)) / 1000


def simulate(interval):
    """Return [(seconds, (pm1_0, pm2_5, pm10)), ...] using the same maths as loop()."""
    points = []
    base = 10.0
    spike = 0.0
    for i in range(int(MINUTES * 60 / interval) + 1):
        # Arduino's random(a, b) excludes b, like randrange.
        if spike < 1 and random.randrange(100) < 2:
            spike = random.randrange(50, 150)
        spike *= 0.93
        base = min(max(base + random.randrange(-10, 11) / 10, 2.0), 40.0)
        pm2_5 = int(base + spike)
        points.append((i * interval, (pm2_5 * 7 // 10, pm2_5, pm2_5 * 13 // 10)))
    return points


def nice_step(span, target):
    """Pick a round tick step that gives about `target` ticks."""
    raw = span / target
    power = 10 ** math.floor(math.log10(raw))
    return next(m * power for m in (1, 2, 5, 10) if m * power >= raw)


class Graph(tk.Canvas):
    def __init__(self, root, points):
        super().__init__(root, width=960, height=480, bg=SURFACE, highlightthickness=0)
        self.points = points
        self.x_max = points[-1][0]
        peak = max(max(values) for _, values in points)
        self.y_step = nice_step(peak, 5)
        self.y_max = math.ceil(peak / self.y_step) * self.y_step
        self.bind("<Configure>", lambda event: self.draw())
        self.bind("<Motion>", self.hover)
        self.bind("<Leave>", lambda event: self.delete("hover"))

    def xy(self, seconds, value):
        width = self.winfo_width() - LEFT - RIGHT
        height = self.winfo_height() - TOP - BOTTOM
        return LEFT + seconds / self.x_max * width, TOP + (1 - value / self.y_max) * height

    def draw(self):
        self.delete("all")
        font = ("Segoe UI", 9)
        self.create_text(LEFT, 14, anchor="nw", fill=TEXT, font=("Segoe UI", 14, "bold"),
                         text="Simulated PMS7003 dust level")
        self.create_text(LEFT, 43, anchor="nw", fill=MUTED, font=font,
                         text="µg/m³. Sudden jumps are cooking or smoke, then the air clears.")

        x = LEFT
        for name, colour in SERIES:
            self.create_line(x, 76, x + 18, 76, fill=colour, width=3)
            label = self.create_text(x + 24, 76, anchor="w", text=name, fill=TEXT, font=font)
            x = self.bbox(label)[2] + 20

        for i in range(round(self.y_max / self.y_step) + 1):
            value = i * self.y_step
            x, y = self.xy(0, value)
            self.create_line(x, y, self.winfo_width() - RIGHT, y, fill=GRID if i else AXIS)
            self.create_text(x - 8, y, anchor="e", text=f"{value:g}", fill=MUTED, font=font)

        step = nice_step(MINUTES, 10)
        for i in range(int(MINUTES / step) + 1):
            x, y = self.xy(i * step * 60, 0)
            self.create_text(x, y + 6, anchor="n", text=f"{i * step:g} min",
                             fill=MUTED, font=font)

        for k, (_, colour) in enumerate(SERIES):
            line = [self.xy(seconds, values[k]) for seconds, values in self.points]
            self.create_line(line, fill=colour, width=2)

    def hover(self, event):
        self.delete("hover")
        width = self.winfo_width() - LEFT - RIGHT
        fraction = min(max((event.x - LEFT) / width, 0), 1)
        seconds, values = self.points[round(fraction * (len(self.points) - 1))]
        x, _ = self.xy(seconds, 0)
        self.create_line(x, TOP, x, self.winfo_height() - BOTTOM, fill=AXIS, tags="hover")
        for (_, colour), value in zip(SERIES, values):
            _, y = self.xy(seconds, value)
            self.create_oval(x - 5, y - 5, x + 5, y + 5, fill=colour, outline=SURFACE,
                             width=2, tags="hover")

        minutes, secs = divmod(int(seconds), 60)
        rows = [f"{minutes} min {secs} s"]
        rows += [f"{name}: {value} µg/m³" for (name, _), value in zip(SERIES, values)]
        on_right = x > self.winfo_width() / 2
        label = self.create_text(x - 14 if on_right else x + 14, TOP + 8,
                                 anchor="ne" if on_right else "nw", fill=TEXT,
                                 font=("Segoe UI", 10, "bold"), tags="hover",
                                 text="\n".join(rows))
        x0, y0, x1, y1 = self.bbox(label)
        box = self.create_rectangle(x0 - 6, y0 - 4, x1 + 6, y1 + 4, fill=SURFACE,
                                    outline=AXIS, tags="hover")
        self.tag_lower(box, label)


def main():
    root = tk.Tk()
    root.title("fake_pms7003")
    root.minsize(640, 320)
    Graph(root, simulate(read_interval_seconds())).pack(fill="both", expand=True)
    root.mainloop()


if __name__ == "__main__":
    main()
