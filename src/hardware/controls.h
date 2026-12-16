// One action per press. A new page always requires a stable neutral sample.
enum key { NONE=0, UP=1, DOWN=2, LEFT=4, RIGHT=8, CLICK=16, NEXT=32, BACK=64,
           CANCEL=128, HELD=256, TIMEOUT=512, FAULT=1024 };

struct button {
    int previous, armed, sent;
    long long since;
};

static int debounce(struct button *b, int raw, long long now, int confirm) {
    if (raw != b->previous) {
        // A broken hold or a chord must return to neutral before rearming.
        if (b->previous || (raw & (raw-1))) b->armed=0;
        b->previous=raw;
        b->since=now;
        b->sent=0;
    }
    if (now-b->since < 40) return NONE;
    if (raw & CANCEL) return CANCEL;
    if (!raw) b->armed=1;
    if (!raw || !b->armed || b->sent) return NONE;
    if (confirm && raw==NEXT && now-b->since < 2000) return NONE;
    b->sent=1;
    return confirm && raw==NEXT ? HELD : raw;
}
