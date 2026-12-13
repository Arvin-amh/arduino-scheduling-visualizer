# Arduino Task Scheduling Visualizer

An Arduino Uno simulation that displays the execution order of tasks under FCFS, SJF, EDF, round-robin, and priority scheduling. An LCD identifies the selected policy and a NeoPixel matrix visualizes the schedule.

## What it does

- Computes First Come First Served, Shortest Job First, Earliest Deadline First, round robin with a two-tick quantum, and priority schedules.
- Models each task with arrival time, duration, deadline, and priority, and steps through predefined task sets.
- Draws a time-by-task schedule on a NeoPixel matrix and displays the selected policy on a character LCD.
- Handles circuit controls with interrupt-driven input and bundles a SimulIDE circuit plus firmware for reproduction.

## Repository contents

- `project/project.ino` — Task presets, scheduler implementations, display rendering, and button handling.
- `Arvin.sim1` — SimulIDE circuit.
- `project/build/arduino.avr.uno/` — Compiled firmware used for the simulation.
- `MidTermProject_Report.pdf` — Circuit and scheduler screenshots.

## Run or reproduce

Open `project/project.ino` in Arduino IDE, choose Arduino Uno, install Adafruit NeoPixel, and compile. Open `Arvin.sim1` in SimulIDE and select the exported Uno HEX in the microcontroller properties if the original firmware path needs to be updated.

## Notes

Use the circuit controls to switch scheduling policies and task presets. The report documents the expected matrix rows for comparing each policy.
