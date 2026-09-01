# automated-compression-device

\# Automated Compression Device



Research project for automated mechanical compression testing of agar samples

and TPU lattice structures.



\## Current System



\- Arduino UNO R4 WiFi

\- 2 × CBX1605 linear stages with NEMA23 stepper motors

\- 2 × DM542 stepper drivers

\- HX711 load-cell amplifier

\- Load cell

\- 24 V motor power supply

\- Emergency-stop circuit planned



\## Current Status



\### Verified

\- Single linear actuator operation

\- DM542 + NEMA23 motor control

\- 2000 pulses/revolution

\- 400 steps/mm

\- Approximately 200 mm usable stage travel

\- Software homing

\- Absolute positioning

\- Position/displacement tracking

\- START\_TEST / STOP / END\_TEST commands



\### In Development

\- Second actuator synchronization

\- HX711/load-cell integration

\- Force measurement and calibration

\- Automatic force-limit stopping

\- E-stop safety circuit

\- Python desktop interface

\- Test data acquisition and saving



\## Repository Structure



```text

firmware/       Arduino firmware

hardware/       Wiring and electrical schematics

software/       Future Python desktop application

docs/           Setup, calibration, and operating documentation

calibration/    Stage and load-cell calibration information

data/           Example/test data only

''' 
