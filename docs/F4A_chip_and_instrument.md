# F4A (Famicom 4-bit ADPCM) in Dn-FamiTracker

F4A is a fictional expansion chip: one mono channel, YM2608 ADPCM-B-like playback,
registers `$41E0`-`$41EF`. Module files that enable F4A cannot be opened by builds
without F4A support. NSF/NES/BIN export of such modules is not supported yet
(there is no 6502 driver); the export dialog refuses them.

## Identifiers

- Expansion chip flag: `SNDCHIP_F4A = 64` (`0x40`)
- Channel: `CHANID_F4A`, the last channel (after the 5B channels)
- Instrument type: `INST_F4A`; only F4A instruments can be used on the F4A channel

## Instrument data

An F4A instrument embeds a complete PVI2 sample bank (the sample file format of the
PC-98 ADPCM players) and selects one entry of it.

Module / `.fti` serialization, in order: sample number (int), Delta-N (int),
pan (int), PVI size (int), PVI bytes.

| Field | Range |
|---|---|
| Sample number | 0-127 |
| Delta-N | 0-65535 (0 = use the default Delta-N stored in the PVI header) |
| Pan | 0-3 (stored and written to the chip, but F4A is mono, so it is inaudible) |
| PVI size | 0x210 - **0x7FFFF** bytes |
| PVI entries | at most 128 |

### Why the PVI size is limited to 0x7FFFF (512 KiB - 1)

This is a limit of the tracker, **not of the F4A chip** (whose address space could
address 2 MiB). It keeps module files readable:

- every PVI is stored inside its own instrument, and all instruments of a module are
  written into one block, which the module reader rejects above 50,000,000 bytes;
  64 instruments of at most 0x7FFFF bytes stay below that;
- a single read from a module block is limited to less than `MAX_BLOCK_SIZE`
  (0x80000 bytes).

For comparison, the YM2608's own ADPCM RAM is 256 KiB. Larger banks have to be split
across instruments.

## Text export / import

```
INSTF4A  <index> <sample> <delta-n> <pan> <pvi size> "<name>"
F4APVI   <index> : <hex bytes, 32 per line>
```

The PVI size declared on the `INSTF4A` line must equal the number of bytes given in the
`F4APVI` lines of that instrument; otherwise the import fails.
