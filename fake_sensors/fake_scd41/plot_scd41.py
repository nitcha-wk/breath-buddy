"""Graph simulated air readings from fake_scd41.ino. No board needed.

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

SKETCH = Path(__file__).with_name("fake_scd41.ino")
MINUTES = 60  # how much simulated time to show

SURFACE, GRID, AXIS = "#fcfcfb", "#e1e0d9", "#c3c2b7"
TEXT, MUTED = "#0b0b0b", "#52514e"
LEFT, RIGHT, TOP, BOTTOM = 65, 40, 105, 40  # margins around the panels
GAP = 45  # space between panels, where each panel's title goes

# (name, unit, decimals, colour), in the order the values appear in each reading
PANELS = [
    ("CO2", "ppm", 0, "#257de0"),
    ("Temperature", "°C", 2, "#f47230"),
    ("Humidity", "%", 1, "#00b894"),
]


def read_interval_seconds():
    """Return INTERVAL_MS from the sketch, in seconds."""
    source = SKETCH.read_text(encoding="utf-8")
    match = re.search(r"^\s*const\s+[\w ]+?\s+INTERVAL_MS\s*=\s*(\d+)", source, re.M)
    if not match:
        raise SystemExit(f"INTERVAL_MS not found in {SKETCH}")
    return int(match.group(1)) / 1000


def drift(value, step, low, high):
    """Same as drift() in the sketch: a small random move, kept within limits."""
    value += random.randrange(-100, 101) / 100 * step
    return min(max(value, low), high)


def simulate(interval):
    """Return [(seconds, (co2, temp, humidity)), ...] using the same maths as loop()."""
    points = []
    co2, temp, humidity = 600.0, 24.0, 50.0
    stuffy_steps_left = 0
    for i in range(int(MINUTES * 60 / interval) + 1):
        # Arduino's random(a, b) excludes b, like randrange.
        if stuffy_steps_left == 0 and random.randrange(100) < 3:
            stuffy_steps_left = random.randrange(10, 30)
        if stuffy_steps_left > 0:
            co2 += random.randrange(20, 60)
            stuffy_steps_left -= 1
        else:
            co2 += (550 - co2) * 0.05
        co2 = drift(co2, 15, 400, 5000)
        temp = drift(temp, 0.1, 15, 35)
        humidity = drift(humidity, 0.5, 20, 90)
        points.append((i * interval, (co2, temp, humidity)))
    return points


def nice_step(span, target):
    """Pick a round tick step that gives about `target` ticks."""
    raw = span / target
    power = 10 ** math.floor(math.log10(raw))
    return next(m * power for m in (1, 2, 5, 10) if m * power >= raw)


class Graph(tk.Canvas):
    def __init__(self, root, points):
        super().__init__(root, width=960, height=680, bg=SURFACE, highlightthickness=0)
        self.points = points
        self.x_max = points[-1][0]
        self.scales = []  # (first tick number, last tick number, step) per panel
        for k in range(len(PANELS)):
            values = [reading[k] for _, reading in points]
            low, high = min(values), max(values)
            step = nice_step(max(high - low, 1), 3)
            self.scales.append((math.floor(low / step), math.ceil(high / step), step))
        self.bind("<Configure>", lambda event: self.draw())
        self.bind("<Motion>", self.hover)
        self.bind("<Leave>", lambda event: self.delete("hover"))

    def xy(self, k, seconds, value):
        """Convert a reading in panel k to a position on the canvas."""
        width = self.winfo_width() - LEFT - RIGHT
        gaps = GAP * (len(PANELS) - 1)
        height = (self.winfo_height() - TOP - BOTTOM - gaps) / len(PANELS)
        first, last, step = self.scales[k]
        fraction = (value / step - first) / (last - first)
        top = TOP + k * (height + GAP)
        return LEFT + seconds / self.x_max * width, top + (1 - fraction) * height

    def draw(self):
        self.delete("all")
        font = ("Segoe UI", 9)
        self.create_text(LEFT, 14, anchor="nw", fill=TEXT, font=("Segoe UI", 14, "bold"),
                         text="Simulated SCD41 room air")
        self.create_text(LEFT, 43, anchor="nw", fill=MUTED, font=font,
                         text="CO2 climbs when the room gets stuffy, then falls as it airs out. "
                              "Scales may not start at zero.")

        for k, (name, unit, _, colour) in enumerate(PANELS):
            first, last, step = self.scales[k]
            _, top = self.xy(k, 0, last * step)
            self.create_text(LEFT, top - 8, anchor="sw", fill=TEXT,
                             font=("Segoe UI", 10, "bold"), text=f"{name} ({unit})")
            for i in range(first, last + 1):
                x, y = self.xy(k, 0, i * step)
                self.create_line(x, y, self.winfo_width() - RIGHT, y,
                                 fill=AXIS if i == first else GRID)
                self.create_text(x - 8, y, anchor="e", text=f"{i * step:g}",
                                 fill=MUTED, font=font)
            line = [self.xy(k, seconds, reading[k]) for seconds, reading in self.points]
            self.create_line(line, fill=colour, width=2)

        step = nice_step(MINUTES, 6)
        for i in range(int(MINUTES / step) + 1):
            x, _ = self.xy(0, i * step * 60, 0)
            self.create_text(x, self.winfo_height() - BOTTOM + 8, anchor="n",
                             text=f"{i * step:g} min", fill=MUTED, font=font)

    def hover(self, event):
        self.delete("hover")
        width = self.winfo_width() - LEFT - RIGHT
        fraction = min(max((event.x - LEFT) / width, 0), 1)
        seconds, reading = self.points[round(fraction * (len(self.points) - 1))]
        x, _ = self.xy(0, seconds, 0)
        self.create_line(x, TOP, x, self.winfo_height() - BOTTOM, fill=AXIS, tags="hover")

        minutes, secs = divmod(int(seconds), 60)
        rows = [f"{minutes} min {secs} s"]
        for k, (name, unit, decimals, colour) in enumerate(PANELS):
            _, y = self.xy(k, seconds, reading[k])
            self.create_oval(x - 5, y - 5, x + 5, y + 5, fill=colour, outline=SURFACE,
                             width=2, tags="hover")
            rows.append(f"{name}: {reading[k]:.{decimals}f} {unit}")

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
    root.title("fake_scd41")
    root.minsize(640, 480)
    Graph(root, simulate(read_interval_seconds())).pack(fill="both", expand=True)
    root.mainloop()


if __name__ == "__main__":
    main()
