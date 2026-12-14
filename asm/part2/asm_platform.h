#ifndef SP_LAB_ASM_PLATFORM_H
#define SP_LAB_ASM_PLATFORM_H
#ifdef __APPLE__
#define CSYM(name) _ ## name
#define FUNC(name) .globl CSYM(name); CSYM(name):
#define END(name)
#else
#define CSYM(name) name
#define FUNC(name) .globl name; .type name,@function; name:
#define END(name) .size name, . - name
#endif
#endif
