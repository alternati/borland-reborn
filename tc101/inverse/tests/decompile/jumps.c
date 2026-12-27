/* opts: -ms */
/* Whose jump it is, without -O: loops, ifs and switches one in another (stmtc.c, switch.c). Of no
   program. */
int g;
extern int k(int); extern void h(int);

/* a switch in every place, with every last arm and default */
void sw1(int n) {
    for (;;) { h(0); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: break;
    case 9: h(4); break; } }
}
void sw2(int n) {
    for (;;) { h(0); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4);
    default: break; } }
}
void sw3(int n) {
    for (;;) { h(0); switch (k(n)) { default: break; case 1: h(10); break; case 5: h(20); break;
    case 9: break; } }
}
void sw4(int n) {
    for (;;) { h(0); switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: h(7);
    case 3: h(30); break; case 4: break; } }
}
void sw5(int n) {
    for (;;) { h(0); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4);
    return; default: h(7); break; } }
}
void sw6(int n) {
    for (;;) { h(0); switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30);
    break; case 4: h(4); return; default: break; } }
}
void sw7(int n) {
    for (;;) { h(0); switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4);
    return; } }
}
void sw8(int n) {
    for (;;) { h(0); switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30);
    break; case 4: h(4); return; } }
}
void sw9(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: h(7); case
    9: h(4); break; } h(9); }
}
void sw10(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4);
    continue; default: h(7); break; } h(9); }
}
void sw11(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4);
    default: break; } h(9); }
}
void sw12(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); } h(9);
    }
}
void sw13(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default: break; case
    9: break; } h(9); }
}
void sw14(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: break;
    default: h(7); } h(9); }
}
void sw15(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30);
    break; case 700: h(4); return; default: h(7); break; } h(9); }
}
void sw16(int n) {
    for (;;) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); return;
    default: h(7); } h(9); }
}
void sw17(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { default: h(7); case 1: h(10); break; case
    2: h(20); break; case 3: h(30); break; case 4: h(4); break; } }
}
void sw18(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break;
    case 3: h(30); break; case 4: h(4); default: h(7); } }
}
void sw19(int n) {
    int i; for (i = 0; i < n; i++) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break;
    default: break; case 3: h(30); break; case 4: break; } }
}
void sw20(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: break;
    case 90: h(30); break; case 700: h(4); continue; } }
}
void sw21(int n) {
    while (k(2)) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30);
    break; case 700: break; default: h(7); } }
}
void sw22(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: h(7); break; case
    3: h(30); break; case 4: h(4); continue; } } while (k(3));
}
void sw23(int n) {
    do { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 5: h(20); break; case
    9: h(4); return; } } while (k(3));
}
void sw24(int n) {
    do { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); return; } } while (k(3));
}
void sw25(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); default: break; } } h(9);
}
void sw26(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break;
    case 4: h(4); } } h(9);
}
void sw27(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); return;
    default: h(7); } } h(9);
}
void sw28(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9: h(4); break; }
    } else h(8);
}
void sw29(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); default: h(7); } } else h(8);
}
void sw30(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break;
    case 4: h(4); } } else h(8);
}
void sw31(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; default: break; case
    90: h(30); break; case 700: h(4); return; } } else h(8);
}
void sw32(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); return; } } else h(8);
}
void sw33(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break;
    case 4: h(4); } } else h(8); h(9);
}
void sw34(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break;
    case 4: break; default: h(7); break; } } else h(8); h(9);
}
void sw35(int n) {
    if (n) { switch (k(n)) { default: break; case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: break; } } else h(8); h(9);
}
void sw36(int n) {
    if (n) { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break;
    case 4: h(4); return; default: h(7); break; } } else h(8); h(9);
}
void sw37(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default:
    h(7); break; case 3: h(30); break; case 4: h(4); break; } }
}
void sw38(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default:
    break; case 3: h(30); break; case 4: h(4); break; } }
}
void sw39(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90:
    h(30); break; case 700: break; default: break; } }
}
void sw40(int n) {
    if (n) h(8); else { switch (k(n)) { default: break; case 1: h(10); break; case 2: h(20);
    break; case 3: h(30); break; case 4: h(4); return; } }
}
void sw41(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; case 9:
    h(4); break; default: break; } } h(9);
}
void sw42(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default:
    break; case 3: h(30); break; case 4: h(4); break; } } h(9);
}
void sw43(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90:
    h(30); break; case 700: h(4); break; default: h(7); } } h(9);
}
void sw44(int n) {
    if (n) h(8); else { switch (k(n)) { default: h(7); break; case 1: h(10); break; case 5:
    h(20); break; case 9: h(4); } } h(9);
}
void sw45(int n) {
    if (n) h(8); else { switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default:
    h(7); case 9: break; } } h(9);
}
void sw46(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default:
    break; case 9: h(4); break; } break; case 2: h(6); }
}
void sw47(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { default: h(7); case 1: h(10);
    break; case 2: h(20); break; case 3: h(30); break; case 4: h(4); break; } }
}
void sw48(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { case 1: h(10); break; case 2:
    h(20); break; case 3: h(30); break; case 4: h(4); default: break; } }
}
void sw49(int n) {
    switch (k(5)) { case 1: h(6); break; case 2: switch (k(n)) { default: break; case 1: h(10);
    break; case 2: h(20); break; case 3: h(30); break; case 4: h(4); } }
}
void sw50(int n) {
    switch (k(5)) { case 1: switch (k(n)) { default: h(7); case 1: h(10); break; case 2: h(20);
    break; case 3: h(30); break; case 4: h(4); break; } case 2: h(6); }
}
void sw51(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 5: h(20); break; default:
    h(7); case 9: h(4); break; } case 2: h(6); }
}
void sw52(int n) {
    switch (k(5)) { case 1: switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3:
    h(30); break; case 4: h(4); return; default: h(7); } case 2: h(6); }
}
void sw53(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: break; case 3:
    h(30); break; case 4: h(4); break; }
}
void sw54(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: h(4); break; }
}
void sw55(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 2: h(20); break; case 3: h(30); break; case
    4: h(4); break; }
}
void sw56(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: h(7); break; case
    3: h(30); break; case 4: h(4); }
}
void sw57(int n) {
    h(9); switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break;
    case 700: break; }
}
void sw58(int n) {
    switch (k(n)) { case 1: h(10); break; case 2: h(20); break; default: break; case 3: h(30);
    break; case 4: h(4); break; } h(9);
}
void sw59(int n) {
    switch (k(n)) { case 1: h(10); break; case 50: h(20); break; case 90: h(30); break; case
    700: h(4); break; } h(9);
}
void sw60(int n) {
    switch (k(n)) { default: break; case 1: h(10); break; case 50: h(20); break; case 90: h(30);
    break; case 700: h(4); return; } h(9);
}

/* a jump in each statement, that in another */
void in1(int n) {
    while (k(2)) { do { h(1); break; } while (k(3)); }
}
void in2(int n) {
    while (k(3)) { h(1); continue; }
}
void in3(int n) {
    if (n) { while (k(3)) { h(1); if (k(4)) continue; h(4); } } else h(8);
}
void in4(int n) {
    for (;;) { while (k(3)) { h(1); if (k(4)) continue; h(4); } }
}
void in5(int n) {
    for (h(1); k(3); h(2)) { h(5); if (k(4)) return; else h(4); }
}
void in6(int n) {
    if (n) { do { h(1); if (k(4)) continue; } while (k(3)); } else h(8);
}
void in7(int n) {
    switch (n) { case 1: do { h(1); if (k(4)) h(4); else return; } while (k(3)); break; case 5:
    h(6); break; case 9: h(3); }
}
void in8(int n) {
    for (;;) { for (;;) { h(1); if (k(4)) return; h(4); } }
}
void in9(int n) {
    for (h(1); k(3); h(2)) { h(5); continue; } h(9);
}
void in10(int n) {
    if (n) { do { h(1); return; } while (k(3)); } else h(8); h(9);
}
void in11(int n) {
    switch (n) { case 1: h(6); break; case 5: while (k(3)) { h(1); if (k(4)) break; } }
}
void in12(int n) {
    while (k(3)) { h(1); if (k(4)) return; h(4); } h(9);
}
void in13(int n) {
    for (h(1); k(3); h(2)) { h(5); if (k(4)) h(4); else break; } h(9);
}
void in14(int n) {
    if (n) { while (k(3)) { h(1); if (k(4)) { h(4); return; } h(5); } } else h(8); h(9);
}
void in15(int n) {
    if (n) { if (k(3)) { h(1); if (k(4)) return; } else h(2); } else h(8);
}
void in16(int n) {
    switch (n) { case 1: h(6); break; case 5: for (h(1); k(3); h(2)) { h(5); if (k(4)) h(4);
    else break; } }
}
void in17(int n) {
    if (k(3)) { h(1); if (k(4)) return; } else h(2);
}
void in18(int n) {
    for (;;) { for (;;) { h(1); break; } }
}
void in19(int n) {
    if (n) { do { h(1); if (k(4)) { h(4); return; } h(5); } while (k(3)); } else h(8);
}
void in20(int n) {
    for (;;) { for (;;) { h(1); if (k(4)) return; } h(9); }
}
void in21(int n) {
    if (n) { while (k(3)) { h(1); break; } } h(9);
}
void in22(int n) {
    switch (n) { case 1: h(6); break; case 5: do { h(1); if (k(4)) return; } while (k(3)); }
}
void in23(int n) {
    if (n) { if (k(3)) { h(1); if (k(4)) return; else h(4); } else h(2); } else h(8); h(9);
}
void in24(int n) {
    if (n) { do { h(1); if (k(4)) continue; h(4); } while (k(3)); } else h(8);
}
void in25(int n) {
    if (n) { while (k(3)) { h(1); if (k(4)) return; h(4); } } else h(8); h(9);
}
void in26(int n) {
    for (;;) { for (h(1); k(3); h(2)) { h(5); if (k(4)) return; if (k(5)) break; h(4); } h(9); }
}
void in27(int n) {
    switch (n) { case 1: for (h(1); k(3); h(2)) { h(5); if (k(4)) h(4); else return; } break;
    case 5: h(6); break; case 9: h(3); }
}
void in28(int n) {
    switch (n) { case 1: for (;;) { h(1); if (k(4)) continue; h(4); } break; case 5: h(6);
    break; case 9: h(3); }
}
void in29(int n) {
    if (n) { if (k(3)) h(2); else { h(1); if (k(4)) { h(4); return; } h(5); } } else h(8);
}
void in30(int n) {
    switch (n) { case 1: h(6); break; case 5: do { h(1); if (k(4)) return; else h(4); } while
    (k(3)); }
}
void in31(int n) {
    if (n) { for (;;) { h(1); if (k(4)) return; else h(4); } } else h(8);
}
void in32(int n) {
    while (k(2)) { do { h(1); if (k(4)) return; } while (k(3)); }
}
void in33(int n) {
    for (;;) { h(1); if (k(4)) h(4); else return; }
}
void in34(int n) {
    switch (n) { case 1: h(6); break; case 5: if (k(3)) { h(1); if (k(4)) return; else h(4); }
    else h(2); }
}
void in35(int n) {
    if (k(3)) h(2); else { h(1); if (k(4)) return; else h(4); } h(9);
}
void in36(int n) {
    switch (n) { case 1: h(6); break; case 5: if (k(3)) { h(1); if (k(4)) break; } }
}
void in37(int n) {
    for (;;) { if (k(3)) { h(1); if (k(4)) return; h(4); } else h(2); h(9); }
}
void in38(int n) {
    for (;;) { while (k(3)) { h(1); if (k(4)) return; } h(9); }
}
void in39(int n) {
    switch (n) { case 1: h(6); break; case 5: do { h(1); if (k(4)) break; h(4); } while (k(3));
    }
}
void in40(int n) {
    if (n) { for (h(1); k(3); h(2)) { h(5); if (k(4)) break; } } h(9);
}

/* nests by chance */
void nest1(int n) {
    do { switch (k(6)) { case 1: h(1); break; case 5: h(2); h(3); continue; break; case 9: h(4);
    h(5); } while (k(7) || !n) { h(8); break; } } while (k(9)); h(0);
}
void nest2(int n) {
    switch (k(35)) { case 1: switch (k(12)) { case 1: h(1); h(2); break; default: h(9); h(10);
    break; case 2: h(3); h(4); case 3: h(5); h(6); break; case 4: h(7); h(8); return; break; }
    h(13); if (k(14)) return; break; case 5: for (h(15); k(16); h(17)) { h(18); } h(19); break;
    default: break; case 9: h(20); break; } h(0);
}
void nest3(int n) {
    switch (k(12)) { case 1: h(1); case 50: if (k(3)) { h(2); } if (k(4) || !n) break; case 90:
    do { h(5); if (k(6) && n) continue; } while (k(7)); break; break; case 700: for (h(8); k(9);
    h(10)) { h(11); } break; } h(0);
}
void nest4(int n) {
    while (k(1) || !n) { switch (k(8)) { case 1: h(2); break; case 5: h(3); if (k(4) && n)
    continue; break; case 9: h(5); h(6); if (k(7) || !n) return; } if (k(12) && n) { h(9);
    h(10); if (k(11) || !n) continue; } }
}
void nest5(int n) {
    if (k(12)) { h(1); switch (k(11)) { case 1: h(2); h(3); break; default: h(10); break; case
    2: h(4); return; case 3: h(5); return; break; case 4: h(6); h(7); return; break; } } h(0);
}
void nest6(int n) {
    if (k(13)) { h(1); switch (k(11)) { default: h(10); break; case 1: h(2); if (k(3)) break;
    case 50: h(4); h(5); break; case 90: h(6); break; case 700: h(7); return; break; } if
    (k(12)) return; } h(0);
}
void nest7(int n) {
    switch (k(17)) { case 1: h(1); case 50: if (k(3)) { h(2); } do { h(4); h(5); } while (k(6)
    || !n); case 90: if (k(10)) { h(7); h(8); if (k(9)) return; } else { h(11); h(12); } h(13);
    if (k(14) && n) break; case 700: for (;;) { h(15); } h(16); return; }
}
void nest8(int n) {
    switch (k(26)) { case 1: h(1); switch (k(11)) { case 1: h(2); break; case 2: h(3); h(4); if
    (k(5)) return; break; case 3: h(6); h(7); default: break; case 4: h(8); break; } case 5: if
    (k(14)) { h(12); h(13); } do { h(15); h(16); } while (k(17)); break; case 9: switch (k(25))
    { case 1: h(18); h(19); default: break; case 50: h(20); break; case 90: h(21); break; case
    700: h(22); break; } break; } h(0);
}
void nest9(int n) {
    switch (k(23)) { case 1: switch (k(12)) { case 1: h(1); break; case 50: h(2); if (k(3))
    break; case 90: h(4); h(5); break; case 700: h(6); if (k(7) && n) break; break; default:
    h(8); h(9); } do { h(13); h(14); } while (k(15)); break; case 5: do { h(16); h(17); return;
    } while (k(18) || !n); break; case 9: if (k(22) || !n) { h(19); h(20); if (k(21) || !n)
    return; } break; } h(0);
}
void nest10(int n) {
    for (;;) { switch (k(8)) { case 1: h(1); if (k(2) && n) break; break; case 50: h(3); break;
    case 90: h(4); h(5); if (k(6)) return; case 700: h(7); } switch (k(23)) { default: h(20);
    h(21); if (k(22) || !n) break; break; case 1: h(9); if (k(10)) return; break; case 2: h(11);
    case 3: h(12); h(13); if (k(14) || !n) break; case 4: h(15); h(16); continue; break; } if
    (k(24) || !n) continue; }
}
void nest11(int n) {
    switch (k(21)) { case 1: switch (k(7)) { default: h(5); case 1: h(1); case 5: h(2); h(3);
    break; case 9: h(4); break; } h(8); if (k(9)) return; case 5: if (k(11)) { h(10); } else {
    h(12); h(13); } h(14); break; case 9: for (h(15); k(16); h(17)) { h(18); h(19); } h(20);
    break; } h(0);
}
void nest12(int n) {
    if (k(4) && n) { if (k(3)) { h(1); h(2); return; } } else { switch (k(15)) { case 1: h(5);
    h(6); case 50: h(7); break; case 90: h(8); h(9); break; default: h(11); case 700: h(10); } }
    h(0);
}

/* a value that was stored, and returned */
int kept1(int c) { h(3); return g = c; }
char kept2(char c) { h(3); return ++c; }
int kept3(int c) { while (k(1)) c++; return g = c + g; }
char kept4(char *p) { return *p -= 4; }
void kept5(int c) { if (c) h(3); else g = c + 1; }
void kept6(int c) { switch (c) { case 1: g = 4; break; case 2: g = c + 1; break; } }
int kept7(int c) { if (c) return g = 2; h(1); return g = 5; }
