/* opts: -ml -N */
/* Whose jump it is, without -O: loops, ifs and switches one in another (stmtc.c, switch.c). Of no
   program. */
int g;
extern int k(int); extern void h(int);

/* a switch in every place, with every last arm and default */
void sw1(int n) {
    for (;;) { h(0); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: h(7);
    case 9: h(4); break; } }
}
void sw2(int n) {
    for (;;) { h(0); switch (k(n)) { default: break; case 1: h(10); break; case 50: h(20);
    break; case 90: h(30); break; case 700: break; } }
}
void sw3(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30);
    break; case 700: h(4); break; default: h(7); break; } h(9); }
}
void sw4(int n) {
    for (;;) { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 50: h(20);
    break; case 90: h(30); break; case 700: h(4); break; } h(9); }
}
void sw5(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30);
    break; case 700: h(4); continue; default: h(7); break; } h(9); }
}
void sw6(int n) {
    for (;;) { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 50: h(20);
    break; case 90: h(30); break; case 700: h(4); continue; } h(9); }
}
void sw7(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4);
    continue; default: h(7); } h(9); }
}
void sw8(int n) {
    for (;;) { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 5: h(20); break;
    case 9: h(4); } h(9); }
}
void sw9(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break;
    case 4: h(4); default: break; } h(9); }
}
void sw10(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4);
    default: h(7); } h(9); }
}
void sw11(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: h(7);
    break; case 90: h(30); break; case 700: break; } h(9); }
}
void sw12(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: break; case
    3: h(30); break; case 4: break; } h(9); }
}
void sw13(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break;
    case 4: h(4); return; default: h(7); } h(9); }
}
void sw14(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break;
    default: h(7); case 3: h(30); break; case 4: h(4); continue; } }
}
void sw15(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { default: h(7); break; case 1: h(10); break;
    case 2: h(20); break; case 3: h(30); break; case 4: h(4); } }
}
void sw16(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 50: h(20);
    break; case 90: h(30); break; case 700: h(4); } }
}
void sw17(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 50: h(20);
    break; case 90: h(30); break; case 700: break; default: h(7); break; } }
}
void sw18(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break;
    default: break; case 3: h(30); break; case 4: break; } }
}
void sw19(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break;
    default: h(7); case 3: h(30); break; case 4: break; } }
}
void sw20(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: h(7);
    break; case 3: h(30); break; case 4: h(4); } }
}
void sw21(int n) {
    while (k(2)) { switch (k(n)) { default: break; case 1: h(10); break; case 50: h(20); break;
    case 90: h(30); break; case 700: h(4); } }
}
void sw22(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: h(7);
    case 3: h(30); break; case 4: h(4); } }
}
void sw23(int n) {
    while (k(2)) { switch (k(n)) { default: h(7); case 1: h(10); break; case 50: h(20); break;
    case 90: h(30); break; case 700: h(4); return; } }
}
void sw24(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: h(7); case 3:
    h(30); break; case 4: h(4); break; } } while (k(3));
}
void sw25(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); break; } }
    while (k(3));
}
void sw26(int n) {
    do { switch (k(n)) { default: break; case 1: h(10); break; case 50: h(20); break; case 90:
    h(30); break; case 700: h(4); continue; } } while (k(3));
}
void sw27(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: break; case 3:
    h(30); break; case 4: h(4); continue; } } while (k(3));
}
void sw28(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); continue; default: h(7); } } while (k(3));
}
void sw29(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: break; default: h(7); } } while (k(3));
}
void sw30(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: h(7); case 90:
    h(30); break; case 700: break; } } while (k(3));
}
void sw31(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: h(7); case 90:
    h(30); break; case 700: h(4); return; } } while (k(3));
}
void sw32(int n) {
    if (n) { switch (k(n)) { default: break; case 1: h(10); break; case 5: h(20); break; case 9:
    h(4); break; } } h(9);
}
void sw33(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); break; }
    } h(9);
}
void sw34(int n) {
    if (n) { switch (k(n)) { default: h(7); case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: h(4); break; } } else h(8);
}
void sw35(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: break; case
    90: h(30); break; case 700: break; } } else h(8);
}
void sw36(int n) {
    if (n) { switch (k(n)) { default: break; case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: h(4); return; } } else h(8);
}
void sw37(int n) {
    if (n) { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 5: h(20); break;
    case 9: h(4); break; } } else h(8); h(9);
}
void sw38(int n) {
    if (n) h(8); else { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 50:
    h(20); break; case 90: h(30); break; case 700: h(4); return; } }
}
void sw39(int n) {
    if (n) h(8); else { switch (k(n)) { default: break; case 1: h(10); break; case 50: h(20);
    break; case 90: h(30); break; case 700: h(4); break; } } h(9);
}
void sw40(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default:
    break; case 90: h(30); break; case 700: h(4); } } h(9);
}
void sw41(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90:
    h(30); break; case 700: h(4); default: h(7); } } h(9);
}
void sw42(int n) {
    switch (k(5)) { case 1: switch (k(n)) { default: break; case 1: h(10); break; case 2: h(20);
    break; case 3: h(30); break; case 4: h(4); } break; case 2: h(6); }
}
void sw43(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: h(4); default: h(7); } break; case 2: h(6); }
}
void sw44(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: break; default: h(7); break; } break; case 2: h(6); }
}
void sw45(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 50: h(20); break;
    default: break; case 90: h(30); break; case 700: h(4); return; } break; case 2: h(6); }
}
void sw46(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { case 1: h(10); break; case 5:
    h(20); break; default: h(7); case 9: h(4); break; } }
}
void sw47(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { default: break; case 1: h(10);
    break; case 5: h(20); break; case 9: h(4); } }
}
void sw48(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { default: break; case 1: h(10);
    break; case 2: h(20); break; case 3: h(30); break; case 4: h(4); } }
}
void sw49(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { case 1: h(10); break; case 5:
    h(20); break; case 9: break; default: h(7); } }
}
void sw50(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { case 1: h(10); break; case 50:
    h(20); break; case 90: h(30); break; case 700: h(4); return; default: break; } }
}
void sw51(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: break; default: h(7); } case 2: h(6); }
}
void sw52(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); break;
    default: break; }
}
void sw53(int n) {
    h(9); switch (k(n)) { default: break; case 1: h(10); break; case 5: h(20); break; case 9:
    h(4); break; }
}
void sw54(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); default: h(7); break; }
}
void sw55(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: h(7); break;
    case 90: h(30); break; case 700: h(4); }
}
void sw56(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: h(7); case 9:
    break; }
}
void sw57(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: h(7); case 3:
    h(30); break; case 4: h(4); return; }
}
void sw58(int n) {
    switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: break; case 9: h(4);
    break; } h(9);
}
void sw59(int n) {
    switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); default: break; }
    h(9);
}
void sw60(int n) {
    switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: h(7); break; case 3:
    h(30); break; case 4: h(4); return; } h(9);
}

/* a jump in each statement, that in another */
void in1(int n) {
    if (n) { for (h(1); k(3); h(2)) { h(5); continue; } } else h(8);
}
void in2(int n) {
    for (;;) { h(1); if (k(4)) return; if (k(5)) break; h(4); } h(9);
}
void in3(int n) {
    if (n) { for (h(1); k(3); h(2)) { h(5); if (k(4)) return; else h(4); } } else h(8);
}
void in4(int n) {
    while (k(2)) { if (k(3)) h(2); else { h(1); if (k(4)) { h(4); return; } h(5); } }
}
void in5(int n) {
    while (k(2)) { if (k(3)) { h(1); if (k(4)) return; h(4); } else h(2); }
}
void in6(int n) {
    while (k(2)) { do { h(1); continue; } while (k(3)); }
}
void in7(int n) {
    while (k(2)) { do { h(1); if (k(4)) return; if (k(5)) break; h(4); } while (k(3)); }
}
void in8(int n) {
    switch (n) { case 1: h(6); break; case 5: for (;;) { h(1); if (k(4)) h(4); else return; } }
}
void in9(int n) {
    for (;;) { if (k(3)) h(2); else { h(1); if (k(4)) { h(4); break; } h(5); } }
}
void in10(int n) {
    switch (n) { case 1: h(6); break; case 5: if (k(3)) h(2); else { h(1); if (k(4)) return;
    h(4); } }
}
void in11(int n) {
    for (;;) { if (k(3)) h(2); else { h(1); continue; } }
}
void in12(int n) {
    if (n) { for (;;) { h(1); if (k(4)) continue; h(4); } } else h(8);
}
void in13(int n) {
    if (k(3)) { h(1); return; } else h(2);
}
void in14(int n) {
    for (;;) { do { h(1); if (k(4)) continue; h(4); } while (k(3)); h(9); }
}
void in15(int n) {
    for (;;) { if (k(3)) { h(1); if (k(4)) h(4); else return; } else h(2); h(9); }
}
void in16(int n) {
    for (;;) { if (k(3)) h(2); else { h(1); if (k(4)) return; if (k(5)) break; h(4); } }
}
void in17(int n) {
    switch (n) { case 1: for (;;) { h(1); return; } break; case 5: h(6); break; case 9: h(3); }
}
void in18(int n) {
    for (;;) { if (k(3)) h(2); else { h(1); break; } h(9); }
}
void in19(int n) {
    if (n) { while (k(3)) { h(1); break; } } else h(8);
}
void in20(int n) {
    switch (n) { case 1: if (k(3)) { h(1); break; } else h(2); break; case 5: h(6); break; case
    9: h(3); }
}
void in21(int n) {
    if (n) { while (k(3)) { h(1); if (k(4)) return; } } else h(8);
}
void in22(int n) {
    if (n) { for (;;) { h(1); continue; } } h(9);
}
void in23(int n) {
    switch (n) { case 1: for (h(1); k(3); h(2)) { h(5); if (k(4)) { h(4); return; } h(5); }
    break; case 5: h(6); break; case 9: h(3); }
}
void in24(int n) {
    for (;;) { for (h(1); k(3); h(2)) { h(5); if (k(4)) { h(4); return; } h(5); } }
}
void in25(int n) {
    if (n) { if (k(3)) h(2); else { h(1); if (k(4)) h(4); else return; } } h(9);
}
void in26(int n) {
    switch (n) { case 1: if (k(3)) { h(1); if (k(4)) h(4); else break; } break; case 5: h(6);
    break; case 9: h(3); }
}
void in27(int n) {
    for (;;) { while (k(3)) { h(1); if (k(4)) { h(4); break; } h(5); } h(9); }
}
void in28(int n) {
    for (h(1); k(3); h(2)) { h(5); if (k(4)) continue; } h(9);
}
void in29(int n) {
    if (k(3)) { h(1); if (k(4)) return; else h(4); } else h(2); h(9);
}
void in30(int n) {
    switch (n) { case 1: do { h(1); if (k(4)) return; } while (k(3)); break; case 5: h(6);
    break; case 9: h(3); }
}
void in31(int n) {
    for (h(1); k(3); h(2)) { h(5); if (k(4)) continue; h(4); }
}
void in32(int n) {
    for (h(1); k(3); h(2)) { h(5); if (k(4)) h(4); else return; } h(9);
}
void in33(int n) {
    if (k(3)) { h(1); if (k(4)) { h(4); return; } h(5); }
}
void in34(int n) {
    for (;;) { do { h(1); break; } while (k(3)); }
}
void in35(int n) {
    for (;;) { for (h(1); k(3); h(2)) { h(5); if (k(4)) break; h(4); } }
}
void in36(int n) {
    switch (n) { case 1: h(6); break; case 5: for (h(1); k(3); h(2)) { h(5); if (k(4)) continue;
    h(4); } }
}
void in37(int n) {
    for (;;) { for (h(1); k(3); h(2)) { h(5); if (k(4)) { h(4); return; } h(5); } h(9); }
}
void in38(int n) {
    for (;;) { do { h(1); if (k(4)) break; h(4); } while (k(3)); }
}
void in39(int n) {
    for (;;) { if (k(3)) h(2); else { h(1); if (k(4)) h(4); else return; } h(9); }
}
void in40(int n) {
    for (;;) { if (k(3)) { h(1); if (k(4)) { h(4); return; } h(5); } else h(2); h(9); }
}

/* nests by chance */
void nest1(int n) {
    switch (k(16)) { case 1: h(1); h(2); if (k(3)) return; break; case 50: for (h(4); k(5);
    h(6)) { h(7); h(8); continue; } if (k(9) && n) break; break; case 90: while (k(10)) { h(11);
    h(12); break; } if (k(14)) { h(13); return; } break; case 700: h(15); break; }
}
void nest2(int n) {
    if (k(6)) { for (h(1); k(2); h(3)) { h(4); h(5); } } else { if (k(8)) { h(7); } switch
    (k(16)) { case 1: h(9); case 2: h(10); h(11); if (k(12) && n) return; case 3: h(13); h(14);
    case 4: h(15); break; break; } if (k(17)) return; }
}
void nest3(int n) {
    do { switch (k(7)) { case 1: h(1); case 50: h(2); h(3); case 90: h(4); break; break; case
    700: h(5); h(6); break; } if (k(8) || !n) continue; } while (k(9));
}
void nest4(int n) {
    do { switch (k(10)) { default: h(8); h(9); break; case 1: h(1); break; case 50: h(2); break;
    case 90: h(3); h(4); break; case 700: h(5); return; break; } while (k(11)) { h(12); }
    continue; } while (k(13));
}
void nest5(int n) {
    switch (k(22)) { case 1: h(1); break; case 2: h(2); if (k(3) && n) break; case 3: h(4);
    break; case 4: h(5); break; default: if (k(12)) { h(10); if (k(11) || !n) break; } switch
    (k(21)) { case 1: h(13); h(14); default: break; case 5: h(15); case 9: h(16); h(17); }
    break; }
}
void nest6(int n) {
    if (k(16)) { do { h(1); h(2); if (k(3)) break; } while (k(4)); switch (k(15)) { case 1:
    h(5); h(6); case 2: h(7); h(8); break; default: h(12); case 3: h(9); h(10); case 4: h(11);
    break; } } else { for (;;) { h(17); continue; } if (k(18)) return; } h(0);
}
void nest7(int n) {
    switch (k(20)) { case 1: h(1); switch (k(6)) { case 2: h(2); h(3); break; case 7: h(4);
    h(5); } break; case 2: h(7); break; case 3: if (k(10)) { h(8); h(9); break; } else { h(11);
    if (k(12)) return; } break; case 4: while (k(13)) { h(14); if (k(15)) break; } if (k(18) ||
    !n) { h(16); h(17); } else { h(19); } } h(0);
}
void nest8(int n) {
    switch (k(21)) { case 1: h(1); for (;;) { h(2); h(3); } case 2: h(4); h(5); if (k(6)) break;
    default: break; case 3: if (k(9)) { h(7); if (k(8)) return; } h(10); case 4: h(11); break; }
}
void nest9(int n) {
    for (h(1); k(2); h(3)) { switch (k(15)) { default: break; case 1: h(4); break; case 50:
    h(5); h(6); break; case 90: h(7); h(8); case 700: h(9); h(10); break; } switch (k(24)) {
    default: h(22); case 1: h(16); break; case 2: h(17); break; case 3: h(18); if (k(19)) break;
    case 4: h(20); h(21); break; } } h(0);
}
void nest10(int n) {
    switch (k(35)) { case 1: h(1); if (k(3)) { h(2); } else { h(4); h(5); } break; break;
    default: do { h(32); h(33); } while (k(34)); break; case 50: if (k(8)) { h(6); h(7); } else
    { h(9); if (k(10)) break; } break; case 90: if (k(12)) { h(11); } else { h(13); if (k(14) ||
    !n) break; } while (k(15) || !n) { h(16); h(17); } return; break; case 700: h(18); } h(0);
}
void nest11(int n) {
    switch (k(32)) { case 1: h(1); for (;;) { h(2); h(3); continue; } break; case 2: while
    (k(4)) { h(5); } break; case 3: h(6); break; case 4: while (k(7) || !n) { h(8); } break;
    default: for (h(9); k(10); h(11)) { h(12); h(13); } if (k(16)) { h(14); h(15); return; }
    else { h(17); h(18); break; } } h(0);
}
void nest12(int n) {
    switch (k(26)) { case 1: h(1); case 50: h(2); if (k(5) || !n) { h(3); h(4); } else { h(6); }
    break; break; case 90: do { h(7); continue; } while (k(8)); case 700: for (h(9); k(10);
    h(11)) { h(12); } while (k(13) || !n) { h(14); } break; default: break; }
}

/* a value that was stored, and returned */
int kept1(int c) { h(3); return g = c; }
char kept2(char c) { h(3); return ++c; }
int kept3(int c) { while (k(1)) c++; return g = c + g; }
char kept4(char *p) { return *p -= 4; }
void kept5(int c) { if (c) h(3); else g = c + 1; }
void kept6(int c) { switch (c) { case 1: g = 4; break; case 2: g = c + 1; break; } }
int kept7(int c) { if (c) return g = 2; h(1); return g = 5; }
