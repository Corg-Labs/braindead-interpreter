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

# Tutorial

This tutorial walks through the interpreter source (`bf.c`) stage by stage so
you can understand exactly how a Brainfuck program is loaded, filtered,
executed, and visualised on your terminal.

## 1. Loading and Filtering the Source

The interpreter reads from either a file argument or stdin, discarding every
character that is not one of the eight valid Brainfuck commands. Only those
eight characters are kept in the dynamically-sized `code` buffer:

```c
char *code; long n=0, cap=1<<16;
code = malloc(cap);
FILE *f = (argc>1) ? fopen(argv[1],"r") : stdin;
int ch;
while((ch=fgetc(f))!=EOF){
    if(strchr("+-<>[].,",ch)){
        if(n>=cap){ cap*=2; code=realloc(code,cap); }
        code[n++] = ch;
    }
}
```

The buffer starts at 64 KiB and doubles whenever it fills, so programs of any
length are handled without a fixed upper bound.

## 2. The Tape and Data Pointer

The runtime state is a 30,000-cell byte array (matching the classic Brainfuck
specification) and an integer pointer that indexes into it:

```c
#define TAPE 30000

unsigned char tape[TAPE];
memset(tape, 0, sizeof(tape));
int ptr = 0;
```

Both `tape` and `ptr` start at zero. The tape wraps at both ends: moving left
from cell 0 lands on cell 29 999, and moving right from cell 29 999 wraps back
to cell 0.

## 3. The Main Execution Loop

The interpreter walks the filtered `code` buffer with an instruction pointer
`ip` and dispatches on each character through a `switch` statement:

```c
long ip=0;
while(ip<n){
    switch(code[ip]){
        case '+': tape[ptr]++; break;
        case '-': tape[ptr]--; break;
        case '>': ptr=(ptr+1)%TAPE; break;
        case '<': ptr=(ptr-1+TAPE)%TAPE; break;
        case '.': putchar(tape[ptr]); fflush(stdout); break;
        case ',': { int g=getchar(); tape[ptr]=(g==EOF)?0:g; } break;
        /* bracket cases — see next section */
    }
    ip++;
}
```

`fflush(stdout)` on every `.` ensures output appears immediately even when
stdout is line-buffered.

## 4. Bracket Loop Matching

Rather than building a jump table, the interpreter resolves `[` and `]` at
runtime by scanning forward or backward until the nesting depth returns to
zero:

```c
case '[':
    if(!tape[ptr]){
        int d=1;
        while(d){ ip++; if(code[ip]=='[')d++; else if(code[ip]==']')d--; }
    }
    break;
case ']':
    if(tape[ptr]){
        int d=1;
        while(d){ ip--; if(code[ip]==']')d++; else if(code[ip]=='[')d--; }
    }
    break;
```

A depth counter `d` starts at 1 and tracks nested brackets so that inner
`[]` pairs do not confuse the scan.

## 5. TTY Detection and the Live Tape View

Before the execution loop the interpreter checks whether stderr is a TTY:

```c
int visual = isatty(2);
if(visual) fprintf(stderr,"\033[2J");
```

If it is, the screen is cleared once and the `show()` function is called every
200 steps. `show()` prints a 17-cell window centred on the current pointer,
highlighting the active cell with reverse-video:

```c
static void show(unsigned char *t, int ptr){
    int lo = ptr-8; if(lo<0) lo=0;
    fprintf(stderr,"\033[s\033[H");           /* save cursor + go home */
    fprintf(stderr,"tape: ");
    for(int i=lo; i<lo+17; i++){
        if(i==ptr) fprintf(stderr,"\033[7m%3d\033[0m ",t[i]);
        else        fprintf(stderr,"%3d ",t[i]);
    }
    fprintf(stderr,"   ptr=%d   \033[u",ptr); /* restore cursor */
}
```

`\033[7m` switches to reverse video, `\033[0m` resets it, `\033[s`/`\033[u`
save and restore the cursor so normal program output (on stdout) is never
disturbed.

## 6. Throttling the Visualiser

Calling `show()` on every single step would make programs run imperceptibly
slow. Instead, the counter `steps` is incremented each iteration and `show()`
is invoked only when it reaches a multiple of 200, followed by a short sleep:

```c
long steps = 0;
/* inside the loop: */
if(visual && (++steps % 200 == 0)){
    show(tape, ptr);
    usleep(1500);
}
```

The 1 500 µs (1.5 ms) pause keeps the tape animation smooth without adding
noticeable latency to typical programs.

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
