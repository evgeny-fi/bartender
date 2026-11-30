# Pump calibration

Calibrate each pump separately with its actual tubing, liquid, supply voltage, and operating arrangement.

## Procedure

1. Prime the pump and tubing.
2. Measure the output with a graduated vessel or a suitable scale.
3. Run the pump for a measured interval and record the delivered milliliters.
4. Repeat at least three times and use the mean flow rate.
5. Repeat for P1–P4; recalibrate after changing tubing or setup.

`flow_ml_per_second = measured_ml / run_seconds`

`pump_run_seconds = recipe_volume_ml / flow_ml_per_second`

The Pump Calibration workspace stores the measured rate on the ESP32 and uses it to estimate each recipe channel's runtime. Do not enter a guessed volume as calibration data.

| Pump | Ingredient | Run seconds | Measured ml | Mean ml/sec | Date / notes |
|---|---|---:|---:|---:|---|
| P1 | Rum | | | | |
| P2 | Gin | | | | |
| P3 | Orange juice | | | | |
| P4 | Blue Curaçao syrup | | | | |
