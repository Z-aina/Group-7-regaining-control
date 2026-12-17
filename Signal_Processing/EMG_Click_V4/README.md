# Single-channel EMG click test V4

Open `EMG_Click_V4.ino` in Arduino IDE for the Leonardo. Use the Serial Monitor at 115200 baud. This sketch uses A0 (conditioned TP6) for left clicks only. It does not move the pointer.

Send R for rest calibration. The original rest check rejects baselines below 1 mV, so a near-zero idle signal may fail calibration.

M enables USB clicks. X returns to monitor mode. Follow lab approval procedures before any human testing.
