#ifndef NAME
#define NAME reference
#endif

unsigned NAME(unsigned short value)
{
    unsigned transitions = 0;
    for (unsigned pair = 0; pair < 15; ++pair) {
        unsigned low = value & 1u;
        value >>= 1;
        if (low != (value & 1u))
            ++transitions;
    }
    return transitions;
}
