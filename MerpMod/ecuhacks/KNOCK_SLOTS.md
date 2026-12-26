# Knock slot recorder (A2TB000N)

The stock ECU counts knock events in one total, `E114`. This feature also counts
them per knock measurement slot, so you can see which of the four slots an event
came from.

**Status: experimental and off by default. Do not use it on a running vehicle.**
It hooks the stock knock detector. On the bench the ECU starts, communicates and
logs normally with it. No live knock count has been checked, and it has not been
tested with an engine running.

## Enabling it

Set `KNOCK_SLOT_RECORDER_OVERRIDE=1` for HEW or `tools/build_native.sh`. It is
only for A2TB000N; the addresses are specific to that ROM.

## Values

All are unsigned bytes. SharpTune adds them to the logger definition.

| Logger ID | Address | Meaning |
|---|---|---|
| `E2100`-`E2103` | `FFAFB0`-`FFAFB3` | Knock events for slots 0-3 |
| `E2104` | `FFB121` | Slot of the latest high reading, 1-4; 0 is none |
| `E2105` | `FFB122` | Slot that passed the stock knock check, 1-4; 0 is none |
| `E2106` | `FFB123` | Events that could not be given a slot |

- Slots are **not cylinder numbers**. Which slot belongs to which cylinder has
  not been confirmed.
- Counts wrap from 255 to 0, and a reset clears them. Compare changes over time,
  not single values. `E114` wraps at 35.
- Over a period without a reset, the changes in the four slots plus `E2106`
  should match the change in `E114`, modulo 35.
- Do not pair a tag with a later count. The tags change faster than polling.

## Push

With the recorder on, `E2100`-`E2103` are also Push channels 61-64 and the
catalog key is `3EDD62F0`. Without it the build has 60 channels and `5FAB1BD5`.
The limits of 18 channels at 100 Hz and 48 at 20 Hz stay the same.

## How it works

- `asm/KnockSlots.inc` holds the code: 16 bytes at `0xB1C8` and 172 bytes of
  free ROM at `0xEFC20`.
- It repeats the stock detector's comparison and writes, and notes the slot.
- It wraps the stock knock check and the one place that adds to `E114`. Both
  original functions still run.
- The counters use one placeholder byte and unused padding, so no other MerpMod
  variable moves.

## Not verified

- Which cylinder each slot belongs to
- Execution time on the ECU, and interruption by other tasks
- Behaviour after loss of crank or cam synchronisation
- Counts with real knock
