"""Graph the simulated light readings from fake_bh1750.ino. No board needed.

Run this file to open the graph. Hover over it to read exact values.

The constants (DAY_LENGTH_MS, MAX_DAY_LUX, ...) are read from the .ino, so
changing them there changes the graph. The formula in simulate() is a copy of
loop() in the .ino: if you edit loop(), edit simulate() to match.
"""

import math
import random
import re
import tkinter as tk
from pathlib import Path

SKETCH = Path(__file__).with_name("fake_bh1750.ino")
DAYS = 2  # how many simulated days to show

SURFACE, GRID, AXIS = "#fcfcfb", "#e1e0d9", "#c3c2b7"
TEXT, MUTED, LINE = "#0b0b0b", "#52514e", "#2a78d6"
LEFT, RIGHT, TOP, BOTTOM = 65, 40, 75, 55  # margins around the plot


def read_constants():
    """Return every numeric `const` in the sketch as {name: value}."""
    pattern = r"^\s*const\s+[\w ]+?\s+(\w+)\s*=\s*([\d.]+)"
    source = SKETCH.read_text(encoding="utf-8")
    return {name: float(value) for name, value in re.findall(pattern, source, re.M)}


def simulate(c):
    """Return [(seconds, lux), ...] using the same maths as loop()."""
    points = []
    ms = 0.0
    while ms <= DAYS * c["DAY_LENGTH_MS"]:
        day_phase = (ms % c["DAY_LENGTH_MS"]) / c["DAY_LENGTH_MS"]
        sun = -math.cos(day_phase * 2 * math.pi)
        lux = c["NIGHT_LUX"]
        if sun > 0:
            lux += sun * c["MAX_DAY_LUX"]
        # Arduino's random(a, b) excludes b, like randrange.
        lux *= 1 + random.randrange(-5, 6) / 100
        if sun <= 0 and random.randrange(100) < 5:
            lux = random.randrange(150, 300)
        points.append((ms / 1000, min(max(lux, 0.0), 65535.0)))
        ms += c["INTERVAL_MS"]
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
        peak = max(lux for _, lux in points)
        self.y_step = nice_step(peak, 5)
        self.y_max = math.ceil(peak / self.y_step) * self.y_step
        self.bind("<Configure>", lambda event: self.draw())
        self.bind("<Motion>", self.hover)
        self.bind("<Leave>", lambda event: self.delete("hover"))

    def xy(self, seconds, lux):
        width = self.winfo_width() - LEFT - RIGHT
        height = self.winfo_height() - TOP - BOTTOM
        return LEFT + seconds / self.x_max * width, TOP + (1 - lux / self.y_max) * height

    def draw(self):
        self.delete("all")
        font = ("Segoe UI", 9)
        self.create_text(LEFT, 14, anchor="nw", fill=TEXT, font=("Segoe UI", 14, "bold"),
                         text="Simulated BH1750 light level")
        self.create_text(LEFT, 43, anchor="nw", fill=MUTED, font=font,
                         text="Lux. Short spikes at night are the lamp switching on.")

        for i in range(round(self.y_max / self.y_step) + 1):
            lux = i * self.y_step
            x, y = self.xy(0, lux)
            self.create_line(x, y, self.winfo_width() - RIGHT, y, fill=GRID if i else AXIS)
            self.create_text(x - 8, y, anchor="e", text=f"{lux:g}", fill=MUTED, font=font)

        quarter = self.x_max / DAYS / 4
        for i in range(DAYS * 4 + 1):
            x, y = self.xy(i * quarter, 0)
            name = {0: "midnight", 2: "noon"}.get(i % 4, "")
            self.create_text(x, y + 6, anchor="n", justify="center", fill=MUTED, font=font,
                             text=f"{i * quarter:g} s\n{name}")

        self.create_line([self.xy(*p) for p in self.points], fill=LINE, width=2)

    def hover(self, event):
        self.delete("hover")
        width = self.winfo_width() - LEFT - RIGHT
        fraction = min(max((event.x - LEFT) / width, 0), 1)
        seconds, lux = self.points[round(fraction * (len(self.points) - 1))]
        x, y = self.xy(seconds, lux)
        self.create_line(x, TOP, x, self.winfo_height() - BOTTOM, fill=AXIS, tags="hover")
        self.create_oval(x - 5, y - 5, x + 5, y + 5, fill=LINE, outline=SURFACE,
                         width=2, tags="hover")
        on_right = x > self.winfo_width() / 2
        label = self.create_text(x - 14 if on_right else x + 14, TOP + 8,
                                 anchor="ne" if on_right else "nw", fill=TEXT,
                                 font=("Segoe UI", 10, "bold"), tags="hover",
                                 text=f"{lux:.1f} lux at {seconds:g} s")
        x0, y0, x1, y1 = self.bbox(label)
        box = self.create_rectangle(x0 - 6, y0 - 4, x1 + 6, y1 + 4, fill=SURFACE,
                                    outline=AXIS, tags="hover")
        self.tag_lower(box, label)


def main():
    root = tk.Tk()
    root.title("fake_bh1750")
    root.minsize(640, 320)
    Graph(root, simulate(read_constants())).pack(fill="both", expand=True)
    root.mainloop()


if __name__ == "__main__":
    main()
