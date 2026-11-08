#include "format.h"
#include <stdarg.h>
#include <stdbool.h>
#include <limits.h>
typedef struct { char *out;size_t cap,n; } writer;
static void put(writer *w,char c)
{
    if(w->cap && w->n<w->cap-1)w->out[w->n]=c;
    w->n++;
}
int desk_format(char *out,size_t capacity,const char *format,...)
{
    writer w={out,capacity,0};va_list args;va_start(args,format);
    while(*format) {
        if(*format!='%'){put(&w,*format++);continue;}
        format++;
        if(*format=='%'){put(&w,*format++);continue;}
        char pad=' ';unsigned width=0;
        if(*format=='0'){pad='0';format++;}
        while(*format>='0' && *format<='9')width=width*10+(unsigned)(*format++-'0');
        bool lng=*format=='l';if(lng)format++;
        char spec=*format++;
        if(spec=='s') {
            const char *s=va_arg(args,const char *);if(!s)s="(null)";
            while(*s)put(&w,*s++);
        } else {
            unsigned long value;bool negative=false;
            if(spec=='d') {
                long v=lng ? va_arg(args,long):va_arg(args,int);
                negative=v<0;value=negative ? 0UL-(unsigned long)v:(unsigned long)v;
            } else value=lng ? va_arg(args,unsigned long):va_arg(args,unsigned int);
            unsigned base=spec=='X'?16:10,n=0;char digits[3*sizeof(unsigned long)+1];
            do{digits[n++]="0123456789ABCDEF"[value%base];value/=base;}while(value);
            if(negative && pad=='0')put(&w,'-');
            unsigned length=n+(negative?1u:0u);
            while(width>length){put(&w,pad);width--;}
            if(negative && pad!='0')put(&w,'-');
            while(n)put(&w,digits[--n]);
        }
    }
    va_end(args);
    if(capacity)out[w.n<capacity ? w.n:capacity-1]='\0';
    return w.n>INT_MAX ? -1:(int)w.n;
}
