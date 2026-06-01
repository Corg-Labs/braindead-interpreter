/* bf.c - Brainfuck interpreter with a live tape view.
 * Usage: ./bf program.bf   (or pipe a program on stdin)
 * Build: gcc bf.c -o bf */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TAPE 30000

static void show(unsigned char *t,int ptr){
    int lo=ptr-8; if(lo<0)lo=0;
    fprintf(stderr,"\033[s\033[H");           /* save + home */
    fprintf(stderr,"tape: ");
    for(int i=lo;i<lo+17;i++){
        if(i==ptr) fprintf(stderr,"\033[7m%3d\033[0m ",t[i]);
        else fprintf(stderr,"%3d ",t[i]);
    }
    fprintf(stderr,"   ptr=%d   \033[u",ptr);  /* restore */
}

int main(int argc,char**argv){
    char *code; long n=0,cap=1<<16;
    code=malloc(cap);
    FILE *f = (argc>1)? fopen(argv[1],"r") : stdin;
    if(!f){ perror("open"); return 1; }
    int ch;
    while((ch=fgetc(f))!=EOF){ if(strchr("+-<>[].,",ch)){ if(n>=cap){cap*=2;code=realloc(code,cap);} code[n++]=ch; } }
    if(argc>1) fclose(f);

    unsigned char tape[TAPE]; memset(tape,0,sizeof(tape));
    int ptr=0; long ip=0; long steps=0;
    int visual = isatty(2);
    if(visual) fprintf(stderr,"\033[2J");
    while(ip<n){
        switch(code[ip]){
            case '+': tape[ptr]++; break;
            case '-': tape[ptr]--; break;
            case '>': ptr=(ptr+1)%TAPE; break;
            case '<': ptr=(ptr-1+TAPE)%TAPE; break;
            case '.': putchar(tape[ptr]); fflush(stdout); break;
            case ',': { int g=getchar(); tape[ptr]=(g==EOF)?0:g; } break;
            case '[': if(!tape[ptr]){ int d=1; while(d){ ip++; if(code[ip]=='[')d++; else if(code[ip]==']')d--; } } break;
            case ']': if(tape[ptr]){ int d=1; while(d){ ip--; if(code[ip]==']')d++; else if(code[ip]=='[')d--; } } break;
        }
        ip++;
        if(visual && (++steps % 200 == 0)){ show(tape,ptr); usleep(1500); }
    }
    free(code);
    putchar('\n');
    return 0;
}
