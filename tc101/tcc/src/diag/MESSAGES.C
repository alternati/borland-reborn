/* target: ovr092_C71MSG */
/* opts: -mm -zCCO026_TEXT -zECO026_TEXT -zFCODE -a */
/* Role: diagnostic message table. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: the text of every compiler message, as one data block that is linked as its
   own overlay segment (the far data goes to segment CO026_TEXT, class CODE, by the -z
   options above) and loaded
   only when a message is printed (BCC_MESSAGE_TEXT, seg004).
   Layout of the block (struct diagnostic_message_payload, 12474 bytes in all):
   - offsets[369]: one word per message number 0..368, the offset of the text from the
     start of the block. The names of the numbers are the MSG_* constants of MSG.H.
     A 0 entry is a number TCC does not use (21 of them). Several numbers share one text
     (the same message_NNN appears twice), and number 181 points 15 bytes into
     message_159, reusing the tail of that string.
   - message_000 .. message_336: the 337 distinct texts, 0-terminated, as printf formats
     (%s for names, %d and %ld for numbers). Each array is sized to its string so the
     layout, and so every offset, comes out as in the original.
   Ranges by number: 0 is "Noerror"; 1..8 are fatal (REPORT_DIAGNOSTIC_AT in DIAG.C sends
   them to REPORT_FATAL); 9..300 are errors; 301..309 are unused; 310..368 are warnings. The
   typedef payload_size_must_be_12474 fails to compile if the size ever changes.
   The message_NNN numbers count the strings in order; they are not message numbers. */
/* 1.01: carried from bc20/bcc's diag/MESSAGES.C (ovr095_C71MSG), which the carry survey
   did not pair (TCC.EXE's ovr092 has no code). TCC.EXE's ovr092 is the same kind of block
   with 369 numbers, 337 strings and 12474 bytes (2.0: 393, 357, 13406); the strings and
   the offset table were written from ovr092's bytes (MSG.H's numbers, tools/msgtable.py).
   Against 2.0: no "Compiler table limit exceeded" (2.0's 9, so 2.0's 10..301 are 9..300
   here); none of 2.0's 302..319 ("Stack overflow", the inline-assembler operand errors,
   huge/far/near class bases, Windows models, local classes, DDVT dispatch) and none of its
   unused 320..323 (so 2.0's 324..391 are 301..368); no 392 "Array variable '%s' is near";
   327 reads "Obsolete syntax, use :: instead" (2.0's 350 has a semicolon). The number
   pointing into another string is 181 into message_159 (2.0: 182 into message_160). */
#include <stddef.h>
/* Loader resource: relative WORD offsets followed by literal NUL strings.
 * Zero entries remain offset zero; entry 181 deliberately shares a suffix. */
struct diagnostic_message_payload {
    unsigned int offsets[369];
    char message_000[8];
    char message_001[28];
    char message_002[28];
    char message_003[31];
    char message_004[31];
    char message_005[34];
    char message_006[14];
    char message_007[26];
    char message_008[20];
    char message_009[25];
    char message_010[42];
    char message_011[21];
    char message_012[33];
    char message_013[29];
    char message_014[28];
    char message_015[33];
    char message_016[42];
    char message_017[20];
    char message_018[23];
    char message_019[20];
    char message_020[29];
    char message_021[24];
    char message_022[25];
    char message_023[19];
    char message_024[30];
    char message_025[24];
    char message_026[25];
    char message_027[28];
    char message_028[29];
    char message_029[29];
    char message_030[22];
    char message_031[37];
    char message_032[37];
    char message_033[21];
    char message_034[40];
    char message_035[30];
    char message_036[25];
    char message_037[25];
    char message_038[26];
    char message_039[18];
    char message_040[53];
    char message_041[57];
    char message_042[18];
    char message_043[31];
    char message_044[27];
    char message_045[35];
    char message_046[30];
    char message_047[19];
    char message_048[27];
    char message_049[29];
    char message_050[34];
    char message_051[27];
    char message_052[28];
    char message_053[30];
    char message_054[23];
    char message_055[33];
    char message_056[20];
    char message_057[28];
    char message_058[16];
    char message_059[35];
    char message_060[23];
    char message_061[23];
    char message_062[23];
    char message_063[39];
    char message_064[26];
    char message_065[25];
    char message_066[24];
    char message_067[19];
    char message_068[22];
    char message_069[28];
    char message_070[20];
    char message_071[24];
    char message_072[27];
    char message_073[20];
    char message_074[47];
    char message_075[48];
    char message_076[31];
    char message_077[32];
    char message_078[36];
    char message_079[25];
    char message_080[28];
    char message_081[28];
    char message_082[47];
    char message_083[42];
    char message_084[25];
    char message_085[27];
    char message_086[37];
    char message_087[22];
    char message_088[24];
    char message_089[25];
    char message_090[31];
    char message_091[24];
    char message_092[30];
    char message_093[51];
    char message_094[32];
    char message_095[39];
    char message_096[42];
    char message_097[39];
    char message_098[50];
    char message_099[50];
    char message_100[37];
    char message_101[44];
    char message_102[27];
    char message_103[50];
    char message_104[40];
    char message_105[42];
    char message_106[16];
    char message_107[53];
    char message_108[30];
    char message_109[19];
    char message_110[52];
    char message_111[52];
    char message_112[19];
    char message_113[35];
    char message_114[30];
    char message_115[22];
    char message_116[51];
    char message_117[33];
    char message_118[42];
    char message_119[51];
    char message_120[15];
    char message_121[35];
    char message_122[52];
    char message_123[43];
    char message_124[46];
    char message_125[44];
    char message_126[49];
    char message_127[51];
    char message_128[38];
    char message_129[33];
    char message_130[38];
    char message_131[44];
    char message_132[36];
    char message_133[25];
    char message_134[52];
    char message_135[59];
    char message_136[50];
    char message_137[40];
    char message_138[40];
    char message_139[41];
    char message_140[65];
    char message_141[53];
    char message_142[24];
    char message_143[51];
    char message_144[44];
    char message_145[47];
    char message_146[47];
    char message_147[49];
    char message_148[23];
    char message_149[42];
    char message_150[20];
    char message_151[41];
    char message_152[31];
    char message_153[36];
    char message_154[62];
    char message_155[32];
    char message_156[52];
    char message_157[46];
    char message_158[46];
    char message_159[38];
    char message_160[17];
    char message_161[23];
    char message_162[44];
    char message_163[43];
    char message_164[15];
    char message_165[42];
    char message_166[30];
    char message_167[46];
    char message_168[31];
    char message_169[48];
    char message_170[33];
    char message_171[52];
    char message_172[52];
    char message_173[30];
    char message_174[13];
    char message_175[44];
    char message_176[37];
    char message_177[44];
    char message_178[21];
    char message_179[32];
    char message_180[45];
    char message_181[26];
    char message_182[33];
    char message_183[31];
    char message_184[41];
    char message_185[27];
    char message_186[59];
    char message_187[28];
    char message_188[11];
    char message_189[37];
    char message_190[26];
    char message_191[20];
    char message_192[21];
    char message_193[11];
    char message_194[53];
    char message_195[34];
    char message_196[25];
    char message_197[50];
    char message_198[20];
    char message_199[26];
    char message_200[29];
    char message_201[49];
    char message_202[47];
    char message_203[20];
    char message_204[27];
    char message_205[50];
    char message_206[41];
    char message_207[11];
    char message_208[50];
    char message_209[11];
    char message_210[41];
    char message_211[32];
    char message_212[14];
    char message_213[48];
    char message_214[42];
    char message_215[42];
    char message_216[40];
    char message_217[27];
    char message_218[23];
    char message_219[17];
    char message_220[13];
    char message_221[11];
    char message_222[39];
    char message_223[31];
    char message_224[11];
    char message_225[20];
    char message_226[32];
    char message_227[27];
    char message_228[27];
    char message_229[34];
    char message_230[30];
    char message_231[48];
    char message_232[29];
    char message_233[26];
    char message_234[55];
    char message_235[20];
    char message_236[23];
    char message_237[41];
    char message_238[19];
    char message_239[30];
    char message_240[48];
    char message_241[34];
    char message_242[29];
    char message_243[58];
    char message_244[45];
    char message_245[43];
    char message_246[35];
    char message_247[41];
    char message_248[40];
    char message_249[39];
    char message_250[49];
    char message_251[50];
    char message_252[35];
    char message_253[29];
    char message_254[47];
    char message_255[43];
    char message_256[32];
    char message_257[36];
    char message_258[25];
    char message_259[22];
    char message_260[23];
    char message_261[47];
    char message_262[34];
    char message_263[59];
    char message_264[39];
    char message_265[46];
    char message_266[48];
    char message_267[46];
    char message_268[31];
    char message_269[43];
    char message_270[23];
    char message_271[40];
    char message_272[40];
    char message_273[49];
    char message_274[42];
    char message_275[41];
    char message_276[46];
    char message_277[38];
    char message_278[65];
    char message_279[52];
    char message_280[35];
    char message_281[27];
    char message_282[64];
    char message_283[56];
    char message_284[53];
    char message_285[51];
    char message_286[46];
    char message_287[42];
    char message_288[55];
    char message_289[62];
    char message_290[24];
    char message_291[54];
    char message_292[34];
    char message_293[49];
    char message_294[50];
    char message_295[33];
    char message_296[34];
    char message_297[41];
    char message_298[40];
    char message_299[48];
    char message_300[57];
    char message_301[45];
    char message_302[41];
    char message_303[43];
    char message_304[32];
    char message_305[37];
    char message_306[28];
    char message_307[29];
    char message_308[34];
    char message_309[30];
    char message_310[40];
    char message_311[35];
    char message_312[17];
    char message_313[31];
    char message_314[39];
    char message_315[36];
    char message_316[38];
    char message_317[30];
    char message_318[39];
    char message_319[33];
    char message_320[19];
    char message_321[44];
    char message_322[18];
    char message_323[30];
    char message_324[17];
    char message_325[26];
    char message_326[38];
    char message_327[46];
    char message_328[44];
    char message_329[32];
    char message_330[45];
    char message_331[37];
    char message_332[39];
    char message_333[19];
    char message_334[33];
    char message_335[46];
    char message_336[52];
};
typedef char payload_size_must_be_12474[(sizeof(struct diagnostic_message_payload)==12474)?1:-1];
/* The data: the offset table (each line notes its message number), then the strings
   in the order of the message_NNN fields. */
static struct diagnostic_message_payload far private_message_payload = {
    {
        offsetof(struct diagnostic_message_payload, message_000), /* 0 */
        offsetof(struct diagnostic_message_payload, message_001), /* 1 */
        offsetof(struct diagnostic_message_payload, message_002), /* 2 */
        offsetof(struct diagnostic_message_payload, message_003), /* 3 */
        offsetof(struct diagnostic_message_payload, message_004), /* 4 */
        offsetof(struct diagnostic_message_payload, message_005), /* 5 */
        offsetof(struct diagnostic_message_payload, message_006), /* 6 */
        offsetof(struct diagnostic_message_payload, message_007), /* 7 */
        offsetof(struct diagnostic_message_payload, message_008), /* 8 */
        offsetof(struct diagnostic_message_payload, message_009), /* 9 */
        offsetof(struct diagnostic_message_payload, message_010), /* 10 */
        offsetof(struct diagnostic_message_payload, message_011), /* 11 */
        offsetof(struct diagnostic_message_payload, message_012), /* 12 */
        offsetof(struct diagnostic_message_payload, message_013), /* 13 */
        offsetof(struct diagnostic_message_payload, message_014), /* 14 */
        offsetof(struct diagnostic_message_payload, message_015), /* 15 */
        offsetof(struct diagnostic_message_payload, message_016), /* 16 */
        offsetof(struct diagnostic_message_payload, message_017), /* 17 */
        offsetof(struct diagnostic_message_payload, message_018), /* 18 */
        offsetof(struct diagnostic_message_payload, message_019), /* 19 */
        offsetof(struct diagnostic_message_payload, message_020), /* 20 */
        offsetof(struct diagnostic_message_payload, message_021), /* 21 */
        offsetof(struct diagnostic_message_payload, message_022), /* 22 */
        offsetof(struct diagnostic_message_payload, message_023), /* 23 */
        offsetof(struct diagnostic_message_payload, message_024), /* 24 */
        offsetof(struct diagnostic_message_payload, message_025), /* 25 */
        offsetof(struct diagnostic_message_payload, message_026), /* 26 */
        offsetof(struct diagnostic_message_payload, message_027), /* 27 */
        offsetof(struct diagnostic_message_payload, message_028), /* 28 */
        offsetof(struct diagnostic_message_payload, message_029), /* 29 */
        offsetof(struct diagnostic_message_payload, message_030), /* 30 */
        offsetof(struct diagnostic_message_payload, message_031), /* 31 */
        offsetof(struct diagnostic_message_payload, message_032), /* 32 */
        offsetof(struct diagnostic_message_payload, message_033), /* 33 */
        offsetof(struct diagnostic_message_payload, message_034), /* 34 */
        offsetof(struct diagnostic_message_payload, message_035), /* 35 */
        offsetof(struct diagnostic_message_payload, message_036), /* 36 */
        offsetof(struct diagnostic_message_payload, message_037), /* 37 */
        offsetof(struct diagnostic_message_payload, message_038), /* 38 */
        offsetof(struct diagnostic_message_payload, message_039), /* 39 */
        offsetof(struct diagnostic_message_payload, message_040), /* 40 */
        offsetof(struct diagnostic_message_payload, message_041), /* 41 */
        offsetof(struct diagnostic_message_payload, message_042), /* 42 */
        offsetof(struct diagnostic_message_payload, message_043), /* 43 */
        offsetof(struct diagnostic_message_payload, message_044), /* 44 */
        offsetof(struct diagnostic_message_payload, message_045), /* 45 */
        offsetof(struct diagnostic_message_payload, message_046), /* 46 */
        offsetof(struct diagnostic_message_payload, message_047), /* 47 */
        offsetof(struct diagnostic_message_payload, message_048), /* 48 */
        0, /* 49 */
        offsetof(struct diagnostic_message_payload, message_049), /* 50 */
        offsetof(struct diagnostic_message_payload, message_050), /* 51 */
        offsetof(struct diagnostic_message_payload, message_051), /* 52 */
        offsetof(struct diagnostic_message_payload, message_052), /* 53 */
        offsetof(struct diagnostic_message_payload, message_053), /* 54 */
        offsetof(struct diagnostic_message_payload, message_054), /* 55 */
        offsetof(struct diagnostic_message_payload, message_055), /* 56 */
        offsetof(struct diagnostic_message_payload, message_056), /* 57 */
        offsetof(struct diagnostic_message_payload, message_057), /* 58 */
        offsetof(struct diagnostic_message_payload, message_058), /* 59 */
        offsetof(struct diagnostic_message_payload, message_059), /* 60 */
        offsetof(struct diagnostic_message_payload, message_060), /* 61 */
        offsetof(struct diagnostic_message_payload, message_061), /* 62 */
        offsetof(struct diagnostic_message_payload, message_062), /* 63 */
        offsetof(struct diagnostic_message_payload, message_063), /* 64 */
        offsetof(struct diagnostic_message_payload, message_064), /* 65 */
        offsetof(struct diagnostic_message_payload, message_065), /* 66 */
        offsetof(struct diagnostic_message_payload, message_066), /* 67 */
        offsetof(struct diagnostic_message_payload, message_067), /* 68 */
        offsetof(struct diagnostic_message_payload, message_068), /* 69 */
        offsetof(struct diagnostic_message_payload, message_069), /* 70 */
        0, /* 71 */
        offsetof(struct diagnostic_message_payload, message_070), /* 72 */
        offsetof(struct diagnostic_message_payload, message_071), /* 73 */
        offsetof(struct diagnostic_message_payload, message_072), /* 74 */
        offsetof(struct diagnostic_message_payload, message_073), /* 75 */
        offsetof(struct diagnostic_message_payload, message_074), /* 76 */
        offsetof(struct diagnostic_message_payload, message_075), /* 77 */
        offsetof(struct diagnostic_message_payload, message_076), /* 78 */
        offsetof(struct diagnostic_message_payload, message_077), /* 79 */
        offsetof(struct diagnostic_message_payload, message_078), /* 80 */
        offsetof(struct diagnostic_message_payload, message_079), /* 81 */
        offsetof(struct diagnostic_message_payload, message_080), /* 82 */
        offsetof(struct diagnostic_message_payload, message_081), /* 83 */
        offsetof(struct diagnostic_message_payload, message_082), /* 84 */
        offsetof(struct diagnostic_message_payload, message_083), /* 85 */
        offsetof(struct diagnostic_message_payload, message_084), /* 86 */
        offsetof(struct diagnostic_message_payload, message_085), /* 87 */
        offsetof(struct diagnostic_message_payload, message_086), /* 88 */
        offsetof(struct diagnostic_message_payload, message_087), /* 89 */
        offsetof(struct diagnostic_message_payload, message_088), /* 90 */
        offsetof(struct diagnostic_message_payload, message_089), /* 91 */
        0, /* 92 */
        offsetof(struct diagnostic_message_payload, message_090), /* 93 */
        0, /* 94 */
        offsetof(struct diagnostic_message_payload, message_091), /* 95 */
        offsetof(struct diagnostic_message_payload, message_092), /* 96 */
        0, /* 97 */
        0, /* 98 */
        offsetof(struct diagnostic_message_payload, message_093), /* 99 */
        offsetof(struct diagnostic_message_payload, message_094), /* 100 */
        offsetof(struct diagnostic_message_payload, message_095), /* 101 */
        offsetof(struct diagnostic_message_payload, message_096), /* 102 */
        offsetof(struct diagnostic_message_payload, message_097), /* 103 */
        offsetof(struct diagnostic_message_payload, message_098), /* 104 */
        offsetof(struct diagnostic_message_payload, message_099), /* 105 */
        offsetof(struct diagnostic_message_payload, message_100), /* 106 */
        offsetof(struct diagnostic_message_payload, message_101), /* 107 */
        offsetof(struct diagnostic_message_payload, message_102), /* 108 */
        offsetof(struct diagnostic_message_payload, message_103), /* 109 */
        offsetof(struct diagnostic_message_payload, message_104), /* 110 */
        offsetof(struct diagnostic_message_payload, message_105), /* 111 */
        offsetof(struct diagnostic_message_payload, message_106), /* 112 */
        offsetof(struct diagnostic_message_payload, message_107), /* 113 */
        offsetof(struct diagnostic_message_payload, message_108), /* 114 */
        offsetof(struct diagnostic_message_payload, message_109), /* 115 */
        offsetof(struct diagnostic_message_payload, message_110), /* 116 */
        offsetof(struct diagnostic_message_payload, message_111), /* 117 */
        offsetof(struct diagnostic_message_payload, message_112), /* 118 */
        offsetof(struct diagnostic_message_payload, message_113), /* 119 */
        offsetof(struct diagnostic_message_payload, message_114), /* 120 */
        offsetof(struct diagnostic_message_payload, message_115), /* 121 */
        offsetof(struct diagnostic_message_payload, message_116), /* 122 */
        offsetof(struct diagnostic_message_payload, message_117), /* 123 */
        offsetof(struct diagnostic_message_payload, message_118), /* 124 */
        offsetof(struct diagnostic_message_payload, message_119), /* 125 */
        offsetof(struct diagnostic_message_payload, message_120), /* 126 */
        offsetof(struct diagnostic_message_payload, message_121), /* 127 */
        offsetof(struct diagnostic_message_payload, message_122), /* 128 */
        offsetof(struct diagnostic_message_payload, message_123), /* 129 */
        offsetof(struct diagnostic_message_payload, message_124), /* 130 */
        offsetof(struct diagnostic_message_payload, message_125), /* 131 */
        offsetof(struct diagnostic_message_payload, message_126), /* 132 */
        offsetof(struct diagnostic_message_payload, message_127), /* 133 */
        offsetof(struct diagnostic_message_payload, message_128), /* 134 */
        offsetof(struct diagnostic_message_payload, message_129), /* 135 */
        offsetof(struct diagnostic_message_payload, message_130), /* 136 */
        offsetof(struct diagnostic_message_payload, message_131), /* 137 */
        offsetof(struct diagnostic_message_payload, message_132), /* 138 */
        offsetof(struct diagnostic_message_payload, message_133), /* 139 */
        offsetof(struct diagnostic_message_payload, message_134), /* 140 */
        offsetof(struct diagnostic_message_payload, message_135), /* 141 */
        offsetof(struct diagnostic_message_payload, message_136), /* 142 */
        offsetof(struct diagnostic_message_payload, message_137), /* 143 */
        offsetof(struct diagnostic_message_payload, message_138), /* 144 */
        offsetof(struct diagnostic_message_payload, message_139), /* 145 */
        offsetof(struct diagnostic_message_payload, message_140), /* 146 */
        offsetof(struct diagnostic_message_payload, message_141), /* 147 */
        offsetof(struct diagnostic_message_payload, message_142), /* 148 */
        offsetof(struct diagnostic_message_payload, message_143), /* 149 */
        offsetof(struct diagnostic_message_payload, message_144), /* 150 */
        offsetof(struct diagnostic_message_payload, message_145), /* 151 */
        offsetof(struct diagnostic_message_payload, message_146), /* 152 */
        offsetof(struct diagnostic_message_payload, message_147), /* 153 */
        offsetof(struct diagnostic_message_payload, message_148), /* 154 */
        offsetof(struct diagnostic_message_payload, message_149), /* 155 */
        offsetof(struct diagnostic_message_payload, message_150), /* 156 */
        offsetof(struct diagnostic_message_payload, message_151), /* 157 */
        offsetof(struct diagnostic_message_payload, message_152), /* 158 */
        offsetof(struct diagnostic_message_payload, message_153), /* 159 */
        offsetof(struct diagnostic_message_payload, message_154), /* 160 */
        offsetof(struct diagnostic_message_payload, message_155), /* 161 */
        offsetof(struct diagnostic_message_payload, message_156), /* 162 */
        offsetof(struct diagnostic_message_payload, message_157), /* 163 */
        offsetof(struct diagnostic_message_payload, message_158), /* 164 */
        offsetof(struct diagnostic_message_payload, message_159), /* 165 */
        offsetof(struct diagnostic_message_payload, message_160), /* 166 */
        offsetof(struct diagnostic_message_payload, message_161), /* 167 */
        offsetof(struct diagnostic_message_payload, message_162), /* 168 */
        offsetof(struct diagnostic_message_payload, message_163), /* 169 */
        offsetof(struct diagnostic_message_payload, message_164), /* 170 */
        offsetof(struct diagnostic_message_payload, message_165), /* 171 */
        offsetof(struct diagnostic_message_payload, message_166), /* 172 */
        offsetof(struct diagnostic_message_payload, message_167), /* 173 */
        offsetof(struct diagnostic_message_payload, message_168), /* 174 */
        offsetof(struct diagnostic_message_payload, message_169), /* 175 */
        offsetof(struct diagnostic_message_payload, message_170), /* 176 */
        offsetof(struct diagnostic_message_payload, message_171), /* 177 */
        offsetof(struct diagnostic_message_payload, message_172), /* 178 */
        offsetof(struct diagnostic_message_payload, message_173), /* 179 */
        offsetof(struct diagnostic_message_payload, message_174), /* 180 */
        offsetof(struct diagnostic_message_payload, message_159)+15, /* 181 */
        0, /* 182 */
        offsetof(struct diagnostic_message_payload, message_175), /* 183 */
        offsetof(struct diagnostic_message_payload, message_176), /* 184 */
        offsetof(struct diagnostic_message_payload, message_177), /* 185 */
        offsetof(struct diagnostic_message_payload, message_178), /* 186 */
        offsetof(struct diagnostic_message_payload, message_179), /* 187 */
        offsetof(struct diagnostic_message_payload, message_180), /* 188 */
        offsetof(struct diagnostic_message_payload, message_181), /* 189 */
        offsetof(struct diagnostic_message_payload, message_182), /* 190 */
        offsetof(struct diagnostic_message_payload, message_183), /* 191 */
        offsetof(struct diagnostic_message_payload, message_184), /* 192 */
        offsetof(struct diagnostic_message_payload, message_185), /* 193 */
        offsetof(struct diagnostic_message_payload, message_186), /* 194 */
        offsetof(struct diagnostic_message_payload, message_187), /* 195 */
        offsetof(struct diagnostic_message_payload, message_188), /* 196 */
        offsetof(struct diagnostic_message_payload, message_189), /* 197 */
        offsetof(struct diagnostic_message_payload, message_190), /* 198 */
        offsetof(struct diagnostic_message_payload, message_191), /* 199 */
        offsetof(struct diagnostic_message_payload, message_192), /* 200 */
        offsetof(struct diagnostic_message_payload, message_193), /* 201 */
        offsetof(struct diagnostic_message_payload, message_194), /* 202 */
        offsetof(struct diagnostic_message_payload, message_195), /* 203 */
        offsetof(struct diagnostic_message_payload, message_196), /* 204 */
        offsetof(struct diagnostic_message_payload, message_197), /* 205 */
        offsetof(struct diagnostic_message_payload, message_198), /* 206 */
        offsetof(struct diagnostic_message_payload, message_199), /* 207 */
        offsetof(struct diagnostic_message_payload, message_200), /* 208 */
        offsetof(struct diagnostic_message_payload, message_201), /* 209 */
        offsetof(struct diagnostic_message_payload, message_202), /* 210 */
        offsetof(struct diagnostic_message_payload, message_203), /* 211 */
        offsetof(struct diagnostic_message_payload, message_204), /* 212 */
        offsetof(struct diagnostic_message_payload, message_205), /* 213 */
        offsetof(struct diagnostic_message_payload, message_206), /* 214 */
        offsetof(struct diagnostic_message_payload, message_207), /* 215 */
        offsetof(struct diagnostic_message_payload, message_208), /* 216 */
        offsetof(struct diagnostic_message_payload, message_209), /* 217 */
        offsetof(struct diagnostic_message_payload, message_210), /* 218 */
        offsetof(struct diagnostic_message_payload, message_211), /* 219 */
        offsetof(struct diagnostic_message_payload, message_212), /* 220 */
        offsetof(struct diagnostic_message_payload, message_213), /* 221 */
        offsetof(struct diagnostic_message_payload, message_214), /* 222 */
        offsetof(struct diagnostic_message_payload, message_215), /* 223 */
        offsetof(struct diagnostic_message_payload, message_216), /* 224 */
        offsetof(struct diagnostic_message_payload, message_217), /* 225 */
        offsetof(struct diagnostic_message_payload, message_218), /* 226 */
        offsetof(struct diagnostic_message_payload, message_219), /* 227 */
        offsetof(struct diagnostic_message_payload, message_220), /* 228 */
        offsetof(struct diagnostic_message_payload, message_221), /* 229 */
        offsetof(struct diagnostic_message_payload, message_222), /* 230 */
        offsetof(struct diagnostic_message_payload, message_223), /* 231 */
        offsetof(struct diagnostic_message_payload, message_224), /* 232 */
        offsetof(struct diagnostic_message_payload, message_225), /* 233 */
        offsetof(struct diagnostic_message_payload, message_226), /* 234 */
        offsetof(struct diagnostic_message_payload, message_227), /* 235 */
        offsetof(struct diagnostic_message_payload, message_228), /* 236 */
        offsetof(struct diagnostic_message_payload, message_229), /* 237 */
        offsetof(struct diagnostic_message_payload, message_230), /* 238 */
        offsetof(struct diagnostic_message_payload, message_231), /* 239 */
        offsetof(struct diagnostic_message_payload, message_232), /* 240 */
        offsetof(struct diagnostic_message_payload, message_233), /* 241 */
        offsetof(struct diagnostic_message_payload, message_234), /* 242 */
        offsetof(struct diagnostic_message_payload, message_235), /* 243 */
        offsetof(struct diagnostic_message_payload, message_236), /* 244 */
        offsetof(struct diagnostic_message_payload, message_237), /* 245 */
        offsetof(struct diagnostic_message_payload, message_238), /* 246 */
        offsetof(struct diagnostic_message_payload, message_239), /* 247 */
        offsetof(struct diagnostic_message_payload, message_240), /* 248 */
        offsetof(struct diagnostic_message_payload, message_241), /* 249 */
        offsetof(struct diagnostic_message_payload, message_242), /* 250 */
        offsetof(struct diagnostic_message_payload, message_243), /* 251 */
        offsetof(struct diagnostic_message_payload, message_244), /* 252 */
        offsetof(struct diagnostic_message_payload, message_245), /* 253 */
        offsetof(struct diagnostic_message_payload, message_246), /* 254 */
        offsetof(struct diagnostic_message_payload, message_247), /* 255 */
        offsetof(struct diagnostic_message_payload, message_248), /* 256 */
        offsetof(struct diagnostic_message_payload, message_249), /* 257 */
        offsetof(struct diagnostic_message_payload, message_250), /* 258 */
        offsetof(struct diagnostic_message_payload, message_251), /* 259 */
        offsetof(struct diagnostic_message_payload, message_252), /* 260 */
        offsetof(struct diagnostic_message_payload, message_253), /* 261 */
        offsetof(struct diagnostic_message_payload, message_254), /* 262 */
        offsetof(struct diagnostic_message_payload, message_255), /* 263 */
        offsetof(struct diagnostic_message_payload, message_256), /* 264 */
        offsetof(struct diagnostic_message_payload, message_257), /* 265 */
        offsetof(struct diagnostic_message_payload, message_258), /* 266 */
        offsetof(struct diagnostic_message_payload, message_259), /* 267 */
        offsetof(struct diagnostic_message_payload, message_260), /* 268 */
        offsetof(struct diagnostic_message_payload, message_261), /* 269 */
        offsetof(struct diagnostic_message_payload, message_262), /* 270 */
        offsetof(struct diagnostic_message_payload, message_263), /* 271 */
        offsetof(struct diagnostic_message_payload, message_264), /* 272 */
        offsetof(struct diagnostic_message_payload, message_265), /* 273 */
        offsetof(struct diagnostic_message_payload, message_266), /* 274 */
        offsetof(struct diagnostic_message_payload, message_267), /* 275 */
        offsetof(struct diagnostic_message_payload, message_268), /* 276 */
        offsetof(struct diagnostic_message_payload, message_269), /* 277 */
        offsetof(struct diagnostic_message_payload, message_270), /* 278 */
        offsetof(struct diagnostic_message_payload, message_271), /* 279 */
        offsetof(struct diagnostic_message_payload, message_272), /* 280 */
        offsetof(struct diagnostic_message_payload, message_273), /* 281 */
        offsetof(struct diagnostic_message_payload, message_274), /* 282 */
        offsetof(struct diagnostic_message_payload, message_275), /* 283 */
        offsetof(struct diagnostic_message_payload, message_276), /* 284 */
        0, /* 285 */
        0, /* 286 */
        0, /* 287 */
        0, /* 288 */
        offsetof(struct diagnostic_message_payload, message_277), /* 289 */
        offsetof(struct diagnostic_message_payload, message_278), /* 290 */
        offsetof(struct diagnostic_message_payload, message_279), /* 291 */
        offsetof(struct diagnostic_message_payload, message_280), /* 292 */
        offsetof(struct diagnostic_message_payload, message_281), /* 293 */
        offsetof(struct diagnostic_message_payload, message_282), /* 294 */
        offsetof(struct diagnostic_message_payload, message_283), /* 295 */
        offsetof(struct diagnostic_message_payload, message_284), /* 296 */
        offsetof(struct diagnostic_message_payload, message_285), /* 297 */
        offsetof(struct diagnostic_message_payload, message_286), /* 298 */
        offsetof(struct diagnostic_message_payload, message_287), /* 299 */
        offsetof(struct diagnostic_message_payload, message_288), /* 300 */
        0, /* 301 */
        0, /* 302 */
        0, /* 303 */
        0, /* 304 */
        0, /* 305 */
        0, /* 306 */
        0, /* 307 */
        0, /* 308 */
        0, /* 309 */
        offsetof(struct diagnostic_message_payload, message_289), /* 310 */
        offsetof(struct diagnostic_message_payload, message_105), /* 311 */
        offsetof(struct diagnostic_message_payload, message_277), /* 312 */
        offsetof(struct diagnostic_message_payload, message_290), /* 313 */
        offsetof(struct diagnostic_message_payload, message_291), /* 314 */
        offsetof(struct diagnostic_message_payload, message_292), /* 315 */
        offsetof(struct diagnostic_message_payload, message_293), /* 316 */
        offsetof(struct diagnostic_message_payload, message_294), /* 317 */
        offsetof(struct diagnostic_message_payload, message_295), /* 318 */
        offsetof(struct diagnostic_message_payload, message_296), /* 319 */
        offsetof(struct diagnostic_message_payload, message_297), /* 320 */
        offsetof(struct diagnostic_message_payload, message_298), /* 321 */
        offsetof(struct diagnostic_message_payload, message_299), /* 322 */
        offsetof(struct diagnostic_message_payload, message_300), /* 323 */
        offsetof(struct diagnostic_message_payload, message_301), /* 324 */
        offsetof(struct diagnostic_message_payload, message_302), /* 325 */
        offsetof(struct diagnostic_message_payload, message_303), /* 326 */
        offsetof(struct diagnostic_message_payload, message_304), /* 327 */
        0, /* 328 */
        offsetof(struct diagnostic_message_payload, message_172), /* 329 */
        offsetof(struct diagnostic_message_payload, message_305), /* 330 */
        offsetof(struct diagnostic_message_payload, message_306), /* 331 */
        offsetof(struct diagnostic_message_payload, message_307), /* 332 */
        offsetof(struct diagnostic_message_payload, message_308), /* 333 */
        offsetof(struct diagnostic_message_payload, message_309), /* 334 */
        offsetof(struct diagnostic_message_payload, message_126), /* 335 */
        offsetof(struct diagnostic_message_payload, message_310), /* 336 */
        offsetof(struct diagnostic_message_payload, message_311), /* 337 */
        offsetof(struct diagnostic_message_payload, message_312), /* 338 */
        offsetof(struct diagnostic_message_payload, message_313), /* 339 */
        offsetof(struct diagnostic_message_payload, message_314), /* 340 */
        offsetof(struct diagnostic_message_payload, message_315), /* 341 */
        offsetof(struct diagnostic_message_payload, message_316), /* 342 */
        offsetof(struct diagnostic_message_payload, message_317), /* 343 */
        offsetof(struct diagnostic_message_payload, message_223), /* 344 */
        offsetof(struct diagnostic_message_payload, message_318), /* 345 */
        offsetof(struct diagnostic_message_payload, message_319), /* 346 */
        offsetof(struct diagnostic_message_payload, message_320), /* 347 */
        offsetof(struct diagnostic_message_payload, message_321), /* 348 */
        offsetof(struct diagnostic_message_payload, message_322), /* 349 */
        offsetof(struct diagnostic_message_payload, message_323), /* 350 */
        offsetof(struct diagnostic_message_payload, message_324), /* 351 */
        offsetof(struct diagnostic_message_payload, message_090), /* 352 */
        offsetof(struct diagnostic_message_payload, message_325), /* 353 */
        offsetof(struct diagnostic_message_payload, message_326), /* 354 */
        offsetof(struct diagnostic_message_payload, message_327), /* 355 */
        offsetof(struct diagnostic_message_payload, message_328), /* 356 */
        offsetof(struct diagnostic_message_payload, message_329), /* 357 */
        offsetof(struct diagnostic_message_payload, message_160), /* 358 */
        offsetof(struct diagnostic_message_payload, message_250), /* 359 */
        offsetof(struct diagnostic_message_payload, message_258), /* 360 */
        offsetof(struct diagnostic_message_payload, message_330), /* 361 */
        offsetof(struct diagnostic_message_payload, message_331), /* 362 */
        offsetof(struct diagnostic_message_payload, message_332), /* 363 */
        offsetof(struct diagnostic_message_payload, message_234), /* 364 */
        offsetof(struct diagnostic_message_payload, message_333), /* 365 */
        offsetof(struct diagnostic_message_payload, message_334), /* 366 */
        offsetof(struct diagnostic_message_payload, message_335), /* 367 */
        offsetof(struct diagnostic_message_payload, message_336), /* 368 */
    },
    "Noerror",
    "Irreducible expression tree",
    "Register allocation failure",
    "Bad call of intrinsic function",
    "Unable to open input file '%s'",
    "Unable to create output file '%s'",
    "Out of memory",
    "Error writing output file",
    "Error directive: %s",
    "Declaration syntax error",
    "Wrong number of arguments in call of '%s'",
    "Array size too large",
    "Invalid macro argument separator",
    "Assembler statement too long",
    "Macro argument syntax error",
    "Improper use of a typedef symbol",
    "Bad file name format in include directive",
    "Invalid indirection",
    "Illegal use of pointer",
    "Not an allowed type",
    "Incompatible type conversion",
    "Misplaced decimal point",
    "Incorrect use of default",
    "Invalid use of dot",
    "Illegal parameter to __emit__",
    "Function call missing )",
    "Case statement missing :",
    "Character constant too long",
    "Compound statement missing }",
    "Cannot modify a const object",
    "Declaration missing ;",
    "Define directive needs an identifier",
    "Too much global data defined in file",
    "Two consecutive dots",
    "Too many storage classes in declaration",
    "Too many types in declaration",
    "Misplaced elif directive",
    "Misplaced else directive",
    "Misplaced endif directive",
    "Enum syntax error",
    "Unexpected end of file in comment started on line %d",
    "Unexpected end of file in conditional started on line %d",
    "Expression syntax",
    "Unable to execute command '%s'",
    "Too few parameters in call",
    "Too few parameters in call to '%s'",
    "Illegal use of floating point",
    "File name too long",
    "Conflicting type modifiers",
    "Goto statement missing label",
    "Group overflowed maximum size: %s",
    "Bad ifdef directive syntax",
    "Bad ifndef directive syntax",
    "Illegal character '%c' (0x%x)",
    "Illegal initialization",
    "Unable to open include file '%s'",
    "No file name ending",
    "Unable to create turboc.$ln",
    "Lvalue required",
    "Too many error or warning messages",
    "%s statement missing (",
    "%s statement missing )",
    "%s statement missing ;",
    "Type mismatch in redeclaration of '%s'",
    "Default outside of switch",
    "Macro expansion too long",
    "Too many decimal points",
    "Too many exponents",
    "Too many initializers",
    "Inline assembly not allowed",
    "No file names given",
    "Incorrect number format",
    "Numeric constant too large",
    "Illegal octal digit",
    "Type mismatch in parameter %ld in call to '%s'",
    "Type mismatch in parameter '%s' in call to '%s'",
    "Type mismatch in parameter %ld",
    "Type mismatch in parameter '%s'",
    "Pointer required on left side of ->",
    "Invalid pointer addition",
    "Illegal pointer subtraction",
    "Illegal structure operation",
    "# operator not followed by macro argument name",
    "Unterminated string or character constant",
    "Structure size too large",
    "Bad undef directive syntax",
    "Unknown preprocessor directive: '%s'",
    "Undefined symbol '%s'",
    "Incorrect %s option: %s",
    "Could not find file '%s'",
    "Nonportable pointer conversion",
    "Extra parameter in call",
    "Extra parameter in call to %s",
    "Multiple base classes require explicit class names",
    "Field '%s' is ambiguous in '%s'",
    "'%s' cannot be distinguished from '%s'",
    "'%s' is inaccessible because also in '%s'",
    "Expression of arithmetic type expected",
    "Access declarations cannot grant or reduce access",
    "Operator cannot be applied to these operand types",
    "Array must have at least one element",
    "operator-> must return a pointer or a class",
    "Cannot assign '%s' to '%s'",
    "'%s' must be a previously defined class or struct",
    "Base class cannot be declared protected",
    "Bit fields must be signed or unsigned int",
    "Misplaced break",
    "Switch selection expression must be of integral type",
    "Cannot cast from '%s' to '%s'",
    "Unexpected : found",
    ":: requires a preceeding identifier in this context",
    "constructor cannot have a return type specification",
    "Misplaced continue",
    "Declaration terminated incorrectly",
    "Need an identifier to declare",
    "Default value missing",
    "Declare operator delete (void*) or (void*, size_t)",
    "operator delete must return void",
    "Destructor name must match the class name",
    "Destructor cannot have a return type specification",
    "Misplaced else",
    "Unknown language, must be C or C++",
    "'%s' was previously declared with the language '%s'",
    "Storage class '%s' not allowed for a field",
    "Storage class '%s' not allowed for a function",
    "Functions cannot return arrays or functions",
    "Goto bypasses initialization of a local variable",
    "Parameter names are used only with a function body",
    "extern variable cannot be initialized",
    "Cannot initialize '%s' with '%s'",
    "Classes cannot be initialized with {}",
    "'%s' was previously declared without static",
    "main must have a return type of int",
    ".* operands do not match",
    "Member functions can only have static storage class",
    "operator new must have an initial parameter of type size_t",
    "operator new must return an object of type void *",
    "'%s' must be declared with no arguments",
    "'%s' must be declared with one argument",
    "'%s' must be declared with two arguments",
    "'%s' must be a member function or have an argument of class type",
    "Only one of a set of overloaded functions can be \"C\"",
    "'%s' is not a parameter",
    "Type qualifier '%s' must be a struct or class name",
    "Two operands must evaluate to the same type",
    "Expression type does not match the return type",
    "Unexpected ) -- check for matching parenthesis",
    "'this' can only be used within a member function",
    "'%s' is not legal here",
    "Virtual function '%s' conflicts with '%s'",
    "Bit field too large",
    "Bit fields must contain at least one bit",
    "Overloadable operator expected",
    "The constructor '%s' is not allowed",
    "Previously specified default argument value cannot be changed",
    "Declaration is not allowed here",
    "Vectors of classes must use the default constructor",
    "Trying to derive a far class from a near base",
    "Trying to derive a near class from a far base",
    "Destructor for '%s' is not accessible",
    "Division by zero",
    "Too many default cases",
    "'%s' specifies multiple or duplicate access",
    "Base class '%s' is included more than once",
    "Duplicate case",
    "Member '%s' is initialized more than once",
    "Multiple declaration for '%s'",
    "Base class '%s' is initialized more than once",
    "'%s' has already been included",
    "Body has already been defined for this function",
    "virtual specified more than once",
    "File must contain at least one external declaration",
    "Declaration does not specify a tag or an identifier",
    "Expression is too complicated",
    "Unexpected }",
    "Union members cannot require initialization",
    "Expression of integral type expected",
    "Function defined inline after use as extern",
    "Undefined label '%s'",
    "Ambiguity between '%s' and '%s'",
    "Class member '%s' declared outside its class",
    "Multiple scope qualifiers",
    "'%s' is not a base class of '%s'",
    "'%s' must be a member function",
    "Cannot have a near member in a far class",
    "Parameter %ld missing name",
    "Cannot specify base classes except when defining the class",
    "No base class to initialize",
    "= expected",
    "Illegal to take address of bit field",
    "Cannot initialize a field",
    ": expected after %s",
    "No : following the ?",
    ", expected",
    "No constructor parameters allowed for array of class",
    "Cannot find '%s' to copy a vector",
    "Declaration was expected",
    "'%s' must be a previously defined enumeration tag",
    "Expression expected",
    "Field identifier expected",
    "'%s' is not a member of '%s'",
    "Friends must be functions or classes, not fields",
    "Functions may not be part of a struct or union",
    "Identifier expected",
    "Object must be initialized",
    "Inline assembly not allowed in an inline function",
    "No body defined for this inline function",
    "{ expected",
    "Attempting to return a reference to local name %s",
    "( expected",
    "Reference member '%s' is not initialized",
    "Could not find a match for '%s'",
    "No matching )",
    "Use :: to take the address of a member function",
    "Cannot find '%s' to initialize base class",
    "Cannot find '%s' to initialize field '%s'",
    "Cannot find '%s' to initialize a vector",
    "'%s' cannot return a value",
    "Use . or -> to call %s",
    "Operand expected",
    "%s missing ]",
    "} expected",
    "Must take address of a memory location",
    "Function should return a value",
    ") expected",
    "Statement missing ;",
    "Use ; to terminate declarations",
    "Statement is required here",
    "Bit field cannot be static",
    "Global anonymous union not static",
    "Left side must be a structure",
    "'%s' must be a previously defined structure tag",
    "Constant expression required",
    "%s is only allowed in C++",
    "Function definition cannot be a typedef'ed declaration",
    "Call of nonfunction",
    "Case outside of switch",
    "Right side of .* is not a member pointer",
    "Type name expected",
    "union cannot have a base type",
    "'%s' cannot be used in a static member function",
    "Value of type void is not allowed",
    "Do statement must have while",
    "Other objects cannot be declared in a function definition",
    "Identifier '%s' cannot have a type qualifier",
    "register is the only storage class allowed",
    "Expression of scalar type expected",
    "sizeof may not be applied to a bit field",
    "sizeof may not be applied to a function",
    "Storage class '%s' is not allowed here",
    "Case bypasses initialization of a local variable",
    "Access can only be changed to public or protected",
    "Variable '%s' is initialized twice",
    "Improper use of typedef '%s'",
    "Operands are of differing or incompatible type",
    "Size of this expression is unknown or zero",
    "Size of '%s' is unknown or zero",
    "Size of the type is unknown or zero",
    "Undefined structure '%s'",
    "Found : instead of ::",
    "Variable name expected",
    "Bad return type for a type conversion operator",
    "Linkage specification not allowed",
    "Reference member '%s' needs a temporary for initialization",
    "Access specifier '%s' found in a union",
    "'%s' cannot be declared in an anonymous union",
    "Class %s has a constructor and cannot be hidden",
    "Friend declarations need a function signature",
    "Function '%s' cannot be static",
    "Cannot call 'main' from within the program",
    "Cannot overload 'main'",
    "Non-virtual function '%s' declared pure",
    "Bad syntax for pure function definition",
    "Cannot create a variable for abstract class '%s'",
    "Pure function '%s' not overridden in '%s'",
    "Bad virtual function type match for '%s'",
    "Ambiguous conversion functions: '%s' and '%s'",
    "Function '%s' should have a prototype",
    "Overlays only supported in medium, large, and huge memory models",
    "Cannot define a pointer or reference to a reference",
    "Array of references is not allowed",
    "void & is not a valid type",
    "Items of type %s need constructors and can't be passed with ...",
    "'%s' is not a data member and can't be initialized here",
    "Destructor for %s required in conditional expression",
    "The value for %s is not within the range of an int",
    "Case constant is out of range of the selector",
    "Field %s cannot be used without an object",
    "Attempting to return a reference to a temporary object",
    "Assignment to 'this' is obsolete, use X::operator new instead",
    "Initializing %s with %s",
    "'%s' is both a structure tag and a name, now obsolete",
    "Temporary used to initialize '%s'",
    "Temporary used for parameter %ld in call to '%s'",
    "Temporary used for parameter '%s' in call to '%s'",
    "Temporary used for parameter %ld",
    "Temporary used for parameter '%s'",
    "Both return and return with a value used",
    "Constant member '%s' is not initialized",
    "Functions containing %s are not expanded inline",
    "Base initialization without a class name is now obsolete",
    "Style of function definition is now obsolete",
    "overload is now unnecessary and obsolete",
    "Initialization is only partially bracketed",
    "Obsolete syntax, use :: instead",
    "Ambiguous operators need parentheses",
    "Superfluous & with function",
    "Parameter '%s' is never used",
    "Restarting compile using assembly",
    "Unknown assembler instruction",
    "Call to function '%s' with no prototype",
    "Call to function with no prototype",
    "Constant is long",
    "Nonportable pointer comparison",
    "Possible use of '%s' before definition",
    "Constant out of range in comparison",
    "Redefinition of '%s' is not identical",
    "Possibly incorrect assignment",
    "Conversion may lose significant digits",
    "No declaration for function '%s'",
    "Code has no effect",
    "'%s' is assigned a value that is never used",
    "Ill-formed pragma",
    "Suspicious pointer conversion",
    "Unreachable code",
    "Structure passed by value",
    "Void functions may not return a value",
    "Hexadecimal value contains more than 3 digits",
    "Mixing pointers to signed and unsigned char",
    "'%s' is declared but never used",
    "'%s' is declared as both external and static",
    "Untyped bit field assumed signed int",
    "Declare '%s' prior to use in prototype",
    "Assigning %s to %s",
    "'%s' hides virtual function '%s'",
    "Non-const function %s called for const object",
    "Non-volatile function %s called for volatile object",
};
