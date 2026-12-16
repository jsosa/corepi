// Clear only the UI buffer. Core and JSON/RPC may retain copies in RAM.
static inline void clear_entry(char *code) {
    volatile char *p=code;
    for (int i=0;i<5;i++) p[i]=0;
}
