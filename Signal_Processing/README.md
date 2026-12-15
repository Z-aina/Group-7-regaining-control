# EMG signal processing and mouse control

The [V2.0 Leonardo sketch](https://github.com/Z-aina/Group-7-regaining-control/blob/main/Signal_Processing/EMG_Five_Channel_Test/EMG_Five_Channel_Test.ino) converts five EMG envelopes into three commands. It currently prints the commands for testing. Mouse control still needs to be integrated.

## Mouse interface

Read these existing global variables directly in the same sketch. Serial output is for debugging only.

| Variable | Meaning | How to use it |
| --- | --- | --- |
| `int moveX` | −1 left, 0 idle, +1 right | Multiply by the horizontal step size. |
| `int moveY` | −1 up, 0 idle, +1 down | Multiply by the vertical step size. |
| `bool clickCommand` | True while the click channel is active | Send one left click on the transition from false to true. Wait for false before allowing another click. |

Send both axes together on each update. For example, (1, −1) moves up and right. Opposite directions cancel on their own axis. With equal step sizes, diagonal movement is about 1.41 times faster. Scale both components by 0.707 if you need constant speed, retaining fractional steps between updates.

## Where to connect the mouse code

1. Keep one `setup()` and one `loop()`. Add Mouse library initialisation to the existing setup. Reuse the three globals above.
2. Inside the timed block, keep `simulateSignals()` or `readSignals()`, then `detectContraction()` and `calculateMovement()`.
3. Add your mouse handler (suggested name `controlMouse()`) immediately after `calculateMovement()` and before `displayData()`. Keep the previous click state between updates.
4. Keep USB mouse output disabled during simulation and whenever the physical enable switch is off. On enabling, wait for all channels to be inactive before accepting commands.

## Inputs and calibration

The analogue circuit amplifies, filters, rectifies and smooths each channel. The sketch expects a smoothed envelope on each input. Disable unused channels with their enable flags.

| Pin | A0 | A1 | A2 | A3 | A4 |
| --- | --- | --- | --- | --- | --- |
| Action | Click | Left | Right | Up | Down |

The target interval is 10 ms per update (100 Hz per channel). Each channel switches on above 180 ADC counts and off below 100. Between these thresholds, including both endpoints, it retains its previous state. These are starting values. Calibrate each channel against rest and contraction recordings before live use.

## First integration test

Keep `simulationMode = true` and use `displayMode = 3` at 115200 baud. Check the following expected outputs in the repeating 20-second simulation.

| Time | Expected behaviour |
| --- | --- |
| 2–3 s | One click event in the handler log even while the command stays high. |
| 12–13 s | Both axes active, moving up and right. |
| 14–15 s | Left and right cancel, so moveX is zero. |
| 16–18 s | Click stays active through the intermediate values at 17 s and releases at 18 s. No second click. |

Other display modes show ADC readings (1), activation states (2) or CSV data (4). Set `simulationMode = false` for analogue inputs once the hardware has been checked. Follow lab approval procedures before any human testing.

**Status:** Initial simulation tested on Leonardo. Real EMG calibration, crosstalk checks, timing measurements and end-to-end mouse testing are pending.
