# Game controls and save

## Game controls

| Key(s) | Action |
|---|---|
| Left Soft Key | Select |
| Right Soft Key | Start |
| Direction Pad | Up / Down / Left / Right |
| D-pad Center | B |
| Dial Key | A |
| 2, 4, 5, 6 | Up / Left / Down / Right |
| 1 | L |
| 3 | R |
| 7, 9, *, # | A |
| 8, 0 | B |
| Power + Left Soft Key | Start |
| Power + Dial | Exit |
| Power + Up | Reset |
| Power + Down | Exit |
| Power + Left | Select |
| Power + Right | Start |
| Power + Center | B |
| Power + 0 | Save (save state + `.sav` backup) |

Reset/Exit keys must be held for about 1.5 seconds to activate. This helps prevent accidental presses.

## Save files

| File | Purpose |
|---|---|
| `game.sav` | In-game GBA save backup (SRAM/Flash/EEPROM backup buffer). |
| `game.ss0` | gpSP save state. |

## Save behavior

- **Power + 0** saves both `game.ss0` (save state) and `game.sav` (in-game backup).
- On startup, the port tries to load `game.sav` and `game.ss0` for the selected ROM.
- If you build with `GPSP_STATE_BUF_ONDEMAND=1`, save state can fail when heap is fragmented (`STATE: save/load alloc precheck failed`). The `.sav` backup may still be saved.
- If you need reliable save states on tight RAM, build without `GPSP_STATE_BUF_ONDEMAND`.
