# Debris demo for uKOS-X (v.1.0)

(c) 2025-2026, Edo. Franzi

## Tools and libraries installation

### Generate DB files

Files `DB_L_file.txt` and `DB_V_file.txt` are created by extracting the columns:

| adu-error_norm | apd_norm | apogee_norm | inclination_norm | orbital-period_norm | period_norm | points_norm | stdpd_norm | y_debris | y_rocket body | y_spacecraft |
| -------------- | -------- | ----------- | ---------------- | ------------------- | ----------- | ----------- | ---------- | -------- | ------------- | ------------ |
|                |          |             |                  |                     |             |             |            |          |               |              |

of the Excel file `sdlcd.xlsx`. Both files are identical.

### Generate the NN_model.xxd for the demo

The Third_Parties Tflite-micro has to be installed.

```bash
# Train the network
cd ${PATH_UKOS_X_PACKAGE}/Applications/uKOS_Demos/debris/Classifier/_Training
./build.zsh
```

At this stage, NN_model.xxd should be in the folder (a reversible hex dump of the trained model; `xxd -r NN_model.xxd NN_model.tflite` recreates the flatbuffer). The build generates `NN_model.c_inc` from it automatically.

Now, build the system with the embedded the demo

```zsh
cd ${PATH_UKOS_X_PACKAGE}/Ports/Targets/Discovery_xyz/Variant_Test
cmake --preset gcc -DWITHAPP=debris
```

