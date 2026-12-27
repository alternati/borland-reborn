/* opts: -mc -G */
/* Whose jump it is, without -O: loops, ifs and switches one in another (stmtc.c, switch.c). Of no
   program. */
int g;
extern int k(int); extern void h(int);

/* a switch in every place, with every last arm and default */
void sw1(int n) {
    for (;;) { h(0); switch (k(n)) { default: break; case 1: h(10); break; case 5: h(20); break;
    case 9: h(4); break; } }
}
void sw2(int n) {
    for (;;) { h(0); switch (k(n)) { default: h(7); case 1: h(10); break; case 5: h(20); break;
    case 9: h(4); continue; } }
}
void sw3(int n) {
    for (;;) { h(0); switch (k(n)) { default: h(7); case 1: h(10); break; case 2: h(20); break;
    case 3: h(30); break; case 4: h(4); } }
}
void sw4(int n) {
    for (;;) { h(0); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4);
    return; default: h(7); } }
}
void sw5(int n) {
    for (;;) { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 50: h(20);
    break; case 90: h(30); break; case 700: h(4); continue; } h(9); }
}
void sw6(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: h(7); break;
    case 9: break; } h(9); }
}
void sw7(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break;
    case 3: h(30); break; case 4: h(4); break; default: break; } }
}
void sw8(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 50: h(20);
    break; case 90: h(30); break; case 700: h(4); continue; default: h(7); break; } }
}
void sw9(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 50: h(20);
    break; default: break; case 90: h(30); break; case 700: h(4); continue; } }
}
void sw10(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { default: break; case 1: h(10); break; case
    5: h(20); break; case 9: h(4); } }
}
void sw11(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break;
    default: h(7); case 3: h(30); break; case 4: h(4); } }
}
void sw12(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break;
    default: h(7); break; case 9: break; } }
}
void sw13(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break;
    default: h(7); case 9: break; } }
}
void sw14(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: h(7);
    break; case 90: h(30); break; case 700: h(4); break; } }
}
void sw15(int n) {
    while (k(2)) { switch (k(n)) { default: break; case 1: h(10); break; case 5: h(20); break;
    case 9: h(4); break; } }
}
void sw16(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: break;
    case 9: h(4); break; } }
}
void sw17(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: h(7);
    case 3: h(30); break; case 4: h(4); break; } }
}
void sw18(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30);
    break; case 700: h(4); continue; default: h(7); break; } }
}
void sw19(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30);
    break; case 4: h(4); continue; default: h(7); } }
}
void sw20(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30);
    break; case 700: h(4); } }
}
void sw21(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: h(7); case 90:
    h(30); break; case 700: break; } } while (k(3));
}
void sw22(int n) {
    do { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 2: h(20); break; case
    3: h(30); break; case 4: h(4); return; } } while (k(3));
}
void sw23(int n) {
    if (n) { switch (k(n)) { default: break; case 1: h(10); break; case 50: h(20); break; case
    90: h(30); break; case 700: h(4); return; } } h(9);
}
void sw24(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); return; } } h(9);
}
void sw25(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: h(7); break;
    case 90: h(30); break; case 700: h(4); break; } } else h(8);
}
void sw26(int n) {
    if (n) { switch (k(n)) { default: break; case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: h(4); break; } } else h(8);
}
void sw27(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); break;
    default: h(7); } } else h(8);
}
void sw28(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); default: break; } } else h(8);
}
void sw29(int n) {
    if (n) { switch (k(n)) { default: break; case 1: h(10); break; case 50: h(20); break; case
    90: h(30); break; case 700: break; } } else h(8);
}
void sw30(int n) {
    if (n) { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 2: h(20); break;
    case 3: h(30); break; case 4: h(4); return; } } else h(8);
}
void sw31(int n) {
    if (n) { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 5: h(20); break;
    case 9: h(4); break; } } else h(8); h(9);
}
void sw32(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break;
    case 4: break; } } else h(8); h(9);
}
void sw33(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); return; default: break; } } else h(8); h(9);
}
void sw34(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); return;
    default: h(7); } } else h(8); h(9);
}
void sw35(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: h(4); break; } }
}
void sw36(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: h(4); default: h(7); } }
}
void sw37(int n) {
    if (n) h(8); else { switch (k(n)) { default: h(7); case 1: h(10); break; case 5: h(20);
    break; case 9: h(4); } }
}
void sw38(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default:
    break; case 9: h(4); return; } }
}
void sw39(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: h(4); break; default: break; } } h(9);
}
void sw40(int n) {
    if (n) h(8); else { switch (k(n)) { default: h(7); case 1: h(10); break; case 5: h(20);
    break; case 9: h(4); break; } } h(9);
}
void sw41(int n) {
    if (n) h(8); else { switch (k(n)) { default: break; case 1: h(10); break; case 2: h(20);
    break; case 3: h(30); break; case 4: break; } } h(9);
}
void sw42(int n) {
    switch (k(5)) { case 1: switch (k(n)) { default: h(7); case 1: h(10); break; case 5: h(20);
    break; case 9: h(4); break; } break; case 2: h(6); }
}
void sw43(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default:
    break; case 9: break; } break; case 2: h(6); }
}
void sw44(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 50: h(20); break;
    default: h(7); case 90: h(30); break; case 700: break; } break; case 2: h(6); }
}
void sw45(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case
    90: h(30); break; case 700: h(4); return; default: break; } break; case 2: h(6); }
}
void sw46(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { case 1: h(10); break; case 5:
    h(20); break; case 9: h(4); break; default: h(7); } }
}
void sw47(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { case 1: h(10); break; case 2:
    h(20); break; default: break; case 3: h(30); break; case 4: h(4); } }
}
void sw48(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { case 1: h(10); break; case 5:
    h(20); break; default: h(7); break; case 9: break; } }
}
void sw49(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { case 1: h(10); break; case 50:
    h(20); break; default: h(7); break; case 90: h(30); break; case 700: break; } }
}
void sw50(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9:
    h(4); break; default: h(7); break; } case 2: h(6); }
}
void sw51(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default:
    break; case 3: h(30); break; case 4: h(4); break; } case 2: h(6); }
}
void sw52(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default:
    h(7); case 9: h(4); break; } case 2: h(6); }
}
void sw53(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: h(7); break; case
    9: h(4); break; }
}
void sw54(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break; case
    4: h(4); default: h(7); break; }
}
void sw55(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: break; default:
    h(7); break; }
}
void sw56(int n) {
    h(9); switch (k(n)) { default: h(7); break; case 1: h(10); break; case 50: h(20); break;
    case 90: h(30); break; case 700: break; }
}
void sw57(int n) {
    h(9); switch (k(n)) { default: break; case 1: h(10); break; case 50: h(20); break; case 90:
    h(30); break; case 700: h(4); return; }
}
void sw58(int n) {
    switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: h(7); case 9: h(4);
    break; } h(9);
}
void sw59(int n) {
    switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break; case
    700: h(4); } h(9);
}
void sw60(int n) {
    switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: break; } h(9);
}

/* a jump in each statement, that in another */
void in1(int n) {
    if (n) { if (k(3)) h(2); else { h(1); if (k(4)) { h(4); return; } h(5); } } else h(8); h(9);
}
void in2(int n) {
    switch (n) { case 1: h(6); break; case 5: if (k(3)) { h(1); if (k(4)) return; h(4); } }
}
void in3(int n) {
    switch (n) { case 1: while (k(3)) { h(1); if (k(4)) return; else h(4); } break; case 5:
    h(6); break; case 9: h(3); }
}
void in4(int n) {
    switch (n) { case 1: if (k(3)) { h(1); if (k(4)) return; } else h(2); break; case 5: h(6);
    break; case 9: h(3); }
}
void in5(int n) {
    switch (n) { case 1: h(6); break; case 5: do { h(1); if (k(4)) return; h(4); } while (k(3));
    }
}
void in6(int n) {
    switch (n) { case 1: h(6); break; case 5: while (k(3)) { h(1); if (k(4)) { h(4); return; }
    h(5); } }
}
void in7(int n) {
    do { h(1); if (k(4)) break; } while (k(3)); h(9);
}
void in8(int n) {
    for (;;) { if (k(3)) h(2); else { h(1); break; } }
}
void in9(int n) {
    do { h(1); if (k(4)) return; } while (k(3)); h(9);
}
void in10(int n) {
    if (n) { if (k(3)) { h(1); if (k(4)) return; else h(4); } else h(2); } else h(8);
}
void in11(int n) {
    if (n) { if (k(3)) { h(1); if (k(4)) return; } else h(2); } h(9);
}
void in12(int n) {
    if (k(3)) { h(1); if (k(4)) return; }
}
void in13(int n) {
    switch (n) { case 1: h(6); break; case 5: if (k(3)) { h(1); if (k(4)) return; else h(4); } }
}
void in14(int n) {
    if (n) { for (h(1); k(3); h(2)) { h(5); return; } } else h(8); h(9);
}
void in15(int n) {
    switch (n) { case 1: h(6); break; case 5: do { h(1); if (k(4)) { h(4); return; } h(5); }
    while (k(3)); }
}
void in16(int n) {
    while (k(2)) { if (k(3)) { h(1); if (k(4)) { h(4); return; } h(5); } else h(2); }
}
void in17(int n) {
    for (;;) { for (;;) { h(1); if (k(4)) return; if (k(5)) break; h(4); } h(9); }
}
void in18(int n) {
    switch (n) { case 1: h(6); break; case 5: if (k(3)) h(2); else { h(1); if (k(4)) break; } }
}
void in19(int n) {
    if (n) { do { h(1); continue; } while (k(3)); } h(9);
}
void in20(int n) {
    do { h(1); if (k(4)) break; h(4); } while (k(3)); h(9);
}
void in21(int n) {
    while (k(2)) { for (;;) { h(1); if (k(4)) return; else h(4); } }
}
void in22(int n) {
    if (n) { for (h(1); k(3); h(2)) { h(5); return; } } h(9);
}
void in23(int n) {
    switch (n) { case 1: h(6); break; case 5: if (k(3)) h(2); else { h(1); if (k(4)) return;
    else h(4); } }
}
void in24(int n) {
    if (n) { for (h(1); k(3); h(2)) { h(5); if (k(4)) { h(4); break; } h(5); } } else h(8);
    h(9);
}
void in25(int n) {
    for (h(1); k(3); h(2)) { h(5); if (k(4)) return; }
}
void in26(int n) {
    switch (n) { case 1: h(6); break; case 5: for (h(1); k(3); h(2)) { h(5); return; } }
}
void in27(int n) {
    if (n) { do { h(1); if (k(4)) return; h(4); } while (k(3)); } h(9);
}
void in28(int n) {
    for (h(1); k(3); h(2)) { h(5); if (k(4)) h(4); else break; }
}
void in29(int n) {
    switch (n) { case 1: while (k(3)) { h(1); if (k(4)) break; } break; case 5: h(6); break;
    case 9: h(3); }
}
void in30(int n) {
    do { h(1); continue; } while (k(3)); h(9);
}
void in31(int n) {
    for (;;) { if (k(3)) { h(1); if (k(4)) return; h(4); } else h(2); h(9); }
}
void in32(int n) {
    while (k(2)) { while (k(3)) { h(1); if (k(4)) h(4); else break; } }
}
void in33(int n) {
    switch (n) { case 1: if (k(3)) h(2); else { h(1); if (k(4)) { h(4); break; } h(5); } break;
    case 5: h(6); break; case 9: h(3); }
}
void in34(int n) {
    for (;;) { while (k(3)) { h(1); if (k(4)) return; } }
}
void in35(int n) {
    if (n) { while (k(3)) { h(1); if (k(4)) return; if (k(5)) break; h(4); } } else h(8);
}
void in36(int n) {
    for (;;) { for (;;) { h(1); if (k(4)) continue; } h(9); }
}
void in37(int n) {
    if (n) { do { h(1); if (k(4)) break; } while (k(3)); } else h(8);
}
void in38(int n) {
    switch (n) { case 1: for (;;) { h(1); if (k(4)) return; if (k(5)) break; h(4); } break; case
    5: h(6); break; case 9: h(3); }
}
void in39(int n) {
    if (n) { if (k(3)) h(2); else { h(1); if (k(4)) return; } } h(9);
}
void in40(int n) {
    if (n) { for (h(1); k(3); h(2)) { h(5); if (k(4)) break; h(4); } } else h(8); h(9);
}

/* nests by chance */
void nest1(int n) {
    switch (k(17)) { case 2: if (k(2)) { h(1); break; } else { h(3); h(4); if (k(5) && n)
    return; } if (k(6) && n) break; default: h(15); if (k(16) && n) break; break; case 7: if
    (k(8) && n) { h(7); } while (k(9)) { h(10); h(11); } if (k(12) && n) return; } h(0);
}
void nest2(int n) {
    switch (k(25)) { case 1: if (k(3)) { h(1); h(2); } else { h(4); h(5); return; } h(6); break;
    case 2: if (k(10)) { h(7); h(8); if (k(9)) break; } switch (k(19)) { default: h(15); h(16);
    case 2: h(11); case 7: h(12); h(13); if (k(14)) return; break; } return; case 3: if (k(21))
    { h(20); } break; break; case 4: if (k(24) && n) { h(22); h(23); } break; }
}
void nest3(int n) {
    if (k(16) && n) { switch (k(12)) { case 1: h(1); h(2); break; case 2: h(3); h(4); return;
    break; case 3: h(5); h(6); case 4: h(7); h(8); default: h(11); break; } if (k(15)) { h(13);
    h(14); } return; } else { while (k(17) || !n) { h(18); h(19); } }
}
void nest4(int n) {
    for (;;) { switch (k(13)) { case 1: h(1); h(2); default: h(11); h(12); break; break; case
    50: h(3); h(4); break; case 90: h(5); h(6); break; case 700: h(7); h(8); } h(14); }
}
void nest5(int n) {
    for (h(1); k(2); h(3)) { if (k(6)) { h(4); h(5); return; } switch (k(16)) { default: h(14);
    if (k(15)) break; break; case 1: h(7); break; case 5: h(8); h(9); case 9: h(10); h(11);
    break; } }
}
void nest6(int n) {
    switch (k(32)) { default: break; case 1: h(1); break; case 2: h(2); break; case 3: if (k(5)
    && n) { h(3); h(4); } else { h(6); h(7); } if (k(8)) break; break; case 4: if (k(10) && n) {
    h(9); break; } else { h(11); } while (k(12)) { h(13); } if (k(14)) break; }
}
void nest7(int n) {
    switch (k(10)) { case 1: h(1); break; case 50: do { h(2); } while (k(3)); case 90: h(4);
    return; case 700: while (k(5)) { h(6); } if (k(9)) { h(7); if (k(8)) break; } break; } h(0);
}
void nest8(int n) {
    if (k(14)) { switch (k(13)) { case 1: h(1); h(2); default: h(11); h(12); break; case 50:
    h(3); h(4); break; case 90: h(5); h(6); break; case 700: h(7); h(8); break; } }
}
void nest9(int n) {
    while (k(1)) { while (k(2) || !n) { h(3); h(4); } switch (k(15)) { default: break; case 1:
    h(5); h(6); return; break; case 50: h(7); if (k(8)) continue; break; case 90: h(9); h(10);
    return; case 700: h(11); } if (k(16)) continue; }
}
void nest10(int n) {
    if (k(10)) { if (k(2) || !n) { h(1); return; } switch (k(9)) { case 2: h(3); break; case 7:
    h(4); break; default: h(7); if (k(8)) break; break; } } else { h(11); if (k(13)) { h(12); }
    }
}
void nest11(int n) {
    for (;;) { switch (k(7)) { case 1: h(1); return; break; case 5: h(2); h(3); case 9: h(4);
    h(5); if (k(6)) break; break; } while (k(8)) { h(9); break; } }
}
void nest12(int n) {
    switch (k(31)) { case 2: switch (k(11)) { default: h(9); case 1: h(1); h(2); case 2: h(3);
    h(4); case 3: h(5); h(6); case 4: h(7); h(8); return; } if (k(14)) { h(12); h(13); } break;
    case 7: while (k(15)) { h(16); } for (;;) { h(17); h(18); } break; default: break; } h(0);
}

/* a value that was stored, and returned */
int kept1(int c) { h(3); return g = c; }
char kept2(char c) { h(3); return ++c; }
int kept3(int c) { while (k(1)) c++; return g = c + g; }
char kept4(char *p) { return *p -= 4; }
void kept5(int c) { if (c) h(3); else g = c + 1; }
void kept6(int c) { switch (c) { case 1: g = 4; break; case 2: g = c + 1; break; } }
int kept7(int c) { if (c) return g = 2; h(1); return g = 5; }
