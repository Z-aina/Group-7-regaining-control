# V3.0 — Semi-automatic EMG calibration (experimental)

**Compiled for Arduino Leonardo. Board testing and real EMG validation are pending.** Keep [V2.0](../EMG_Five_Channel_Test/) as the integration baseline while testing this separate sketch.

## First simulation

Open EMG_V3.ino with simulationMode set to true. Use Serial Monitor at 115200 baud. Send one command at a time.

1. Send C, then 1 to select Click. Channels 2–5 are Left, Right, Up and Down.
2. Send R for rest. Wait for 300 samples (about 3 seconds), then send A for contraction. Wait for the second recording to finish.
3. Send S to save thresholds in RAM. Expected simulated Click values are ON 205 and OFF 133 ADC counts. Resetting the board clears calibration.
4. Repeat steps 2–3 after selecting each additional channel. Send Q to exit. Only calibrated, enabled channels can produce commands.

For a failure test, select a channel and send W before R. The simulated gap should fail the minimum separation check. Send W again and recalibrate. Starting R invalidates the previous calibration for that channel.

## Mouse integration

Use moveX, moveY and clickCommand after calculateMovement(). Wait for commandsReady, which requires ten consecutive neutral samples after exit. Trigger one click on the rising edge. Keep mouse output disabled during simulation. This sketch only prints commands and does not send USB mouse events.
