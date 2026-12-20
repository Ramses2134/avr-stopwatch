# Digital Stopwatch (ATmega32, bare-metal)

A stopwatch with count-up and countdown modes on six multiplexed 7-segment displays, written directly on the ATmega32 registers with no driver library. Simulated in Proteus.

## Features

- Counts hours, minutes and seconds (up to 99:59:59) in **count-up** or **countdown** mode.
- **Timer1 in CTC mode** (prescaler 1024) generates an exact 1-second interrupt.
- **Timer0** drives the multiplexing of six common-anode 7-segment displays through a BCD decoder.
- **External interrupts INT0, INT1 and INT2** reset, pause and resume the stopwatch.
- Push buttons adjust hours, minutes and seconds; a buzzer sounds when the countdown reaches zero or the count-up reaches 99:59:59.
- An extra LED warns when several buttons are pressed at once.

```
src/StopWatch.c
simulation/Mini_Project2.pdsprj (Proteus 8)
```

## Tools

Embedded C · AVR-GCC (Eclipse) · Proteus 8 · ATmega32 at 16 MHz

## Credits

Mini project of the Microcontroller I course (Edges for Training), 2025. All code is my own.
