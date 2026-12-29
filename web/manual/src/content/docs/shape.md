---
title: Shape a sound
description: Envelopes, filter, LFOs and the matrix.
---

<div class="with-screen"><img class="screen" src="/tugboat-fm1/manual/screens/env_env.png" width="240" height="240" alt="The ENV page"><div>

**ENV** is how a note starts and ends.

- **ATK**: how fast it comes in
- **DEC**: how fast it falls
- **SUS**: where it stays while you hold the key
- **REL**: how long it rings after

</div></div>

The second envelope, **ENV 2**, moves something else: the filter, the pitch or the shape. **ENV DEST** says what and how far.

## Filter

**FX**, page **FILTER**. It has the two most important tone settings of the synth, usually cutoff and resonance. Turn **CUT** down for a darker sound. **ALGORITHM** picks the kind of filter.

## LFO

An LFO moves the sound by itself. **LFO** sets how fast, **LFO DEST** what it moves: the pitch (vibrato), the filter (wah), the shape or the volume (tremolo).

## Macros

**EDIT**, page **MACROS**. Four knobs that do the same kind of thing in every synth: **BRITE**, **TIMBR**, **MOVE** and **SPACE**. MIDI CC 16 to 19 turn them too.

## Matrix

**LFO**, page **MATRIX**, lets anything move anything. To make the first LFO move the pitch:

1. KNOB 2, **SOURCE**: **LFO1**.
2. KNOB 3, **DEST**: **PITCH**.
3. KNOB 4, **AMOUNT**: how much.

KNOB 1 goes to the next of the 12 connections.

## Mod sequencer

**LFO**, page **MOD SEQ**. Four lanes of up to 16 steps that move the sound in time with the tempo. To hear a lane, pick it as **SOURCE** in the matrix.

## Velocity, wheel and aftertouch

**LFO**, page **TOUCH**. The FM-1's own keys only know on and off. These work with a connected keyboard.
