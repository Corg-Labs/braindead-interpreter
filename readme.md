# Brainfuck

Brainfuck interpreter with a live tape view, in C.

A small, self-contained demo written in **pure C** — no external libraries,
just the standard library and POSIX. Part of the [Corg-Labs](https://github.com/Corg-Labs)
collection of single-file C programs.

---

## How It Works

1. Source is filtered down to the eight Brainfuck commands
2. A 30,000-cell byte tape and a data pointer hold state
3. Bracket loops are matched by scanning for the partner bracket
4. When attached to a TTY it draws the tape window around the pointer

---

## Build

```
gcc bf.c -o bf
```

## Run

```
./bf program.bf      # or:  echo '<code>' | ./bf
```

## Controls

Pass a `.bf` file as an argument, or pipe a program on stdin.
