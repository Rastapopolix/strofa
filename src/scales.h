/* Made by tools/scales.py from Tessera's scales: change it there. FIXED: songs keep these numbers, so only add at the end. */
typedef struct { char name[6]; const char *title; u8 n, major, key[12]; signed char off[12]; } scale_t;      /* how many steps; the major key it is spelled in; each step's key from the keynote, and how far off that key it is, in cents */
static const scale_t SCALE_[] = {
    {"MAJOR", "Major", 7, 0, {0,2,4,5,7,9,11}, {0}},
    {"MINOR", "Minor", 7, 3, {0,2,3,5,7,8,10}, {0}},
    {"DORIA", "Dorian", 7, 10, {0,2,3,5,7,9,10}, {0}},
    {"MIXO", "Mixolydian", 7, 5, {0,2,4,5,7,9,10}, {0}},
    {"PHRYG", "Phrygian", 7, 8, {0,1,3,5,7,8,10}, {0}},
    {"LYDIA", "Lydian", 7, 7, {0,2,4,6,7,9,11}, {0}},
    {"LOCRI", "Locrian", 7, 1, {0,1,3,5,6,8,10}, {0}},
    {"HARM", "Harmonic minor", 7, 3, {0,2,3,5,7,8,11}, {0}},
    {"MELOD", "Melodic minor", 7, 10, {0,2,3,5,7,9,11}, {0}},
    {"PNMAJ", "Major pentatonic", 5, 0, {0,2,4,7,9}, {0}},
    {"PNMIN", "Minor pentatonic", 5, 3, {0,3,5,7,10}, {0}},
    {"BLUES", "Blues", 6, 3, {0,3,5,6,7,10}, {0}},
    {"WHOLE", "Whole tone", 6, 5, {0,2,4,6,8,10}, {0}},
    {"DIMHW", "Half-whole dim", 8, 5, {0,1,3,4,6,7,9,10}, {0}},
    {"DIMWH", "Whole-half dim", 8, 3, {0,2,3,5,6,8,9,11}, {0}},
    {"CHROM", "Chromatic", 12, 0, {0,1,2,3,4,5,6,7,8,9,10,11}, {0}},
    {"JIMAJ", "Just major", 7, 0, {0,2,4,5,7,9,11}, {0,4,-14,-2,2,-16,-12}},
    {"JIMIN", "Just minor", 7, 10, {0,2,3,5,7,9,10}, {0,-18,16,-2,2,-16,18}},
    {"JI-7", "Just diatonic", 7, 10, {0,2,3,5,7,9,10}, {0,-18,43,-2,2,-43,18}},
    {"HARM8", "Harmonics 8 to 16", 8, 7, {0,2,4,6,7,8,10,11}, {0,4,-14,-49,2,41,-31,-12}},
    {"HARRI", "Harrison 8-tone", 8, 5, {0,1,3,4,6,7,9,10}, {0,12,16,-14,-10,2,-16,-4}},
    {"RAST", "Rast", 7, 0, {0,2,4,5,7,9,11}, {0,0,-50,0,0,0,-50}},
    {"BAYAT", "Bayati", 7, 3, {0,2,3,5,7,8,10}, {0,-50,0,0,0,0,0}},
    {"HIJAZ", "Hijaz", 7, 0, {0,1,4,5,7,8,11}, {0}},
    {"SABA", "Saba", 7, 3, {0,2,3,4,7,8,10}, {0,-50,0,0,0,0,0}},
    {"HUSAY", "Husayni", 7, 10, {0,2,3,5,7,9,10}, {0,-50,0,0,0,-50,0}},
    {"SIKAH", "Sikah", 7, 7, {0,2,4,6,7,9,11}, {0,-50,-50,-50,0,-50,-50}},
    {"RASTJ", "Rast, just", 7, 0, {0,2,4,5,7,9,11}, {0,4,-45,-2,2,6,-44}},
    {"SABAJ", "Saba, just", 8, 3, {0,2,3,4,7,8,10,11}, {0,-35,16,-14,2,14,18,11}},
    {"SLNDR", "Slendro", 5, 5, {0,2,5,7,10}, {0,31,-26,17,-45}},
    {"PELOG", "Pelog", 7, 3, {0,2,3,5,7,8,10}, {0,31,16,-29,2,14,-31}},
    {"IN", "In", 5, 8, {0,1,5,7,8}, {0}},
    {"YO", "Yo", 5, 0, {0,2,5,7,9}, {0}},
    {"HIRAJ", "Hirajoshi", 5, 3, {0,2,3,7,8}, {0}},
    {"IWATO", "Iwato", 5, 8, {0,1,5,6,10}, {0}},
    {"KUMOI", "Kumoi", 5, 10, {0,2,3,7,9}, {0}},
    {"RYUKY", "Ryukyu", 5, 0, {0,4,5,7,11}, {0}},
    {"MINYO", "Min'yo", 5, 3, {0,3,5,7,10}, {0}},
    {"5EDO", "5 equal steps", 5, 5, {0,2,5,7,10}, {0,40,-20,20,-40}},
    {"7EDO", "7 equal steps", 7, 10, {0,2,3,5,7,9,10}, {0,-29,43,14,-14,-43,29}},
};
enum { SCALES = 40, TUNES = 38 };
typedef struct { char name[6]; const char *title; u8 n; const u16 *at; } tune_t;      /* how many steps to its period; where they are, in tenths of a cent, the period last. No steps given: an octave in equal parts */
static const char *const SC_LIST[SCALES] = {"MAJOR", "MINOR", "DORIAN", "MIXOLYDIAN", "PHRYGIAN", "LYDIAN", "LOCRIAN", "HARM MINOR", "MEL MINOR", "MAJOR PENTA", "MINOR PENTA", "BLUES", "WHOLE TONE", "HALF-WHOLE", "WHOLE-HALF", "CHROMATIC", "JUST MAJOR", "JUST MINOR", "DIATONIC", "HARM 8-16", "HARRISON 8", "RAST", "BAYATI", "HIJAZ", "SABA", "HUSAYNI", "SIKAH", "RAST, JUST", "SABA, JUST", "SLENDRO", "PELOG", "IN", "YO", "HIRAJOSHI", "IWATO", "KUMOI", "RYUKYU", "MIN'YO", "5 EQUAL", "7 EQUAL"};      /* on the SCALE page */
enum { SC_GROUPS = 7 }; static const char *const SC_GROUP[SC_GROUPS] = {"MODES", "WESTERN", "JUST", "MAQAM", "GAMELAN", "JAPAN", "EQUAL"}; static const u8 SC_FIRST[SC_GROUPS + 1] = {0,7,16,21,29,31,38,40};      /* its groups, and where each begins */
static const u16 T_JI_12[] = {0,1117,2039,3156,3863,4980,5825,7020,8137,8844,10176,10883,12000};
static const u16 T_JI_7L[] = {0,1117,2039,2669,3863,4980,5825,7020,8137,9331,9688,10883,12000};
static const u16 T_HARM16[] = {0,1050,2039,2975,3863,4708,5513,6283,7020,7726,8405,9059,9688,10296,10883,11450,12000};
static const u16 T_PARTCH[] = {0,215,533,845,1117,1506,1650,1824,2039,2312,2669,2941,3156,3474,3863,4175,4351,4708,4980,5196,5513,5825,6175,6487,6804,7020,7292,7649,7825,8137,8526,8844,9059,9331,9688,9961,10176,10350,10494,10883,11155,11467,11785,12000};
static const u16 T_PYTH[] = {0,1137,2039,2941,4078,4980,6117,7020,8156,9059,9961,11098,12000};
static const u16 T_MT_1_4[] = {0,760,1932,3103,3863,5034,5795,6966,7726,8897,10068,10829,12000};
static const u16 T_MT_1_3[] = {0,635,1896,3156,3791,5052,5687,6948,7583,8844,10104,10739,12000};
static const u16 T_MT_1_6[] = {0,886,1967,3049,3935,5016,5902,6984,7870,8951,10033,10918,12000};
static const u16 T_WERCK3[] = {0,902,1922,2941,3902,4980,5883,6961,7922,8883,9961,10922,12000};
static const u16 T_KIRN3[] = {0,922,1932,2941,3863,4980,5902,6966,7941,8897,9961,10883,12000};
static const u16 T_VALLOT[] = {0,941,1961,2980,3922,5020,5922,6980,7961,8941,10000,10902,12000};
static const u16 T_YOUNG2[] = {0,941,1961,2980,3922,5000,5922,6980,7961,8941,10000,10922,12000};
static const u16 T_SHRUTI[] = {0,902,1117,1824,2039,2941,3156,3863,4078,4980,5196,5902,6117,7020,7922,8137,8844,9059,9961,10176,10883,11098,12000};
static const u16 T_BP_JI[] = {0,1332,3018,4351,5825,7369,8844,10176,11650,13194,14669,16001,17687,19020};
static const u16 T_BP_ET[] = {0,1463,2926,4389,5852,7315,8778,10241,11704,13167,14630,16094,17556,19020};
static const tune_t TUNE_[TUNES] = {
    {"OWN", "The scale's own", 0, 0},
    {"JI-12", "Just, 12 notes", 12, T_JI_12},
    {"JI-7L", "Just, 7-limit", 12, T_JI_7L},
    {"HRM16", "Harmonics 16 to 32", 16, T_HARM16},
    {"PRTCH", "Partch, 43 notes", 43, T_PARTCH},
    {"PYTH", "Pythagorean", 12, T_PYTH},
    {"MT1/4", "1/4-comma meantone", 12, T_MT_1_4},
    {"MT1/3", "1/3-comma meantone", 12, T_MT_1_3},
    {"MT1/6", "1/6-comma meantone", 12, T_MT_1_6},
    {"WERCK", "Werckmeister III", 12, T_WERCK3},
    {"KIRN3", "Kirnberger III", 12, T_KIRN3},
    {"VALLO", "Vallotti", 12, T_VALLOT},
    {"YOUNG", "Young II", 12, T_YOUNG2},
    {"SHRUT", "Shruti, 22 notes", 22, T_SHRUTI},
    {"BP-JI", "Bohlen-Pierce, just", 13, T_BP_JI},
    {"BP-ET", "Bohlen-Pierce", 13, T_BP_ET},
    {"9EDO", "9 equal steps", 9, 0},
    {"10EDO", "10 equal steps", 10, 0},
    {"13EDO", "13 equal steps", 13, 0},
    {"14EDO", "14 equal steps", 14, 0},
    {"15EDO", "15 equal steps", 15, 0},
    {"16EDO", "16 equal steps", 16, 0},
    {"17EDO", "17 equal steps", 17, 0},
    {"18EDO", "18 equal steps", 18, 0},
    {"19EDO", "19 equal steps", 19, 0},
    {"20EDO", "20 equal steps", 20, 0},
    {"21EDO", "21 equal steps", 21, 0},
    {"22EDO", "22 equal steps", 22, 0},
    {"23EDO", "23 equal steps", 23, 0},
    {"24EDO", "24 equal steps", 24, 0},
    {"26EDO", "26 equal steps", 26, 0},
    {"27EDO", "27 equal steps", 27, 0},
    {"29EDO", "29 equal steps", 29, 0},
    {"31EDO", "31 equal steps", 31, 0},
    {"34EDO", "34 equal steps", 34, 0},
    {"36EDO", "36 equal steps", 36, 0},
    {"41EDO", "41 equal steps", 41, 0},
    {"53EDO", "53 equal steps", 53, 0},
};
static const char *const TN_LIST[TUNES] = {"SCALE'S OWN", "JUST 12", "JUST 7-LIM", "HARM 16-32", "PARTCH 43", "PYTHAGOREAN", "1/4 MEANTONE", "1/3 MEANTONE", "1/6 MEANTONE", "WERCKMEISTER", "KIRNBERGER", "VALLOTTI", "YOUNG II", "SHRUTI 22", "BOHLEN JUST", "BOHLEN EQUAL", "9 EQUAL", "10 EQUAL", "13 EQUAL", "14 EQUAL", "15 EQUAL", "16 EQUAL", "17 EQUAL", "18 EQUAL", "19 EQUAL", "20 EQUAL", "21 EQUAL", "22 EQUAL", "23 EQUAL", "24 EQUAL", "26 EQUAL", "27 EQUAL", "29 EQUAL", "31 EQUAL", "34 EQUAL", "36 EQUAL", "41 EQUAL", "53 EQUAL"};      /* on the TUNING page */
enum { TN_GROUPS = 5 }; static const char *const TN_GROUP[TN_GROUPS] = {"OWN", "JUST", "HISTORY", "OTHER", "EQUAL"}; static const u8 TN_FIRST[TN_GROUPS + 1] = {0,1,5,13,16,38};      /* its groups, and where each begins */
