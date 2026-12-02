/* Code panels: source code in seven languages, each shown a different way so they read as
   separate panels - 6502 execution trace, JavaScript with a minimap, COBOL batch job with its
   job log, Fortran card deck, Lisp listener, Pascal editor, C patch review.
   All of the code is original to this project. Colours stay in the theme's dim/mid range so
   the panels stay dark at night. */

enum { LG_ASM, LG_F77, LG_LISP, LG_PAS, LG_JS, LG_C, LG_COB };

#define CX(d, n) ((int)((n) * (d)->advS + 0.5))

/* ---------------------------------------------------------------- highlighter */
static const char *const KW_F77[] = { "PROGRAM", "SUBROUTINE", "FUNCTION", "END", "IF", "THEN", "ELSE", "ENDIF",
    "DO", "CONTINUE", "RETURN", "CALL", "REAL", "INTEGER", "DOUBLE", "PRECISION", "PARAMETER", "DIMENSION",
    "COMMON", "DATA", "WRITE", "READ", "FORMAT", "GOTO", "STOP", "IMPLICIT", "NONE", "LOGICAL", 0 };
static const char *const KW_LISP[] = { "defun", "defparameter", "defvar", "let", "let*", "lambda", "if", "when",
    "unless", "cond", "loop", "for", "in", "collect", "maximize", "do", "setf", "return", "progn", "and", "or",
    "not", "quote", "function", 0 };
static const char *const KW_PAS[] = { "program", "uses", "const", "type", "var", "begin", "end", "procedure",
    "function", "if", "then", "else", "for", "to", "downto", "do", "while", "repeat", "until", "record", "array",
    "of", "case", "with", "not", "and", "or", "div", "mod", "nil", "integer", "real", "boolean", "string", 0 };
static const char *const KW_JS[] = { "const", "let", "var", "function", "return", "if", "else", "for", "of", "in",
    "while", "class", "extends", "new", "this", "async", "await", "try", "catch", "finally", "throw", "import",
    "export", "from", "default", "switch", "case", "break", "continue", "null", "undefined", "true", "false",
    "typeof", "constructor", 0 };
static const char *const KW_C[] = { "int", "void", "static", "const", "struct", "return", "if", "else", "for",
    "while", "do", "switch", "case", "break", "continue", "sizeof", "unsigned", "double", "float", "char", "long",
    "short", "typedef", "enum", "size_t", "uint8_t", 0 };
static const char *const KW_COB[] = { "IDENTIFICATION", "DIVISION", "PROGRAM-ID", "ENVIRONMENT", "DATA",
    "PROCEDURE", "SECTION", "INPUT-OUTPUT", "FILE-CONTROL", "FILE", "WORKING-STORAGE", "FD", "SELECT", "ASSIGN",
    "TO", "PIC", "VALUE", "MOVE", "ADD", "SUBTRACT", "COMPUTE", "IF", "ELSE", "END-IF", "PERFORM", "UNTIL",
    "READ", "WRITE", "OPEN", "CLOSE", "INPUT", "OUTPUT", "AT", "END", "NOT", "DISPLAY", "EVALUATE", "WHEN",
    "END-EVALUATE", "END-READ", "ZERO", "TRUE", "SET", "FROM", "GOBACK", "COMP-3", 0 };

static int CodeUp(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static int CodeAlpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static int CodeDigit(int c) { return c >= '0' && c <= '9'; }

static int KwMatch(const char *const *kw, const char *s, int n, int ci)
{
    int i, k;
    for (i = 0; kw[i]; i++) {
        if ((int)strlen(kw[i]) != n) continue;
        for (k = 0; k < n; k++) {
            int a = s[k], b = kw[i][k];
            if (ci) { a = CodeUp(a); b = CodeUp(b); }
            if (a != b) break;
        }
        if (k == n) return 1;
    }
    return 0;
}

static int AsmIsMnemonic(const char *s, int n);

/* Draws one line of source with simple syntax colouring; n limits how many characters show. */
static void CodeText(HDC h, Dash *d, int x, int y, const char *s, int n, int lang)
{
    COLORREF cTxt = Mix(TH.dim, TH.mid, 0.55), cCom = TH.dim, cKey = TH.mid, cLit = Mix(TH.mid, TH.hi, 0.2);
    COLORREF cPun = Mix(TH.dim, TH.mid, 0.3);
    const char *const *kw = lang == LG_F77 ? KW_F77 : lang == LG_LISP ? KW_LISP : lang == LG_PAS ? KW_PAS :
                            lang == LG_JS ? KW_JS : lang == LG_C ? KW_C : lang == LG_COB ? KW_COB : NULL;
    int ci = lang != LG_JS && lang != LG_C, i = 0, len = (int)strlen(s), k;
    if (n > len) n = len;
    if (n <= 0) return;
    for (k = 0; k < n && s[k] == ' '; k++) {}
    if ((lang == LG_F77 && (s[0] == 'C' || s[0] == 'c' || s[0] == '*')) || (lang == LG_COB && s[0] == '*')) {
        SetTextColor(h, cCom); TextOutA(h, x, y, s, n); return;
    }
    if (lang == LG_C && k < n && s[k] == '#') { SetTextColor(h, cKey); TextOutA(h, x, y, s, n); return; }
    while (i < n) {
        char c = s[i];
        int j = i + 1;
        COLORREF col = cTxt;
        if (c == ' ') { i++; continue; }
        if (((lang == LG_ASM || lang == LG_LISP) && c == ';') || (lang == LG_F77 && c == '!') ||
            ((lang == LG_JS || lang == LG_C) && c == '/' && s[i + 1] == '/')) {
            j = len; col = cCom;
        } else if ((lang == LG_JS || lang == LG_C) && c == '/' && s[i + 1] == '*') {
            const char *e = strstr(s + i + 2, "*/");
            j = e ? (int)(e - s) + 2 : len; col = cCom;
        } else if (lang == LG_PAS && c == '{') {
            const char *e = strchr(s + i, '}');
            j = e ? (int)(e - s) + 1 : len; col = cCom;
        } else if (c == '\'' && lang == LG_LISP) {
            col = cPun;
        } else if (c == '"' || c == '\'' || (c == '`' && lang == LG_JS)) {
            while (j < len && s[j] != c) j++;
            if (j < len) j++;
            col = cLit;
        } else if (CodeDigit(c) || (lang == LG_ASM && (c == '$' || c == '#')) || (lang == LG_LISP && c == ':')) {
            while (j < len && (CodeAlpha(s[j]) || CodeDigit(s[j]) || s[j] == '.' || s[j] == '$' || s[j] == '-' || (lang == LG_LISP && s[j] == '/'))) j++;
            col = cLit;
        } else if (lang == LG_F77 && c == '.' && CodeAlpha(s[i + 1])) {
            while (j < len && CodeAlpha(s[j])) j++;
            if (j < len && s[j] == '.') { j++; col = cKey; } else { j = i + 1; col = cPun; }
        } else if (lang == LG_ASM && c == '.' && CodeAlpha(s[i + 1])) {
            while (j < len && CodeAlpha(s[j])) j++;
            col = cKey;
        } else if (CodeAlpha(c) || (lang == LG_LISP && strchr("*+-/<>=!?%&", c))) {
            int lisp = lang == LG_LISP, cob = lang == LG_COB;
            while (j < len && (CodeAlpha(s[j]) || CodeDigit(s[j]) || ((lisp || cob) && s[j] == '-') ||
                               (lisp && strchr("*+/<>=!?%&", s[j])))) j++;
            if (lang == LG_ASM) col = AsmIsMnemonic(s + i, j - i) ? cKey : cTxt;
            else if (kw && KwMatch(kw, s + i, j - i, ci)) col = cKey;
        } else col = cPun;
        if (j > n) j = n;
        if (j <= i) j = i + 1;
        SetTextColor(h, col);
        TextOutA(h, x + CX(d, i), y, s + i, j - i);
        i = j;
    }
}

/* ======================================================================= 6502 */
static const char *const ASM_SRC[] = {
    "        .ORG $C000",
    "RESET   SEI                 ; mask interrupts",
    "        CLD",
    "        LDX #$FF",
    "        TXS                 ; reset stack",
    "        JSR CLRSCR",
    "        JSR INITSEN",
    "        CLI",
    "MAIN    JSR READSEN         ; sample sensor bank",
    "        JSR FILTER",
    "        JSR TRACK",
    "        JSR DRAWHUD",
    "        INC FRAME",
    "        LDA FRAME",
    "        AND #$07",
    "        BNE MAIN",
    "        JSR STATUS          ; every 8th frame",
    "        JMP MAIN",
    "; -------------------------------------",
    "; clear the HUD page ($4000-$5FFF)",
    "CLRSCR  LDA #$00",
    "        STA $FB",
    "        LDA #$40",
    "        STA $FC",
    "        LDX #$20",
    "        LDY #$00",
    "        LDA #$00",
    "CLR1    STA ($FB),Y",
    "        INY",
    "        BNE CLR1",
    "        INC $FC",
    "        DEX",
    "        BNE CLR1",
    "        RTS",
    "; -------------------------------------",
    "INITSEN LDX #$07            ; 8 sensor channels",
    "INI1    LDA #$80",
    "        STA SENBUF,X",
    "        STA AVG,X",
    "        DEX",
    "        BPL INI1",
    "        LDA #$00",
    "        STA LOCK",
    "        RTS",
    "; -------------------------------------",
    "READSEN LDX #$07",
    "RD1     LDA $D010,X         ; ADC channel X",
    "        STA SENBUF,X",
    "        DEX",
    "        BPL RD1",
    "        RTS",
    "; -------------------------------------",
    "; avg = (avg + new) / 2 per channel",
    "FILTER  LDX #$07",
    "FL1     LDA SENBUF,X",
    "        LSR A",
    "        STA $FD",
    "        LDA AVG,X",
    "        LSR A",
    "        CLC",
    "        ADC $FD",
    "        STA AVG,X",
    "        DEX",
    "        BPL FL1",
    "        RTS",
    "; -------------------------------------",
    "; find the strongest return",
    "TRACK   LDX #$00",
    "        LDY #$00",
    "        STX $FE",
    "TR1     LDA AVG,X",
    "        CMP $FE",
    "        BCC TR2",
    "        STA $FE",
    "        TXA",
    "        TAY",
    "TR2     INX",
    "        CPX #$08",
    "        BNE TR1",
    "        STY BEARING",
    "        LDA $FE",
    "        CMP #$C0            ; over threshold?",
    "        BCC TR3",
    "        LDA #$01",
    "        STA LOCK            ; target acquired",
    "        RTS",
    "TR3     LDA #$00",
    "        STA LOCK",
    "        RTS",
    "; -------------------------------------",
    "DRAWHUD LDY BEARING",
    "        LDA SINTAB,Y",
    "        STA $4010           ; reticle X",
    "        LDA COSTAB,Y",
    "        STA $4011           ; reticle Y",
    "        LDA LOCK",
    "        BEQ DH1",
    "        LDA #$2A            ; lock symbol",
    "        STA $4012",
    "        RTS",
    "DH1     LDA #$2B            ; search symbol",
    "        STA $4012",
    "        RTS",
    "; -------------------------------------",
    "STATUS  LDA LOCK",
    "        ORA #$30",
    "        STA $4020",
    "        LDA BEARING",
    "        ASL A",
    "        STA $4021",
    "        RTS",
    "; -------------------------------------",
    "FRAME   .BYTE $00",
    "LOCK    .BYTE $00",
    "BEARING .BYTE $00",
    "SENBUF  .BYTE $00,$00,$00,$00,$00,$00,$00,$00",
    "AVG     .BYTE $00,$00,$00,$00,$00,$00,$00,$00",
    "SINTAB  .BYTE $80,$DA,$FF,$DA,$80,$25,$00,$25",
    "COSTAB  .BYTE $FF,$DA,$80,$25,$00,$25,$80,$DA",
};
#define ASM_N ((int)(sizeof ASM_SRC / sizeof *ASM_SRC))

enum { AM_IMP, AM_ACC, AM_IMM, AM_ZP, AM_ZPX, AM_ABS, AM_ABSX, AM_ABSY, AM_INDX, AM_INDY, AM_REL };
static const struct { char mn[4]; unsigned char mode, op; } OP65[] = {
    {"LDA",AM_IMM,0xA9},{"LDA",AM_ZP,0xA5},{"LDA",AM_ZPX,0xB5},{"LDA",AM_ABS,0xAD},{"LDA",AM_ABSX,0xBD},{"LDA",AM_ABSY,0xB9},
    {"LDA",AM_INDY,0xB1},{"LDA",AM_INDX,0xA1},{"STA",AM_ZP,0x85},{"STA",AM_ZPX,0x95},{"STA",AM_ABS,0x8D},{"STA",AM_ABSX,0x9D},
    {"STA",AM_ABSY,0x99},{"STA",AM_INDY,0x91},{"LDX",AM_IMM,0xA2},{"LDX",AM_ZP,0xA6},{"LDX",AM_ABS,0xAE},{"LDX",AM_ABSY,0xBE},
    {"LDY",AM_IMM,0xA0},{"LDY",AM_ZP,0xA4},{"LDY",AM_ABS,0xAC},{"LDY",AM_ABSX,0xBC},{"STX",AM_ZP,0x86},{"STX",AM_ABS,0x8E},
    {"STY",AM_ZP,0x84},{"STY",AM_ABS,0x8C},{"ADC",AM_IMM,0x69},{"ADC",AM_ZP,0x65},{"ADC",AM_ABS,0x6D},{"ADC",AM_ABSX,0x7D},
    {"SBC",AM_IMM,0xE9},{"SBC",AM_ZP,0xE5},{"SBC",AM_ABS,0xED},{"AND",AM_IMM,0x29},{"AND",AM_ZP,0x25},{"AND",AM_ABS,0x2D},
    {"ORA",AM_IMM,0x09},{"ORA",AM_ZP,0x05},{"ORA",AM_ABS,0x0D},{"EOR",AM_IMM,0x49},{"EOR",AM_ZP,0x45},{"EOR",AM_ABS,0x4D},
    {"CMP",AM_IMM,0xC9},{"CMP",AM_ZP,0xC5},{"CMP",AM_ABS,0xCD},{"CMP",AM_ABSX,0xDD},{"CMP",AM_INDY,0xD1},{"CPX",AM_IMM,0xE0},
    {"CPX",AM_ZP,0xE4},{"CPY",AM_IMM,0xC0},{"CPY",AM_ZP,0xC4},{"INC",AM_ZP,0xE6},{"INC",AM_ABS,0xEE},{"DEC",AM_ZP,0xC6},
    {"DEC",AM_ABS,0xCE},{"INX",AM_IMP,0xE8},{"INY",AM_IMP,0xC8},{"DEX",AM_IMP,0xCA},{"DEY",AM_IMP,0x88},{"ASL",AM_ACC,0x0A},
    {"ASL",AM_ZP,0x06},{"LSR",AM_ACC,0x4A},{"LSR",AM_ZP,0x46},{"ROL",AM_ACC,0x2A},{"ROR",AM_ACC,0x6A},{"BIT",AM_ZP,0x24},
    {"BIT",AM_ABS,0x2C},{"BNE",AM_REL,0xD0},{"BEQ",AM_REL,0xF0},{"BCC",AM_REL,0x90},{"BCS",AM_REL,0xB0},{"BPL",AM_REL,0x10},
    {"BMI",AM_REL,0x30},{"BVC",AM_REL,0x50},{"BVS",AM_REL,0x70},{"JMP",AM_ABS,0x4C},{"JSR",AM_ABS,0x20},{"RTS",AM_IMP,0x60},
    {"RTI",AM_IMP,0x40},{"CLC",AM_IMP,0x18},{"SEC",AM_IMP,0x38},{"CLD",AM_IMP,0xD8},{"SED",AM_IMP,0xF8},{"CLI",AM_IMP,0x58},
    {"SEI",AM_IMP,0x78},{"CLV",AM_IMP,0xB8},{"PHA",AM_IMP,0x48},{"PLA",AM_IMP,0x68},{"PHP",AM_IMP,0x08},{"PLP",AM_IMP,0x28},
    {"TAX",AM_IMP,0xAA},{"TXA",AM_IMP,0x8A},{"TAY",AM_IMP,0xA8},{"TYA",AM_IMP,0x98},{"TSX",AM_IMP,0xBA},{"TXS",AM_IMP,0x9A},
    {"NOP",AM_IMP,0xEA},
};
#define NOP65 ((int)(sizeof OP65 / sizeof *OP65))

/* kind: 0 nothing to run (comment, directive, data), 1 instruction, 2 JSR, 3 JMP, 4 RTS, 5 branch */
static struct { unsigned short addr; unsigned char nb, b[3], kind, mode; short tgt, imm; char mn[4]; } g_as[ASM_N];
static int g_asReady, g_asMain, g_asStart;

static int AsmIsMnemonic(const char *s, int n)
{
    int i;
    if (n != 3) return 0;
    for (i = 0; i < NOP65; i++)
        if (CodeUp(s[0]) == OP65[i].mn[0] && CodeUp(s[1]) == OP65[i].mn[1] && CodeUp(s[2]) == OP65[i].mn[2]) return 1;
    return 0;
}

static int AsmHex(const char *s, int *nd)
{
    int v = 0, n = 0;
    while ((*s >= '0' && *s <= '9') || (*s >= 'A' && *s <= 'F')) { v = v * 16 + (*s <= '9' ? *s - '0' : *s - 'A' + 10); s++; n++; }
    if (nd) *nd = n;
    return v;
}

/* Two-pass assembly of ASM_SRC so the listing shows real addresses and opcode bytes. */
static void AsmBuild(void)
{
    char lab[40][9];
    int labLine[40], nlab = 0, pass, i;
    for (pass = 0; pass < 2; pass++) {
        unsigned addr = 0xC000;
        for (i = 0; i < ASM_N; i++) {
            const char *s = ASM_SRC[i];
            char tok[3][48];
            int nt = 0, p = 0, k, mode = AM_IMP, val = 0, nb = 0, isLabelOp = 0;
            memset(tok, 0, sizeof tok);
            g_as[i].addr = (unsigned short)addr;
            g_as[i].nb = 0;
            g_as[i].kind = 0;
            g_as[i].tgt = -1;
            g_as[i].imm = -1;
            g_as[i].mn[0] = 0;
            if (s[0] == ';') continue;
            if (s[0] != ' ') {
                for (k = 0; s[p] && s[p] != ' ' && k < 8; p++) tok[0][k++] = s[p];
                if (pass == 0 && nlab < 40) { memcpy(lab[nlab], tok[0], 9); labLine[nlab++] = i; }
            }
            nt = 1;
            while (nt < 3) {
                while (s[p] == ' ') p++;
                if (!s[p] || s[p] == ';') break;
                for (k = 0; s[p] && s[p] != ' ' && k < 47; p++) tok[nt][k++] = s[p];
                nt++;
            }
            if (!tok[1][0]) continue;
            if (!strcmp(tok[1], ".ORG")) { addr = (unsigned)AsmHex(tok[2] + 1, NULL); g_as[i].addr = (unsigned short)addr; continue; }
            if (!strcmp(tok[1], ".BYTE")) {
                const char *q = tok[2];
                int cnt = 0;
                while (*q) {
                    if (*q == '$') { int v = AsmHex(q + 1, NULL); if (cnt < 3) g_as[i].b[cnt] = (unsigned char)v; cnt++; }
                    q++;
                }
                g_as[i].nb = (unsigned char)cnt;
                addr += cnt;
                continue;
            }
            /* operand -> addressing mode and value */
            {
                const char *o = tok[2];
                int L = (int)strlen(o), nd = 0;
                char base[48];
                if (!L) mode = AM_IMP;
                else if (!strcmp(o, "A")) mode = AM_ACC;
                else if (o[0] == '#') { mode = AM_IMM; val = o[1] == '$' ? AsmHex(o + 2, NULL) : atoi(o + 1); }
                else if (o[0] == '(' && L > 3 && o[L - 1] == 'Y') { mode = AM_INDY; val = AsmHex(o + 2, NULL); }
                else if (o[0] == '(') { mode = AM_INDX; val = AsmHex(o + 2, NULL); }
                else {
                    int idx = 0;
                    strcpy(base, o);
                    if (L > 2 && base[L - 2] == ',') { idx = base[L - 1]; base[L - 2] = 0; }
                    if (base[0] == '$') {
                        val = AsmHex(base + 1, &nd);
                        mode = nd <= 2 ? (idx == 'X' ? AM_ZPX : AM_ZP) : (idx == 'X' ? AM_ABSX : idx == 'Y' ? AM_ABSY : AM_ABS);
                    } else {
                        isLabelOp = 1;
                        for (k = 0; k < nlab; k++) if (!strcmp(lab[k], base)) { val = g_as[labLine[k]].addr; g_as[i].tgt = (short)labLine[k]; }
                        mode = idx == 'X' ? AM_ABSX : idx == 'Y' ? AM_ABSY : AM_ABS;
                    }
                }
            }
            {
                int op = -1, isBr = tok[1][0] == 'B' && tok[1][1] != 'I';
                if (isBr) mode = AM_REL;
                for (k = 0; k < NOP65 && op < 0; k++) if (!strcmp(OP65[k].mn, tok[1]) && OP65[k].mode == mode) op = OP65[k].op;
                if (op < 0 && mode == AM_ZP) { mode = AM_ABS; for (k = 0; k < NOP65 && op < 0; k++) if (!strcmp(OP65[k].mn, tok[1]) && OP65[k].mode == mode) op = OP65[k].op; }
                if (op < 0) op = 0xEA;
                nb = mode == AM_IMP || mode == AM_ACC ? 1 : mode >= AM_ABS && mode <= AM_ABSY ? 3 : 2;
                g_as[i].nb = (unsigned char)nb;
                g_as[i].mode = (unsigned char)mode;
                g_as[i].b[0] = (unsigned char)op;
                if (mode == AM_REL) g_as[i].b[1] = (unsigned char)((val - (int)(addr + 2)) & 0xFF);
                else if (nb == 2) g_as[i].b[1] = (unsigned char)(val & 0xFF);
                else if (nb == 3) { g_as[i].b[1] = (unsigned char)(val & 0xFF); g_as[i].b[2] = (unsigned char)((val >> 8) & 0xFF); }
                memcpy(g_as[i].mn, tok[1], 4);
                g_as[i].mn[3] = 0;
                if (mode == AM_IMM) g_as[i].imm = (short)val;
                g_as[i].kind = !strcmp(tok[1], "JSR") ? 2 : !strcmp(tok[1], "JMP") ? 3 : !strcmp(tok[1], "RTS") ? 4 : isBr ? 5 : 1;
                (void)isLabelOp;
                addr += nb;
            }
        }
    }
    g_asMain = g_asStart = 0;
    for (i = 0; i < ASM_N; i++) {
        if (!g_asStart && g_as[i].kind) g_asStart = i;
        if (!strncmp(ASM_SRC[i], "MAIN ", 5)) g_asMain = i;
    }
    g_asReady = 1;
}

static int AsmNext(int k)
{
    int i;
    for (i = k + 1; i < ASM_N; i++) {
        if (g_as[i].kind) return i;
        if (g_as[i].nb) break; /* ran into data */
    }
    return g_asMain;
}

static void AsmStep(Dash *d, CodeSt *c)
{
    int k = c->line, *R = c->reg, A = R[0];
    switch (g_as[k].kind) {
    case 2: if (c->sp < 8) c->stk[c->sp++] = AsmNext(k); c->line = g_as[k].tgt >= 0 ? g_as[k].tgt : AsmNext(k); break;
    case 3: c->line = g_as[k].tgt >= 0 ? g_as[k].tgt : g_asMain; break;
    case 4: c->line = c->sp ? c->stk[--c->sp] : g_asMain; break;
    case 5: c->line = Rf(&d->rng) < 0.68 && g_as[k].tgt >= 0 ? g_as[k].tgt : AsmNext(k); break;
    default: c->line = AsmNext(k); break;
    }
    if (!strcmp(g_as[k].mn, "LDA") || !strcmp(g_as[k].mn, "ADC") || !strcmp(g_as[k].mn, "AND") || !strcmp(g_as[k].mn, "ORA") ||
        !strcmp(g_as[k].mn, "TXA") || !strcmp(g_as[k].mn, "LSR") || !strcmp(g_as[k].mn, "ASL"))
        A = g_as[k].imm >= 0 ? g_as[k].imm : (int)(Rnd(&d->rng) & 0xFF);
    if (!strcmp(g_as[k].mn, "LDX")) R[1] = g_as[k].imm >= 0 ? g_as[k].imm : (int)(Rnd(&d->rng) & 0xFF);
    if (!strcmp(g_as[k].mn, "LDY") || !strcmp(g_as[k].mn, "TAY")) R[2] = g_as[k].imm >= 0 ? g_as[k].imm : A;
    if (!strcmp(g_as[k].mn, "INX")) R[1] = (R[1] + 1) & 0xFF;
    if (!strcmp(g_as[k].mn, "DEX")) R[1] = (R[1] + 255) & 0xFF;
    if (!strcmp(g_as[k].mn, "INY")) R[2] = (R[2] + 1) & 0xFF;
    R[0] = A;
    R[3] += 2 + Ri(&d->rng, 4);
    c->n++;
}

static void DrawAsm(HDC h, Dash *d, RECT in)
{
    CodeSt *c = &d->cd[CP_ASM];
    int w = in.right - in.left, hh = in.bottom - in.top, cw = d->cwS, lh = d->lhS + 1, rows = hh / lh;
    int regs = w >= CX(d, 58), codeR = regs ? in.right - CX(d, 15) : in.right, r, sd, first;
    double top = c->pos - rows / 3.0, fr;
    SelectObject(h, d->fS);
    sd = SaveDC(h);
    IntersectClipRect(h, in.left, in.top, codeR, in.bottom);
    first = (int)floor(top);
    fr = top - first;
    for (r = -1; r <= rows + 1; r++) {
        int li = first + r, y = in.top + (int)((r - fr) * lh);
        char b[20];
        if (li < 0 || li >= ASM_N) continue;
        if (li == c->line) {
            Box(h, in.left, y, codeR, y + lh, bGrid);
            Box(h, in.left, y, in.left + IMAX(2, cw / 3), y + lh, bMid);
        }
        if (g_as[li].nb) {
            int k, p = 0;
            for (k = 0; k < 3 && k < g_as[li].nb; k++) p += _snprintf(b + p, sizeof b - p, "%02X ", g_as[li].b[k]);
            b[19] = 0;
            T(h, in.left + cw, y, li == c->line ? TH.hi : TH.dim, "%04X", g_as[li].addr);
            T(h, in.left + CX(d, 7), y, Mix(TH.dim, TH.mid, 0.35), "%s", b);
        }
        CodeText(h, d, in.left + CX(d, 17), y, ASM_SRC[li], (int)((codeR - in.left) / d->advS) - 17, LG_ASM);
    }
    RestoreDC(h, sd);
    if (regs) {
        int x = codeR + cw, y = in.top, P = 0x20 | (c->reg[0] == 0 ? 2 : 0) | (c->reg[0] & 0x80) | (c->n & 1);
        int k;
        char fl[9];
        SelectObject(h, pDim);
        Line(h, codeR + cw / 2, in.top, codeR + cw / 2, in.bottom);
        T(h, x, y, TH.mid, "REGISTERS"); y += lh + 2;
        T(h, x, y, TH.dim, "A   "); T(h, x + CX(d, 4), y, TH.mid, "$%02X", c->reg[0]); y += lh;
        T(h, x, y, TH.dim, "X   "); T(h, x + CX(d, 4), y, TH.mid, "$%02X", c->reg[1]); y += lh;
        T(h, x, y, TH.dim, "Y   "); T(h, x + CX(d, 4), y, TH.mid, "$%02X", c->reg[2]); y += lh;
        T(h, x, y, TH.dim, "SP  "); T(h, x + CX(d, 4), y, TH.mid, "$%02X", 0xFF - c->sp * 2); y += lh;
        T(h, x, y, TH.dim, "PC  "); T(h, x + CX(d, 4), y, TH.hi, "$%04X", g_as[c->line].addr); y += lh + 4;
        for (k = 0; k < 8; k++) fl[k] = (char)('0' + ((P >> (7 - k)) & 1));
        fl[8] = 0;
        if (y + lh * 2 < in.bottom) { T(h, x, y, TH.dim, "NV-BDIZC"); y += lh; T(h, x, y, TH.mid, "%s", fl); y += lh + 4; }
        if (y + lh * 2 < in.bottom) { T(h, x, y, TH.dim, "CYCLES"); y += lh; T(h, x, y, TH.mid, "%09d", c->reg[3]); y += lh + 4; }
        if (y + lh * 2 < in.bottom) {
            T(h, x, y, TH.dim, "STACK"); y += lh;
            for (k = c->sp - 1; k >= 0 && y + lh <= in.bottom; k--, y += lh) T(h, x, y, TH.dim, "$%04X", g_as[c->stk[k]].addr - 1);
        }
    }
}

/* ================================================================= JavaScript */
static const char *const JS_SRC[] = {
    "// telemetry-client.js - collects sensor feeds for the ops wall",
    "'use strict';",
    "",
    "const RETRY_MIN = 500, RETRY_MAX = 15000;",
    "const feeds = new Map();",
    "",
    "class Feed {",
    "  constructor(id, url, limit = 100) {",
    "    this.id = id;",
    "    this.url = url;",
    "    this.limit = limit;",
    "    this.samples = [];",
    "    this.retry = RETRY_MIN;",
    "    this.socket = null;",
    "  }",
    "",
    "  connect() {",
    "    this.socket = new WebSocket(this.url);",
    "    this.socket.onopen = () => { this.retry = RETRY_MIN; };",
    "    this.socket.onmessage = ev => this.ingest(JSON.parse(ev.data));",
    "    this.socket.onclose = () => {",
    "      setTimeout(() => this.connect(), this.retry);",
    "      this.retry = Math.min(this.retry * 2, RETRY_MAX);",
    "    };",
    "  }",
    "",
    "  ingest(msg) {",
    "    if (!Number.isFinite(msg.value)) return;",
    "    this.samples.push({ t: msg.ts, v: msg.value });",
    "    if (this.samples.length > 600) this.samples.shift();",
    "  }",
    "",
    "  smoothed(alpha = 0.2) {",
    "    let s = this.samples.length ? this.samples[0].v : 0;",
    "    for (const { v } of this.samples) s += alpha * (v - s);",
    "    return s;",
    "  }",
    "}",
    "",
    "function register(id, url, limit) {",
    "  const feed = new Feed(id, url, limit);",
    "  feeds.set(id, feed);",
    "  feed.connect();",
    "  return feed;",
    "}",
    "",
    "async function loadManifest(path) {",
    "  const res = await fetch(path, { cache: 'no-store' });",
    "  if (!res.ok) throw new Error(`manifest ${res.status}`);",
    "  const list = await res.json();",
    "  return list.filter(f => f.enabled)",
    "             .map(f => register(f.id, f.url, f.limit));",
    "}",
    "",
    "function summary() {",
    "  const rows = [];",
    "  for (const [id, feed] of feeds) {",
    "    const v = feed.smoothed();",
    "    rows.push({ id, value: v, alert: v > feed.limit });",
    "  }",
    "  return rows.sort((a, b) => b.value - a.value);",
    "}",
    "",
    "function render(rows) {",
    "  const table = document.getElementById('feeds');",
    "  table.replaceChildren(...rows.map(r => {",
    "    const tr = document.createElement('tr');",
    "    tr.className = r.alert ? 'alert' : '';",
    "    tr.innerHTML = `<td>${r.id}</td><td>${r.value.toFixed(2)}</td>`;",
    "    return tr;",
    "  }));",
    "}",
    "",
    "setInterval(() => {",
    "  const rows = summary();",
    "  const hot = rows.filter(r => r.alert).length;",
    "  document.title = hot ? `OPS WALL (${hot})` : 'OPS WALL';",
    "  render(rows);",
    "}, 1000);",
    "",
    "loadManifest('/feeds.json').catch(err => console.error(err));",
};
#define JS_N ((int)(sizeof JS_SRC / sizeof *JS_SRC))
#define JS_GAP 4

static void DrawJs(HDC h, Dash *d, RECT in)
{
    CodeSt *c = &d->cd[CP_JS];
    int w = in.right - in.left, hh = in.bottom - in.top, cw = d->cwS, lh = d->lhS + 1, rows = hh / lh + 2;
    int per = JS_N + JS_GAP, mm = w >= CX(d, 54), mmW = mm ? IMAX(CX(d, 6), w / 8) : 0, codeR = in.right - (mm ? mmW + cw : 0);
    int first = (int)floor(c->pos), r, sd, cur = (((int)floor(c->pos) + (hh / lh) / 2 + c->n) % per + per) % per;
    double fr = c->pos - first;
    SelectObject(h, d->fS);
    sd = SaveDC(h);
    IntersectClipRect(h, in.left, in.top, codeR, in.bottom);
    for (r = 0; r < rows; r++) {
        int li = (first + r) % per, y = in.top + (int)((r - fr) * lh);
        if (li == cur) Box(h, in.left, y, codeR, y + lh, bGrid);
        if (li >= JS_N) continue;
        T(h, in.left, y, li == cur ? TH.mid : Mix(TH.grid, TH.dim, 0.6), "%3d", li + 1);
        CodeText(h, d, in.left + CX(d, 5), y, JS_SRC[li], (int)((codeR - in.left) / d->advS) - 5, LG_JS);
    }
    RestoreDC(h, sd);
    SelectObject(h, pGrid);
    Line(h, in.left + CX(d, 4), in.top, in.left + CX(d, 4), in.bottom);
    if (mm) {
        /* minimap: every line drawn as faint bars, with the visible window outlined */
        int x0 = in.right - mmW, i, lstep = IMAX(1, IMIN(3, hh / per)), vis = hh / lh;
        double sc = (double)mmW / 70.0;
        int vy = in.top + (int)(fmod(c->pos, per) * lstep);
        for (i = 0; i < per; i++) {
            int y = in.top + i * lstep, k = 0, L;
            if (i >= JS_N || y + lstep > in.bottom) continue;
            L = (int)strlen(JS_SRC[i]);
            while (k < L && JS_SRC[i][k] == ' ') k++;
            if (L > k) Box(h, x0 + (int)(k * sc), y, x0 + IMAX((int)(k * sc) + 1, (int)(IMIN(L, 70) * sc)), y + IMAX(1, lstep - 1), JS_SRC[i][k] == '/' ? bGrid : bDim);
        }
        Frame(h, x0 - 2, vy, in.right, IMIN(in.bottom, vy + vis * lstep), pMid);
        if (vy + vis * lstep > in.top + per * lstep) Frame(h, x0 - 2, in.top, in.right, in.top + vy + vis * lstep - (in.top + per * lstep), pMid);
    }
}

/* ====================================================================== COBOL */
/* first character is the indicator column: ' ' or '*' (comment); sequence numbers are added */
static const char *const COB_SRC[] = {
    " IDENTIFICATION DIVISION.",
    " PROGRAM-ID. LEDGRECN.",
    "* RECONCILE DAILY TRANSACTIONS AGAINST THE MASTER LEDGER",
    " ENVIRONMENT DIVISION.",
    " INPUT-OUTPUT SECTION.",
    " FILE-CONTROL.",
    "     SELECT TRANS-FILE  ASSIGN TO TRANSIN.",
    "     SELECT MASTER-FILE ASSIGN TO MASTIN.",
    "     SELECT REPORT-FILE ASSIGN TO RPTOUT.",
    " DATA DIVISION.",
    " FILE SECTION.",
    " FD  TRANS-FILE.",
    " 01  TRANS-REC.",
    "     05  TR-ACCOUNT        PIC 9(10).",
    "     05  TR-AMOUNT         PIC S9(9)V99 COMP-3.",
    "     05  TR-TYPE           PIC X.",
    "         88  TR-CREDIT     VALUE 'C'.",
    "         88  TR-DEBIT      VALUE 'D'.",
    " FD  MASTER-FILE.",
    " 01  MASTER-REC.",
    "     05  MS-ACCOUNT        PIC 9(10).",
    "     05  MS-BALANCE        PIC S9(11)V99 COMP-3.",
    " FD  REPORT-FILE.",
    " 01  REPORT-LINE           PIC X(132).",
    " WORKING-STORAGE SECTION.",
    " 01  WS-EOF                PIC X VALUE 'N'.",
    "     88  END-OF-TRANS      VALUE 'Y'.",
    " 01  WS-COUNTS.",
    "     05  WS-READ           PIC 9(9) VALUE ZERO.",
    "     05  WS-POSTED         PIC 9(9) VALUE ZERO.",
    "     05  WS-REJECTED       PIC 9(9) VALUE ZERO.",
    " PROCEDURE DIVISION.",
    " 0000-MAIN.",
    "     OPEN INPUT TRANS-FILE MASTER-FILE",
    "          OUTPUT REPORT-FILE.",
    "     PERFORM 1000-READ-TRANS.",
    "     PERFORM 2000-POST-TRANS UNTIL END-OF-TRANS.",
    "     PERFORM 9000-TOTALS.",
    "     CLOSE TRANS-FILE MASTER-FILE REPORT-FILE.",
    "     GOBACK.",
    "*",
    " 1000-READ-TRANS.",
    "     READ TRANS-FILE",
    "         AT END SET END-OF-TRANS TO TRUE",
    "         NOT AT END ADD 1 TO WS-READ",
    "     END-READ.",
    "*",
    " 2000-POST-TRANS.",
    "     IF TR-ACCOUNT = MS-ACCOUNT",
    "         EVALUATE TRUE",
    "             WHEN TR-CREDIT ADD TR-AMOUNT TO MS-BALANCE",
    "             WHEN TR-DEBIT  SUBTRACT TR-AMOUNT FROM MS-BALANCE",
    "         END-EVALUATE",
    "         ADD 1 TO WS-POSTED",
    "     ELSE",
    "         ADD 1 TO WS-REJECTED",
    "     END-IF.",
    "     PERFORM 1000-READ-TRANS.",
    "*",
    " 9000-TOTALS.",
    "     DISPLAY 'RECORDS READ     ' WS-READ.",
    "     DISPLAY 'RECORDS POSTED   ' WS-POSTED.",
    "     DISPLAY 'RECORDS REJECTED ' WS-REJECTED.",
};
#define COB_N ((int)(sizeof COB_SRC / sizeof *COB_SRC))
#define COB_GAP 3

static void CobolLog(Dash *d)
{
    SYSTEMTIME st;
    char *b = d->cbLog[d->cbHead % 8];
    int k = Ri(&d->rng, 6);
    GetSystemTime(&st);
    switch (k) {
    case 0: _snprintf(b, 80, "%02d:%02d:%02d JOB%05d LEDGRECN CHECKPOINT %04d RECS %09.0f", st.wHour, st.wMinute, st.wSecond, d->hdrNode * 41, (int)(d->cbRead / 50000), d->cbRead); break;
    case 1: _snprintf(b, 80, "%02d:%02d:%02d JOB%05d LEDGRECN POSTED %09.0f REJ %06.0f", st.wHour, st.wMinute, st.wSecond, d->hdrNode * 41, d->cbRead - d->cbRej, d->cbRej); break;
    case 2: _snprintf(b, 80, "%02d:%02d:%02d JOB%05d SORT01   MERGE PASS %d COMPLETE", st.wHour, st.wMinute, st.wSecond, d->hdrNode * 41 + 1, 1 + Ri(&d->rng, 9)); break;
    case 3: _snprintf(b, 80, "%02d:%02d:%02d JOB%05d LEDGRECN TRANSIN  VOL L%05d MOUNTED", st.wHour, st.wMinute, st.wSecond, d->hdrNode * 41, 10000 + Ri(&d->rng, 89999)); break;
    case 4: _snprintf(b, 80, "%02d:%02d:%02d JOB%05d LEDGRECN CPU %02d.%02dS  EXCP %07d", st.wHour, st.wMinute, st.wSecond, d->hdrNode * 41, Ri(&d->rng, 60), Ri(&d->rng, 100), (int)(d->cbRead / 9)); break;
    default: _snprintf(b, 80, "%02d:%02d:%02d JOB%05d LEDGRECN ACCT %010u OUT OF BALANCE", st.wHour, st.wMinute, st.wSecond, d->hdrNode * 41, Rnd(&d->rng) % 1000000000u); break;
    }
    b[79] = 0;
    d->cbHead++;
}

static void DrawCobol(HDC h, Dash *d, RECT in)
{
    CodeSt *c = &d->cd[CP_COBOL];
    int w = in.right - in.left, hh = in.bottom - in.top, cw = d->cwS, lh = d->lhS + 1;
    int logRows = hh > lh * 14 ? IMIN(8, (hh / lh) / 3) : hh > lh * 9 ? 2 : 0;
    int srcB = in.bottom - (logRows ? (logRows + 2) * lh + 4 : 0), rows = (srcB - in.top) / lh + 2;
    int per = COB_N + COB_GAP, first = (int)floor(c->pos), r, sd, maxc = (int)(w / d->advS);
    double fr = c->pos - first;
    SelectObject(h, d->fS);
    sd = SaveDC(h);
    IntersectClipRect(h, in.left, in.top, in.right, srcB);
    for (r = 0; r < rows; r++) {
        int li = (first + r) % per, y = in.top + (int)((r - fr) * lh);
        if (li >= COB_N) continue;
        T(h, in.left, y, Mix(TH.grid, TH.dim, 0.6), "%06d", (li + 1) * 100);
        CodeText(h, d, in.left + CX(d, 6), y, COB_SRC[li], maxc - 6, LG_COB);
    }
    RestoreDC(h, sd);
    /* area A / area B guides */
    SelectObject(h, pGrid);
    Line(h, in.left + CX(d, 7) - cw / 2, in.top, in.left + CX(d, 7) - cw / 2, srcB);
    if (logRows) {
        int y = srcB + 2, k;
        Box(h, in.left, y, in.right, y + lh, bGrid);
        T(h, in.left + cw, y, TH.mid, "JOB LOG");
        if (maxc > 44) TR(h, in.right - cw, y, TH.dim, "CLASS A  PRTY 08  STEP02 EXEC");
        y += lh + 2;
        for (k = logRows - 1; k >= 0; k--, y += lh) {
            int idx = d->cbHead - 1 - k;
            if (idx < 0) continue;
            T(h, in.left, y, k == 0 ? TH.mid : TH.dim, "%.*s", maxc, d->cbLog[idx % 8]);
        }
        {
            char b[96];
            _snprintf(b, sizeof b, "READ %010.0f  POSTED %010.0f  REJECTED %06.0f", d->cbRead, d->cbRead - d->cbRej, d->cbRej);
            b[95] = 0;
            T(h, in.left, y, TH.mid, "%.*s", maxc, b);
        }
    }
}

/* ==================================================================== Fortran */
static const char *const F77_SRC[] = {
    "      PROGRAM TRAJ",
    "C     ------------------------------------------------------------",
    "C     TRAJ - PROPAGATE A LOW ORBIT FOR 96 MINUTES, PRINT EACH MINUTE",
    "C     ------------------------------------------------------------",
    "      IMPLICIT NONE",
    "      DOUBLE PRECISION Y(6), T",
    "      INTEGER N",
    "      DATA Y /6.778D6, 0.0D0, 0.0D0, 0.0D0, 7.6686D3, 0.0D0/",
    "      T = 0.0D0",
    "      WRITE (6, 900)",
    "      DO 50 N = 1, 96",
    "         CALL ORBPROP(Y, T, T + 60.0D0, 12)",
    "         T = T + 60.0D0",
    "         WRITE (6, 910) T, Y(1), Y(2), Y(3)",
    "   50 CONTINUE",
    "      STOP",
    "  900 FORMAT (1X, 'TIME (S)', 8X, 'X (M)', 13X, 'Y (M)', 13X, 'Z (M)')",
    "  910 FORMAT (1X, F8.1, 3(2X, E16.8))",
    "      END",
    "C",
    "C     ORBPROP - FOURTH-ORDER RUNGE-KUTTA STEPS FROM T0 TO T1",
    "C",
    "      SUBROUTINE ORBPROP(Y, T0, T1, NSTEP)",
    "      IMPLICIT NONE",
    "      INTEGER NSTEP, I, K",
    "      DOUBLE PRECISION Y(6), T0, T1, H, T",
    "      DOUBLE PRECISION K1(6), K2(6), K3(6), K4(6), YT(6)",
    "      H = (T1 - T0) / DBLE(NSTEP)",
    "      T = T0",
    "      DO 100 I = 1, NSTEP",
    "         CALL DERIV(T, Y, K1)",
    "         DO 10 K = 1, 6",
    "   10    YT(K) = Y(K) + 0.5D0*H*K1(K)",
    "         CALL DERIV(T + 0.5D0*H, YT, K2)",
    "         DO 20 K = 1, 6",
    "   20    YT(K) = Y(K) + 0.5D0*H*K2(K)",
    "         CALL DERIV(T + 0.5D0*H, YT, K3)",
    "         DO 30 K = 1, 6",
    "   30    YT(K) = Y(K) + H*K3(K)",
    "         CALL DERIV(T + H, YT, K4)",
    "         DO 40 K = 1, 6",
    "            Y(K) = Y(K) + H/6.0D0*(K1(K) + 2.0D0*K2(K)",
    "     &             + 2.0D0*K3(K) + K4(K))",
    "   40    CONTINUE",
    "         T = T + H",
    "  100 CONTINUE",
    "      RETURN",
    "      END",
    "C",
    "C     DERIV - TWO-BODY ACCELERATION PLUS THE J2 OBLATENESS TERM",
    "C",
    "      SUBROUTINE DERIV(T, Y, DY)",
    "      IMPLICIT NONE",
    "      DOUBLE PRECISION T, Y(6), DY(6), R, R2, R3, ZR, FJ",
    "      DOUBLE PRECISION GM, RE, J2",
    "      PARAMETER (GM = 3.986004418D14, RE = 6.378137D6)",
    "      PARAMETER (J2 = 1.08263D-3)",
    "      R2 = Y(1)**2 + Y(2)**2 + Y(3)**2",
    "      R  = SQRT(R2)",
    "      R3 = R2*R",
    "      ZR = (Y(3)/R)**2",
    "      FJ = 1.5D0*J2*(RE/R)**2",
    "      DY(1) = Y(4)",
    "      DY(2) = Y(5)",
    "      DY(3) = Y(6)",
    "      DY(4) = -GM*Y(1)/R3*(1.0D0 + FJ*(1.0D0 - 5.0D0*ZR))",
    "      DY(5) = -GM*Y(2)/R3*(1.0D0 + FJ*(1.0D0 - 5.0D0*ZR))",
    "      DY(6) = -GM*Y(3)/R3*(1.0D0 + FJ*(3.0D0 - 5.0D0*ZR))",
    "      RETURN",
    "      END",
};
#define F77_N ((int)(sizeof F77_SRC / sizeof *F77_SRC))
#define F77_GAP 2

static void DrawFortran(HDC h, Dash *d, RECT in)
{
    CodeSt *c = &d->cd[CP_F77];
    int w = in.right - in.left, hh = in.bottom - in.top, lh = d->lhS + 1;
    int maxc = (int)(w / d->advS), seq = maxc >= 82, rows = (hh - lh * 2 - 4) / lh, per = F77_N + F77_GAP, r, k;
    int yTop = in.top + lh + 3, cols = IMIN(maxc, seq ? 80 : 72);
    char ruler[96];
    SelectObject(h, d->fS);
    /* column ruler */
    for (k = 0; k < cols && k < 95; k++) ruler[k] = (char)((k + 1) % 10 == 0 ? '0' + ((k + 1) / 10) % 10 : (k + 1) % 5 == 0 ? '+' : '-');
    ruler[k] = 0;
    T(h, in.left, in.top, Mix(TH.grid, TH.dim, 0.5), "%s", ruler);
    /* fixed-form column guides: label | continuation | statement ... | 72 */
    SelectObject(h, pGrid);
    Line(h, in.left + CX(d, 5), yTop, in.left + CX(d, 5), yTop + rows * lh);
    Line(h, in.left + CX(d, 6), yTop, in.left + CX(d, 6), yTop + rows * lh);
    if (maxc > 72) Line(h, in.left + CX(d, 72), yTop, in.left + CX(d, 72), yTop + rows * lh);
    /* deck: newest card at the bottom */
    for (r = 0; r < rows; r++) {
        int li = ((c->line - (rows - 1 - r)) % per + per) % per, y = yTop + r * lh;
        if (r == rows - 1 && c->hold < 0.5) Box(h, in.left, y, in.left + CX(d, cols), y + lh, bGrid);
        if (li >= F77_N) continue;
        CodeText(h, d, in.left, y, F77_SRC[li], IMIN(cols, 72), LG_F77);
        if (seq) T(h, in.left + CX(d, 72), y, Mix(TH.grid, TH.dim, 0.6), "TRJ%05d", (li + 1) * 10);
    }
    {
        int y = in.bottom - lh;
        static const char *ST[] = { "READING", "SYNTAX OK", "COMPILING", "LINKING" };
        T(h, in.left, y, TH.mid, "CARD %05d", c->n);
        if (maxc > 30) T(h, in.left + CX(d, 12), y, TH.dim, "DECK TRAJ  READER 1");
        if (maxc > 46) TR(h, in.left + CX(d, cols), y, (c->n / 40) % 4 == 2 ? TH.mid : TH.dim, ST[(c->n / 40) % 4]);
    }
}

/* ======================================================================= Lisp */
typedef struct { const char *in, *out; } LispEval;
static const LispEval LISP_E[] = {
    { "(defparameter *contacts*\n  '((:id 7 :speed 420 :range 12)\n    (:id 19 :speed 55 :range 20)\n    (:id 31 :speed 1184 :range 10)\n    (:id 44 :speed 6 :range 10)))", "*CONTACTS*" },
    { "(length *contacts*)", "4" },
    { "(defun threat (c)\n  (/ (getf c :speed) (max 1 (getf c :range))))", "THREAT" },
    { "(mapcar #'threat *contacts*)", "(35 11/4 592/5 3/5)" },
    { "(sort (mapcar #'threat *contacts*) #'>)", "(592/5 35 11/4 3/5)" },
    { "(remove-if-not (lambda (c) (> (threat c) 10))\n               *contacts*)", "((:ID 7 :SPEED 420 :RANGE 12)\n (:ID 31 :SPEED 1184 :RANGE 10))" },
    { "(loop for c in *contacts*\n      maximize (threat c))", "592/5" },
    { "(float 592/5)", "118.4" },
    { "(assoc 'sector-7 '((sector-4 . clear)\n                  (sector-7 . alert)))", "(SECTOR-7 . ALERT)" },
    { "(format nil \"~a contacts, ~a hostile\" 4 2)", "\"4 contacts, 2 hostile\"" },
    { "(defun fact (n)\n  (if (< n 2) 1 (* n (fact (1- n)))))", "FACT" },
    { "(fact 20)", "2432902008176640000" },
    { "(reduce #'+ '(3 1 4 1 5 9 2 6))", "31" },
    { "(expt 2 64)", "18446744073709551616" },
    { "(let ((a 3) (b 4))\n  (sqrt (+ (* a a) (* b b))))", "5.0" },
};
#define LISP_N ((int)(sizeof LISP_E / sizeof *LISP_E))
#define LISP_PROMPT "CL-USER> "
#define LISP_MAXL 96

typedef struct { const char *p; int n, kind; } LLine; /* kind 0 prompt line, 1 continuation, 2 output */

static int LispLines(const char *s, int n, int kind, LLine *L, int nl)
{
    int i = 0, st = 0;
    for (i = 0; i <= n; i++) {
        if (i == n || s[i] == '\n') {
            if (nl < LISP_MAXL) { L[nl].p = s + st; L[nl].n = i - st; L[nl].kind = kind; nl++; }
            if (kind == 0) kind = 1;
            st = i + 1;
        }
    }
    return nl;
}

static void DrawLisp(HDC h, Dash *d, RECT in)
{
    CodeSt *c = &d->cd[CP_LISP];
    LLine L[LISP_MAXL];
    int hh = in.bottom - in.top, cw = d->cwS, lh = d->lhS + 1, rows = hh / lh, nl = 0, k, i, back;
    int pw = (int)strlen(LISP_PROMPT), maxc = (int)((in.right - in.left) / d->advS), match = -1, curStart = 0;
    const char *cur = LISP_E[c->src].in;
    back = IMIN(12, c->n);
    for (k = back; k >= 1; k--) {
        const LispEval *e = &LISP_E[((c->src - k) % LISP_N + LISP_N) % LISP_N];
        nl = LispLines(e->in, (int)strlen(e->in), 0, L, nl);
        nl = LispLines(e->out, (int)strlen(e->out), 2, L, nl);
    }
    curStart = nl;
    nl = LispLines(cur, c->chr, 0, L, nl);
    if (c->phase == 2) nl = LispLines(LISP_E[c->src].out, (int)strlen(LISP_E[c->src].out), 2, L, nl);
    /* matching parenthesis for the one just typed */
    if (c->phase == 0 && c->chr > 0 && cur[c->chr - 1] == ')') {
        int dep = 0;
        for (i = c->chr - 1; i >= 0; i--) {
            if (cur[i] == ')') dep++;
            else if (cur[i] == '(' && --dep == 0) { match = i; break; }
        }
    }
    SelectObject(h, d->fS);
    for (i = IMAX(0, nl - rows), k = 0; i < nl; i++, k++) {
        int y = in.top + (rows - IMIN(rows, nl) + k) * lh, x = in.left + (L[i].kind == 2 ? 0 : CX(d, pw));
        if (L[i].kind == 0) T(h, in.left, y, i >= curStart ? TH.mid : TH.dim, LISP_PROMPT);
        if (L[i].kind == 2) { T(h, x, y, Mix(TH.mid, TH.hi, 0.25), "%.*s", IMIN(maxc, L[i].n), L[i].p); continue; }
        {
            char b[160];
            int n = IMIN(L[i].n, 159);
            memcpy(b, L[i].p, n);
            b[n] = 0;
            CodeText(h, d, x, y, b, maxc - pw, LG_LISP);
        }
        if (match >= 0 && i >= curStart && cur + match >= L[i].p && cur + match < L[i].p + L[i].n) {
            int mx = x + (int)CX(d, (cur + match - L[i].p));
            Frame(h, mx - 1, y, mx + cw + 1, y + lh, pMid);
        }
        if (i == nl - 1 && c->phase == 0 && fmod(d->t, 0.7) < 0.45) {
            int cx = x + CX(d, L[i].n);
            Box(h, cx + 1, y + 1, cx + cw, y + lh - 1, bDim);
        }
    }
}

/* ===================================================================== Pascal */
static const char *const PAS_GUIDE[] = {
    "program Guide;",
    "",
    "{ Proportional navigation: turn so the line-of-sight",
    "  angle to the target stops changing }",
    "",
    "uses Math;",
    "",
    "const",
    "  NavGain  = 4.0;",
    "  MaxAccel = 300.0;   { m/s/s }",
    "  Dt       = 0.01;",
    "",
    "type",
    "  Vec2 = record",
    "    X, Y: Real;",
    "  end;",
    "",
    "var",
    "  Pos, Vel, TgtPos, TgtVel: Vec2;",
    "  LosOld, Time: Real;",
    "  Step: Integer;",
    "",
    "function Angle(const A, B: Vec2): Real;",
    "begin",
    "  Angle := ArcTan2(B.Y - A.Y, B.X - A.X);",
    "end;",
    "",
    "function Range(const A, B: Vec2): Real;",
    "begin",
    "  Range := Sqrt(Sqr(B.X - A.X) + Sqr(B.Y - A.Y));",
    "end;",
    "",
    "procedure Steer(LosRate, Closing: Real);",
    "var",
    "  Cmd, Heading: Real;",
    "begin",
    "  Cmd := NavGain * Closing * LosRate;",
    "  if Cmd > MaxAccel then Cmd := MaxAccel",
    "  else if Cmd < -MaxAccel then Cmd := -MaxAccel;",
    "  Heading := ArcTan2(Vel.Y, Vel.X) + Pi / 2;",
    "  Vel.X := Vel.X + Cmd * Cos(Heading) * Dt;",
    "  Vel.Y := Vel.Y + Cmd * Sin(Heading) * Dt;",
    "end;",
    "",
    "begin",
    "  Pos.X := 0;        Pos.Y := 0;",
    "  Vel.X := 600;      Vel.Y := 0;",
    "  TgtPos.X := 8000;  TgtPos.Y := 3000;",
    "  TgtVel.X := -250;  TgtVel.Y := 0;",
    "  LosOld := Angle(Pos, TgtPos);",
    "  Time := 0;  Step := 0;",
    "  repeat",
    "    Pos.X := Pos.X + Vel.X * Dt;",
    "    Pos.Y := Pos.Y + Vel.Y * Dt;",
    "    TgtPos.X := TgtPos.X + TgtVel.X * Dt;",
    "    Steer((Angle(Pos, TgtPos) - LosOld) / Dt, 850.0);",
    "    LosOld := Angle(Pos, TgtPos);",
    "    Time := Time + Dt;",
    "    Inc(Step);",
    "    if Step mod 100 = 0 then",
    "      WriteLn(Time:6:2, Range(Pos, TgtPos):10:1);",
    "  until (Range(Pos, TgtPos) < 5.0) or (Time > 60.0);",
    "  WriteLn('Intercept at t = ', Time:0:2, ' s');",
    "end.",
    0
};
static const char *const PAS_COOL[] = {
    "program Coolant;",
    "",
    "{ PID loop that holds the core temperature at the set point }",
    "",
    "const",
    "  SetPoint = 285.0;   { deg C }",
    "  Kp = 2.2;  Ki = 0.35;  Kd = 0.8;",
    "",
    "var",
    "  Temp, Err, LastErr, Integral, Pump: Real;",
    "  Tick: Integer;",
    "",
    "function Clamp(V, Lo, Hi: Real): Real;",
    "begin",
    "  if V < Lo then Clamp := Lo",
    "  else if V > Hi then Clamp := Hi",
    "  else Clamp := V;",
    "end;",
    "",
    "begin",
    "  Temp := 310.0;  LastErr := 0;  Integral := 0;",
    "  for Tick := 1 to 600 do",
    "  begin",
    "    Err := Temp - SetPoint;",
    "    Integral := Clamp(Integral + Err, -500, 500);",
    "    Pump := Clamp(Kp * Err + Ki * Integral",
    "                  + Kd * (Err - LastErr), 0, 100);",
    "    LastErr := Err;",
    "    Temp := Temp + 0.9 - Pump * 0.05;",
    "    if Tick mod 60 = 0 then",
    "      WriteLn('t=', Tick:4, '  core=', Temp:7:2, '  pump=', Pump:5:1);",
    "  end;",
    "end.",
    0
};
static const char *const *const PAS_FILES[] = { PAS_GUIDE, PAS_COOL };
static const char *const PAS_NAMES[] = { "GUIDE.PAS", "COOLANT.PAS" };
#define PAS_NF 2

static int PasLines(int f) { int n = 0; while (PAS_FILES[f][n]) n++; return n; }

static void DrawPascal(HDC h, Dash *d, RECT in)
{
    CodeSt *c = &d->cd[CP_PAS];
    const char *const *src = PAS_FILES[c->src];
    int w = in.right - in.left, cw = d->cwS, lh = d->lhS + 1, nlines = PasLines(c->src);
    int fT = in.top + lh * 2 + 2, fB = in.bottom - lh - 3, rows = (fB - fT - 6) / lh, top, r, maxc = (int)((w - CX(d, 2)) / d->advS);
    int curLine = IMIN(c->line, nlines - 1), curChr = c->line < nlines ? c->chr : (int)strlen(src[nlines - 1]);
    char b[96];
    SelectObject(h, d->fS);
    /* menu bar */
    Box(h, in.left, in.top, in.right, in.top + lh + 1, bGrid);
    T(h, in.left + cw, in.top, TH.mid, "%.*s", (int)(w / d->advS) - 2, "File  Edit  Search  Run  Compile  Debug  Tools  Window");
    /* editor window with a double frame and the file name on the top edge */
    Frame(h, in.left, fT, in.right, fB, pDim);
    Frame(h, in.left + 3, fT + 3, in.right - 3, fB - 3, pGrid);
    _snprintf(b, sizeof b, " %s ", PAS_NAMES[c->src]);
    b[95] = 0;
    Box(h, in.left + (w - TW(h, b)) / 2, fT - lh / 2, in.left + (w + TW(h, b)) / 2, fT + lh / 2 + 1, bPanel);
    TC(h, in.left + w / 2, fT - lh / 2, TH.mid, b);
    top = IMAX(0, curLine - rows + 2);
    for (r = 0; r < rows; r++) {
        int li = top + r, y = fT + 5 + r * lh, n;
        if (li > curLine || li >= nlines) break;
        n = li < curLine ? (int)strlen(src[li]) : curChr;
        CodeText(h, d, in.left + cw, y, src[li], IMIN(n, maxc), LG_PAS);
        if (li == curLine && c->phase == 0 && fmod(d->t, 0.5) < 0.3) {
            int cx = in.left + cw + CX(d, IMIN(n, maxc));
            Box(h, cx, y + lh - IMAX(2, lh / 6) - 1, cx + cw, y + lh - 1, bMid);
        }
    }
    /* status line */
    _snprintf(b, sizeof b, " %d:%d ", curLine + 1, curChr + 1);
    b[95] = 0;
    T(h, in.left + CX(d, 2), in.bottom - lh, TH.mid, "%s", b);
    T(h, in.left + CX(d, 12), in.bottom - lh, TH.dim, "Insert");
    if (w > CX(d, 56)) TR(h, in.right - cw, in.bottom - lh, TH.dim, "F1 Help  F2 Save  F3 Open  F9 Make");
    if (c->phase == 1) {
        /* compile box */
        int bw = IMIN(w - CX(d, 4), CX(d, 36)), bh = lh * 7, x = in.left + (w - bw) / 2, y = fT + (fB - fT - bh) / 2;
        int done = c->t > 1.6, shown = done ? nlines : (int)(nlines * c->t / 1.6);
        Box(h, x, y, x + bw, y + bh, bPanel);
        Frame(h, x, y, x + bw, y + bh, pMid);
        Frame(h, x + 3, y + 3, x + bw - 3, y + bh - 3, pDim);
        TC(h, x + bw / 2, y + 4, TH.mid, "Compiling");
        T(h, x + CX(d, 2), y + 6 + lh * 1, TH.dim, "Main file: %s", PAS_NAMES[c->src]);
        T(h, x + CX(d, 2), y + 6 + lh * 2, TH.dim, "%s", done ? "Done." : "Compiling...");
        T(h, x + CX(d, 2), y + 6 + lh * 3, TH.dim, "Total lines: %d", shown);
        T(h, x + CX(d, 2), y + 6 + lh * 4, TH.dim, "Code size:   %d bytes", shown * 37 + 1104);
        if (done && fmod(d->t, 0.8) < 0.5) TC(h, x + bw / 2, y + 6 + lh * 5, TH.mid, "Success: press any key");
    }
}

/* ==================================================================== C diff */
/* "F path" starts a file, "@ line function" starts a hunk, other lines start with ' ', '+' or '-' */
static const char *const DIFF_SRC[] = {
    "F src/guidance.c",
    "@ 88 static double los_rate(const state_t *s)",
    "     double dx = s->tgt.x - s->pos.x;",
    "     double dy = s->tgt.y - s->pos.y;",
    "     double r2 = dx * dx + dy * dy;",
    "+",
    "+    if (r2 < 1e-6)",
    "+        return 0.0;     /* on top of the target: no line of sight */",
    "     double vx = s->tgt_vel.x - s->vel.x;",
    "     double vy = s->tgt_vel.y - s->vel.y;",
    "     return (dx * vy - dy * vx) / r2;",
    " }",
    "@ 131 void steer(state_t *s, double dt)",
    " {",
    "     double cmd = NAV_GAIN * s->closing * los_rate(s);",
    "-    if (cmd > MAX_ACCEL) cmd = MAX_ACCEL;",
    "-    if (cmd < -MAX_ACCEL) cmd = -MAX_ACCEL;",
    "+    cmd = clamp(cmd, -MAX_ACCEL, MAX_ACCEL);",
    "+    cmd = rate_limit(&s->cmd_filter, cmd, dt);",
    "     double hdg = atan2(s->vel.y, s->vel.x) + M_PI_2;",
    "     s->vel.x += cmd * cos(hdg) * dt;",
    "     s->vel.y += cmd * sin(hdg) * dt;",
    "@ 164 int guidance_tick(state_t *s, double dt)",
    "     integrate(s, dt);",
    "-    if (range(s) < 5.0)",
    "-        return 1;",
    "+    double r = range(s);",
    "+    if (r < s->cfg.fuze_radius) {",
    "+        log_event(EV_INTERCEPT, s->t, r);",
    "+        return 1;",
    "+    }",
    "+    if (s->t > s->cfg.timeout) {",
    "+        log_event(EV_TIMEOUT, s->t, r);",
    "+        return -1;",
    "+    }",
    "     steer(s, dt);",
    "     return 0;",
    " }",
    "F src/telemetry.c",
    "@ 42 static int send_frame(link_t *ln, const frame_t *f)",
    "     uint8_t buf[FRAME_MAX];",
    "     size_t n = encode_frame(f, buf, sizeof buf - 1);",
    "-    if (n == 0)",
    "-        return -1;",
    "+    if (n == 0) {",
    "+        ln->stats.encode_errors++;",
    "+        return -EINVAL;",
    "+    }",
    "+    buf[n] = crc8(buf, n);",
    "+    n++;",
    "     return link_write(ln, buf, n);",
    " }",
    "@ 77 void telemetry_poll(link_t *ln)",
    " {",
    "-    for (int i = 0; i < 8; i++)",
    "+    for (int i = 0; i < ln->nchan; i++)",
    "         sample_channel(ln, i);",
    "+    ln->stats.polls++;",
    " }",
    "F include/link.h",
    "@ 19 typedef struct link_stats",
    "     unsigned long frames_out;",
    "     unsigned long frames_in;",
    "+    unsigned long encode_errors;",
    "+    unsigned long polls;",
    " } link_stats_t;",
};
#define DIFF_N ((int)(sizeof DIFF_SRC / sizeof *DIFF_SRC))
#define DIFF_MAXH 16
static struct { int at, n, file, o0, on, n0, nn, add, del; } g_dh[DIFF_MAXH];
static int g_ndh, g_dhReady;

static void DiffBuild(void)
{
    int i, file = 0, delta = 0;
    g_ndh = 0;
    for (i = 0; i < DIFF_N; i++) {
        const char *s = DIFF_SRC[i];
        if (s[0] == 'F') { file = i; delta = 0; continue; }
        if (s[0] == '@' && g_ndh < DIFF_MAXH) {
            int k = g_ndh++;
            memset(&g_dh[k], 0, sizeof g_dh[k]);
            g_dh[k].at = i; g_dh[k].file = file;
            g_dh[k].o0 = atoi(s + 2); g_dh[k].n0 = g_dh[k].o0 + delta;
            continue;
        }
        if (g_ndh) {
            int k = g_ndh - 1;
            g_dh[k].n++;
            if (s[0] != '+') g_dh[k].on++;
            if (s[0] != '-') g_dh[k].nn++;
            if (s[0] == '+') { g_dh[k].add++; delta++; }
            if (s[0] == '-') { g_dh[k].del++; delta--; }
        }
    }
    g_dhReady = 1;
}

static double DiffHold(int k) { return 2.0 + g_dh[k].n * 0.32; }

/* draws hunk k from y down; returns the y below it. Only the hunk under review animates. */
static int DiffHunk(HDC h, Dash *d, int k, int x0, int x1, int y, int yMax, int shown, int skip, int focus, int maxc)
{
    int lh = d->lhS + 1, r, on = g_dh[k].o0, nn = g_dh[k].n0, vis = 0;
    COLORREF cNum = Mix(TH.grid, TH.dim, 0.6);
    char b[160];
    const char *fnm = strchr(DIFF_SRC[g_dh[k].at] + 2, ' ');
    _snprintf(b, sizeof b, "@@ -%d,%d +%d,%d @@ %s", g_dh[k].o0, g_dh[k].on, g_dh[k].n0, g_dh[k].nn, fnm ? fnm + 1 : "");
    b[159] = 0;
    T(h, x0, y, focus ? Mix(TH.dim, TH.mid, 0.6) : TH.dim, "%.*s", maxc, b);
    y += lh + 2;
    for (r = 0; r < g_dh[k].n && r < shown; r++) {
        const char *s = DIFF_SRC[g_dh[k].at + 1 + r];
        int yy = y + (r - skip) * lh;
        if (r >= skip && yy + lh <= yMax) {
            vis++;
            if (s[0] == '+') Box(h, x0, yy, x1, yy + lh, bGrid);
            if (focus) Box(h, x0, yy, x0 + 2, yy + lh, bDim);
            if (s[0] != '+') T(h, x0 + CX(d, 0.5), yy, cNum, "%4d", on);
            if (s[0] != '-') T(h, x0 + CX(d, 5.5), yy, cNum, "%4d", nn);
            if (s[0] == '+') T(h, x0 + CX(d, 10.5), yy, focus ? TH.hi : TH.mid, "+");
            if (s[0] == '-') T(h, x0 + CX(d, 10.5), yy, TH.alert, "-");
            if (s[0] == '-') T(h, x0 + CX(d, 11.5), yy, Mix(TH.grid, TH.dim, 0.7), "%.*s", maxc - 12, s + 1);
            else CodeText(h, d, x0 + CX(d, 11.5), yy, s + 1, maxc - 12, LG_C);
        }
        if (s[0] != '+') on++;
        if (s[0] != '-') nn++;
    }
    return y + vis * lh + lh / 2;
}

static void DrawDiff(HDC h, Dash *d, RECT in)
{
    CodeSt *c = &d->cd[CP_DIFF];
    int w = in.right - in.left, lh = d->lhS + 1, maxc = (int)(w / d->advS);
    int k = c->src % g_ndh, y, add = 0, del = 0, j, kk, prev, yMax = in.bottom - lh - 2;
    const char *fn = DIFF_SRC[g_dh[k].file] + 2;
    char b[160];
    for (j = 0; j < g_ndh; j++) if (g_dh[j].file == g_dh[k].file) { add += g_dh[j].add; del += g_dh[j].del; }
    SelectObject(h, d->fS);
    /* file header */
    Box(h, in.left, in.top, in.right, in.top + lh + 1, bGrid);
    T(h, in.left + d->cwS, in.top, TH.mid, "%s", fn);
    if (maxc > (int)strlen(fn) + 14) {
        _snprintf(b, sizeof b, "+%d -%d", add, del);
        b[159] = 0;
        TR(h, in.right - d->cwS, in.top, TH.dim, b);
    }
    y = in.top + lh + 3;
    {
        /* the hunk under review is revealed line by line; the ones after it wait below */
        int n = g_dh[k].n, shown = IMIN(n, (int)(c->t * 22)), rows = (yMax - y) / lh - 1, skip = 0;
        if (n > rows && c->t > 1.0) skip = IMIN(n - rows, (int)((c->t - 1.0) / (DiffHold(k) - 1.5) * (n - rows + 1)));
        y = DiffHunk(h, d, k, in.left, in.right, y, yMax, shown, skip, 1, maxc);
        prev = k;
        for (j = 1, kk = (k + 1) % g_ndh; j < g_ndh && shown >= n && y + lh * 3 < yMax; j++, kk = (kk + 1) % g_ndh) {
            if (g_dh[kk].file != g_dh[prev].file) {
                Box(h, in.left, y, in.right, y + lh + 1, bGrid);
                T(h, in.left + d->cwS, y, TH.dim, "%s", DIFF_SRC[g_dh[kk].file] + 2);
                y += lh + 3;
            }
            y = DiffHunk(h, d, kk, in.left, in.right, y, yMax, g_dh[kk].n, 0, 0, maxc);
            prev = kk;
        }
    }
    {
        int done = c->t > DiffHold(k) - 1.2;
        y = in.bottom - lh;
        T(h, in.left, y, TH.dim, "HUNK %d/%d", k + 1, g_ndh);
        if (maxc > 24) T(h, in.left + CX(d, 12), y, done ? TH.mid : TH.dim, "%s", done ? "[APPROVED]" : "REVIEWING");
        if (maxc > 44) TR(h, in.right, y, TH.dim, "2 COMMENTS  CI PASSED");
    }
}

/* ===================================================================== shared */
static void InitCode(Dash *d)
{
    int i;
    if (!g_asReady) AsmBuild();
    if (!g_dhReady) DiffBuild();
    memset(d->cd, 0, sizeof d->cd);
    for (i = 0; i < NCODEP; i++) d->cd[i].seed = Rnd(&d->rng);
    d->cd[CP_ASM].line = g_asStart;
    d->cd[CP_ASM].pos = g_asStart;
    d->cd[CP_ASM].reg[3] = Ri(&d->rng, 900000);
    for (i = 0; i < 40; i++) AsmStep(d, &d->cd[CP_ASM]);
    d->cd[CP_ASM].pos = d->cd[CP_ASM].line;
    d->cd[CP_JS].pos = Ri(&d->rng, JS_N);
    d->cd[CP_COBOL].pos = Ri(&d->rng, COB_N);
    d->cd[CP_F77].line = Ri(&d->rng, F77_N);
    d->cd[CP_F77].n = 100 + Ri(&d->rng, 300);
    d->cd[CP_F77].hold = 9;
    d->cd[CP_LISP].src = Ri(&d->rng, LISP_N);
    d->cd[CP_LISP].n = 12;
    d->cd[CP_PAS].src = Ri(&d->rng, PAS_NF);
    d->cd[CP_PAS].line = Ri(&d->rng, PasLines(d->cd[CP_PAS].src) / 2);
    d->cd[CP_DIFF].src = Ri(&d->rng, g_ndh);
    d->cd[CP_DIFF].t = 2;
    d->cbRead = 1000000 + Ri(&d->rng, 9000000);
    d->cbRej = Ri(&d->rng, 900);
    for (i = 0; i < 8; i++) CobolLog(d);
}

static void UpdateCode(Dash *d, double sdt)
{
    CodeSt *c;
    /* 6502: about seven instructions a second, view eases toward the program counter */
    c = &d->cd[CP_ASM];
    c->acc += sdt * 7.0;
    while (c->acc >= 1) { c->acc -= 1; AsmStep(d, c); }
    c->pos += (c->line - c->pos) * IMIN(1.0, sdt * 5.0);
    /* JavaScript: steady smooth scroll; the highlighted line moves now and then */
    c = &d->cd[CP_JS];
    c->pos = fmod(c->pos + sdt * 1.4, JS_N + JS_GAP);
    c->t += sdt;
    if (c->t > 2.5) { c->t = 0; c->n = Ri(&d->rng, 9) - 4; }
    /* COBOL: slow scroll, job log lines and record counters */
    c = &d->cd[CP_COBOL];
    c->pos = fmod(c->pos + sdt * 0.9, COB_N + COB_GAP);
    d->cbRead += sdt * (2600 + Rf(&d->rng) * 900);
    if (Rf(&d->rng) < sdt * 0.8) d->cbRej += 1;
    d->cbNext -= sdt;
    if (d->cbNext <= 0) { CobolLog(d); d->cbNext = 0.8 + Rf(&d->rng) * 1.6; }
    /* Fortran: one card at a time */
    c = &d->cd[CP_F77];
    c->hold += sdt;
    c->acc += sdt / 0.42;
    if (c->acc >= 1) { c->acc = 0; c->line = (c->line + 1) % (F77_N + F77_GAP); c->n++; c->hold = 0; }
    /* Lisp: type, evaluate, show the result, next form */
    c = &d->cd[CP_LISP];
    c->t += sdt;
    if (c->phase == 0) {
        const char *s = LISP_E[c->src].in;
        int L = (int)strlen(s);
        c->acc += sdt * 19.0;
        while (c->acc >= 1 && c->chr < L) {
            c->acc -= 1;
            c->chr++;
            if (s[c->chr - 1] == '\n') { while (s[c->chr] == ' ') c->chr++; c->acc -= 3; }
        }
        if (c->chr >= L) { c->phase = 1; c->t = 0; }
    } else if (c->phase == 1) {
        if (c->t > 0.45) { c->phase = 2; c->t = 0; }
    } else if (c->t > 1.6) {
        c->src = (c->src + 1) % LISP_N; c->chr = 0; c->phase = 0; c->t = 0; c->acc = -4;
        if (c->n < 12) c->n++;
    }
    /* Pascal: typed in, then compiled */
    c = &d->cd[CP_PAS];
    c->t += sdt;
    if (c->phase == 0) {
        const char *const *src = PAS_FILES[c->src];
        int nl = PasLines(c->src);
        c->acc += sdt * 24.0;
        while (c->acc >= 1 && c->phase == 0) {
            int L = (int)strlen(src[c->line]);
            c->acc -= 1;
            if (c->chr == 0) while (c->chr < L && src[c->line][c->chr] == ' ') c->chr++;
            if (c->chr < L) c->chr++;
            else {
                c->acc -= 3;
                c->chr = 0;
                if (++c->line >= nl) { c->line = nl; c->phase = 1; c->t = 0; }
            }
        }
    } else if (c->t > 3.4) {
        c->src = (c->src + 1) % PAS_NF; c->line = 0; c->chr = 0; c->phase = 0; c->acc = 0;
    }
    /* diff: one hunk at a time */
    c = &d->cd[CP_DIFF];
    c->t += sdt;
    if (c->t > DiffHold(c->src % g_ndh)) { c->t = 0; c->src = (c->src + 1) % g_ndh; }
}

static void CodeTag(Dash *d, int m, char *b, int n)
{
    switch (m) {
    case M_ASM: _snprintf(b, n, "PC $%04X", g_as[d->cd[CP_ASM].line].addr); break;
    case M_JS: _snprintf(b, n, "LN %d", (int)d->cd[CP_JS].pos % (JS_N + JS_GAP) + 1); break;
    case M_COBOL: _snprintf(b, n, "JOB%05d", d->hdrNode * 41); break;
    case M_FORTRAN: _snprintf(b, n, "CARD %05d", d->cd[CP_F77].n); break;
    case M_LISP: _snprintf(b, n, "EVAL %d", d->cd[CP_LISP].src + 1); break;
    case M_PASCAL: _snprintf(b, n, "%s", PAS_NAMES[d->cd[CP_PAS].src]); break;
    default: _snprintf(b, n, "HUNK %d/%d", d->cd[CP_DIFF].src % g_ndh + 1, g_ndh); break;
    }
    b[n - 1] = 0;
}
