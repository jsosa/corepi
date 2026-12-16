// Logical 240 x 240 surface. Native panel coordinates are (239-y, x).
// Redraw only changed cells over the HAT's slow GPIO bus.
static const uint8_t lower[26][5] = {
    {32,84,84,84,120},{127,72,68,68,56},{56,68,68,68,32},{56,68,68,72,127},
    {56,84,84,84,24},{8,126,9,1,2},{12,82,82,82,62},{127,8,4,4,120},
    {0,68,125,64,0},{32,64,68,61,0},{127,16,40,68,0},{0,65,127,64,0},
    {124,4,24,4,120},{124,8,4,4,120},{56,68,68,68,56},{124,20,20,20,8},
    {8,20,20,24,124},{124,8,4,4,8},{72,84,84,84,32},{4,63,68,64,32},
    {60,64,64,32,124},{28,32,64,32,28},{60,64,48,64,60},{68,40,16,40,68},
    {12,80,80,80,60},{68,100,84,76,68}
};

static void line(unsigned row, unsigned color, const char *format, ...) {
    static unsigned short previous[12][20];
    static unsigned char letters[12][20], ready[12];
    if (panel < 0 || row >= 12) return;
    char text[21] = {0};
    va_list ap;
    va_start(ap, format);
    vsnprintf(text, sizeof text, format, ap);
    va_end(ap);
    unsigned first=20, end=0;
    for (unsigned i=0; i<20; ++i) {
        unsigned char c=text[i] ? (unsigned char)text[i] : ' ';
        if (!ready[row] || c!=letters[row][i] || (c!=' ' && previous[row][i]!=color)) {
            if (i<first) first=i;
            end=i+1;
        }
        letters[row][i]=c;
        previous[row][i]=color;
    }
    ready[row]=1;
    if (!end) return;
    window(0x2a, 220-row*20, 239-row*20);
    window(0x2b, first*12, end*12-1);
    command(0x2c);
    for (unsigned x=first*12; x<end*12; ++x) {
        unsigned c=letters[row][x/12], col=x%12/2;
        const uint8_t *font=c>='a' && c<='z' ? lower[c-'a'] : glyphs[c<91 ? c : 0];
        for (int y=19; y>=0; --y) {
            int ink=col<5 && y>=3 && y<17 && (font[col] & (1u<<((y-3)/2)));
            unsigned pixel=ink ? color : 0;
            send_byte(DC, pixel>>8);
            send_byte(DC, pixel);
        }
    }
    pins(RESET_N | LIGHT | CS);
}
