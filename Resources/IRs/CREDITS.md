# Cabinet impulse responses

The five bundled IRs were extracted from **Guitarix** (https://github.com/brummer10/guitarix),
file `trunk/src/LV2/DSP/cab_data.cc`, written to 24-bit mono WAV at 48 kHz without other changes
(peak-normalised to -0.1 dBFS):

| File | Guitarix name | Length |
|---|---|---|
| Guitarix-4x12.wav | cab_data_4x12 | 1000 samples (20.8 ms) |
| Guitarix-Mesa-4x12.wav | cab_data_mesa | 998 samples (20.8 ms) |
| Guitarix-HighGain.wav | cab_data_HighGain | 192 samples (4 ms) |
| Guitarix-2x12.wav | cab_data_2x12 | 256 samples (5.3 ms) |
| Guitarix-Marshall.wav | cab_data_Marshall | 128 samples (2.7 ms) - shown as "BRIT" |

Copyright (C) 2012 Hermann Meyer, Andreas Degert, Pete Shorthose, Steve Poskitt.
The source file is licensed "GPL version 2 or later"; Guitarix as a whole is conveyed under
GPL version 3 or later (see GUITARIX-COPYING.txt). Nocturnal Rig is licensed AGPL-3.0-or-later;
GPLv3 section 13 / AGPLv3 section 13 allow combining the two.

Brand names in the Guitarix data ("Mesa", "Marshall") describe the cabinets that were measured;
Nocturnal Rig is not affiliated with those companies.
