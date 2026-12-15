// Hand-drawn sprites. One character is one pixel; see gfx_init() for the key.
// 1-4 fur dark to cream, 5 mask, 6 nose, A/a accent colour.
#include "art.h"

const char ART_HEAD[] =
"........22222222........\n"
".....22222221122222.....\n"
"....2222222211222222....\n"
"...222222222112222222...\n"
"..22244444221144444222..\n"
"..24455555441555555442..\n"
".2445555555515555555542.\n"
".2455555555555555555554.\n"
".4455555555555555555554.\n"
"444555555555455555555544\n"
"444455555544444555555444\n"
".4444555444666445555444.\n"
"..44444444466644444444..\n"
"....4444444464444444....\n"
"......444444444444......\n"
"........44444444........";
const char ART_HEAD_BACK[] =
"........22222222........\n"
".....22222222222222.....\n"
"....2222222222222222....\n"
"...222222222222222222...\n"
"..22222222222222222222..\n"
"..22222222222222222222..\n"
".2222222222222222222222.\n"
".2222222222222222222222.\n"
".2222222222222222222222.\n"
"422222222222222222222224\n"
"442222222222222222222244\n"
".4222222222222222222224.\n"
"..22222222222222222222..\n"
"....1122222222222211....\n"
"......111111111111......\n"
"........11111111........";
const char ART_EAR[] =
".444...\n"
"41114..\n"
"411554.\n"
"4155554\n"
"4155511\n"
".415511";
const char ART_EAR_FLAT[] =
".......\n"
"4444...\n"
"411144.\n"
".411114\n"
"..41111\n"
"....111";
const char ART_EYE[] =
".WW.\n"
"WWWW\n"
"WWWW\n"
"WWWW\n"
".WW.";
const char ART_EYE_WIDE[] = ".WWW.\nWWWWW\nWWWWW\nWWWWW\nWWWWW\n.WWW.";
const char ART_EYE_BLINK[] = "....\n....\n4444\n....";
const char ART_EYE_HAPPY[] = "....\n.44.\n4..4\n....";
const char ART_EYE_SLEEP[] = "....\n....\n4..4\n.44.";
const char ART_EYE_DIZZY[] = "W..W\n.WW.\n.WW.\nW..W";
const char ART_EYE_SQUINT[] = "W...\n.WW.\n...W\n.WW.\nW...";
const char ART_MOUTH_O[] = "KK\nKK";
const char ART_MOUTH_SMILE[] = "KK";
const char ART_MOUTH_CHEW[] = "KKK";
const char ART_MOUTH_FLAT[] = "KK";
const char ART_MOUTH_WHISTLE[] = ".KK\n.KK";

const Hat hats[HATS] = {
    {0},
    { // beanie
    ".......WW.......\n"
    "......WWWw......\n"
    ".....AAAAAa.....\n"
    "...AAAAAAAAAa...\n"
    "..AAAAAAAAAAaa..\n"
    ".AAAAAAAAAAAaaa.\n"
    ".WWwWWwWWwWWwWw.\n"
    ".WWwWWwWWwWWwWw.", 4, 0 },
    { // straw
    ".......CCCCCC.......\n"
    ".....CCCCCCCCcc.....\n"
    ".....CCcCCCcCcc.....\n"
    ".....AAAAAAAAaa.....\n"
    "..CCCCcCCCcCCCcCcc..\n"
    "CCCcCCCcCCCcCCCcCCcc\n"
    "..cccccccccccccccc..", 4, 0 },
    { // party
    ".....WW.....\n"
    "....WWWW....\n"
    ".....WA.....\n"
    "....AAAa....\n"
    "....YAAa....\n"
    "...AAAAYa...\n"
    "...AAYAAa...\n"
    "..AAAAAAaa..\n"
    "..AWAAYAWa..\n"
    ".AAAAAAAAaa.", 2, 0 },
    { // flower
    "..PP.PP..\n"
    ".PPPPPPP.\n"
    ".PPYYYPP.\n"
    "..PYYyP..\n"
    ".PPYyyPP.\n"
    ".PPPPPPp.\n"
    "..Pp.pp..\n"
    "...gg....", 4, 6 },
    { // boat
    "........WW........\n"
    ".......WWWw.......\n"
    "......WkWWww......\n"
    ".....WWWWkWww.....\n"
    "....WWkkWWWkww....\n"
    "...WWWWWWkWWwww...\n"
    "..WWWkkWWWWkkwww..\n"
    ".WWWWWWWWWWWWwwww.\n"
    "RRRRRRRRRRRRRRrrrr\n"
    "rrrrrrrrrrrrrrrrrr", 4, 0 },
    { // cone
    "......OO......\n"
    "......OO......\n"
    ".....OOOo.....\n"
    ".....WWWw.....\n"
    "....WWWWww....\n"
    "....OOOOoo....\n"
    "...OOOOOOoo...\n"
    "...WWWWWWww...\n"
    "..WWWWWWWWww..\n"
    "..OOOOOOOOoo..\n"
    "OOOOOOOOOOOooo", 3, 0 },
    { // pan
    "...SSSSSSSSss.......\n"
    "..SSSSSSSSSSss......\n"
    "..SWSSSSSSSSss......\n"
    "..SWSSSSSSSSss......\n"
    "..SSSSSSSSSSss......\n"
    ".SSSSSSSSSSSSsstttt.\n"
    ".ssssssssssssss..ttt", 4, 2 },
    { // mushroom
    "......RRRRRR......\n"
    "....RRRRRRWWRr....\n"
    "...RWWRRRRWWRRr...\n"
    "..RRWWRRRRRRRRrr..\n"
    ".RRRRRRRWWRRRRRrr.\n"
    ".RRRRRRRWWRRRWRrr.\n"
    "..rrrrrrrrrrrrrr..\n"
    "....CCCCCCcccc....", 4, 0 },
    { // crown
    "Y....YY....y\n"
    "YY..YYYy..yy\n"
    "YYYYYYYYYyyy\n"
    "YYBYYRRYYByy\n"
    "YYYYYRRYYYyy\n"
    "yyyyyyyyyyyy", 3, 0 },
    { // top
    "..kkkkkkkkKK..\n"
    "..kkkkkkkkKK..\n"
    "..kkkkkkkkKK..\n"
    "..kkkkkkkkKK..\n"
    "..AAAAAAAAaa..\n"
    "..AAAAAAAAaa..\n"
    "kkkkkkkkkkKKKK", 3, 0 },
    { // prop
    ".SSSS....SSSS...\n"
    "..SSSSssSSSS....\n"
    "......YY........\n"
    "....RRYYBB......\n"
    "...RRRYYBBB.....\n"
    "..RRRYYYYBBb....\n"
    "..RRRYYYYBBb....\n"
    "..ggggggggggggg.", 4, 0 },
    { // frog
    "..GGG......GGG..\n"
    ".GWWWG....GWWWG.\n"
    ".GWKWG....GWKWG.\n"
    ".GGGGGGGGGGGGGG.\n"
    "GGGGGGGGGGGGGGGg\n"
    "GPPGGKGGGGKGGPPg\n"
    "GGGGGGKKKKGGGGgg\n"
    ".gggggggggggggg.", 5, 0 },
    { // night
    ".......AAAAAA.....\n"
    ".....AAAAAAAAAA...\n"
    "...WWWWWWWWWWWWW..\n"
    "..AAAAAAAAAAAAAAa.\n"
    ".AAAA.WWWWWWWWWWWw\n"
    ".WWW..AAAAAAAAAAAa\n"
    ".AA..WWWWWWWWWWWWW\n"
    "WWW..WwWwWwWwWwWwW\n"
    "WWW...............", 4, -2 },
    { // egg
    "......YYY.......\n"
    "....WYYYYYW.....\n"
    "..WWWYWYYYWWW...\n"
    ".WWWWYYYYyWWWWW.\n"
    "WWWWWWyyyWWWWWWw\n"
    ".WWWwwwwwwwwWWw.\n"
    ".WW..........W..\n"
    "..W.............", 4, 1 },
    { // pigeon
    "........ssss..\n"
    ".......ssssss.\n"
    ".......ssOsssY\n"
    ".......ggssss.\n"
    "s.....gvvgss..\n"
    "ssSSSSSvvSss..\n"
    ".sSSSSSSSSSs..\n"
    "..sSSssssSSs..\n"
    "...sSSSSSSs...\n"
    "....OO.OO.....", 1, 1 },
};

const Neck necks[NECKS] = {
    {0},
    { // scarf
    "..AAAAAAAAAAa..\n"
    ".AAAAAAAAAAaaa.\n"
    "..aaaaaaaaaaa..\n"
    "...AAa.........\n"
    "...AAa.........\n"
    "...WaW.........", 15, 0 },
    { // bowtie
    "AA.....Aa\n"
    "AAAA.AAAa\n"
    "AAAAaAAAa\n"
    "AAAA.AAAa\n"
    "AA.....Aa", 15, 1 },
    { // bandana
    ".AAAAAAAAAAAa.\n"
    "..AAWAAAAWAa..\n"
    "...AAAAAAAa...\n"
    "....AAWWAa....\n"
    ".....AAAa.....\n"
    "......Aa......", 15, 0 },
    { // tie
    "WWW.WWW\n"
    ".WWAWW.\n"
    "..AAa..\n"
    "..AAa..\n"
    ".AAAAa.\n"
    ".AAAAa.\n"
    "..AAa..\n"
    "...a...", 15, 2 },
    { // bell
    ".AAAAAAAAAAa.\n"
    "..aaYYYYaaa..\n"
    "....YYYy.....\n"
    "....YKKy.....", 15, 1 },
    { // lei
    "..P..Y..B..P...\n"
    ".PWPYWYBWBPWPY.\n"
    "..PP.YY.BB.PP..\n"
    "...P..Y..B.....", 15, 0 },
};

const char *const loot_art[LOOT] = {
    // sock
    "..WWWW...\n"
    "..RRRR...\n"
    "..WWWW...\n"
    "..RRRr...\n"
    "..WWWw...\n"
    ".RRRRr...\n"
    "RRRRrrWWW\n"
    ".WWWwwWWw",
    // sock2
    "..BBBB...\n"
    "..BBBB...\n"
    "..YYYY...\n"
    "..BBBb...\n"
    "..BBBb...\n"
    ".BBBBb...\n"
    "YBBBbbBBB\n"
    ".YBBbbBBb",
    // boot
    "TTTTT....\n"
    "TtTtT....\n"
    "TTTTt....\n"
    "TTTTt....\n"
    "TTTTt....\n"
    "TTTTTTT..\n"
    "TTTTTTTTt\n"
    "kkkkkkkkk\n"
    "kk.kk.kk.",
    // spoon
    "........SS.\n"
    ".......SWSS\n"
    ".......SSSs\n"
    "......sSSs.\n"
    ".....ss....\n"
    "....ss.....\n"
    "...ss......\n"
    "..ss.......\n"
    "ss.........",
    // semi
    ".VVVV.\n"
    "VVVVvv\n"
    "VVVVvv\n"
    ".vvvv.\n"
    "......\n"
    ".VVVV.\n"
    "VVVVvv\n"
    ".VVVvv\n"
    "..Vvv.\n"
    ".vv...\n"
    "vv....",
    // key
    ".YYYY......\n"
    "YYYYYY.....\n"
    "YY..YYYYYYY\n"
    "YY..YYyyyyy\n"
    "yYYYYy.Yy.y\n"
    ".yyyy..y..y",
    // duck
    ".....YYYY..\n"
    "....YYYYYY.\n"
    "....YYKYOOO\n"
    "....YYYYOO.\n"
    "Y...YYYYY..\n"
    "YYYYYYYYYY.\n"
    "YYYYyyyYYY.\n"
    ".YYYYYYYy..\n"
    "..yyyyyy...",
    // bone
    "....wwwW....\n"
    "..wWWWWWw...\n"
    ".wWKWWWWWw..\n"
    "wWWWWWWWw...\n"
    ".wWWWWWw....\n"
    "...w.w.w.w..\n"
    "..wwwwwwwwww\n"
    "...w.w.w.w..\n"
    "............",
    // marble
    "...HHHHH...\n"
    "..HWWHHHHh.\n"
    ".HWWHHBBHhh\n"
    ".HWHHBBRRhh\n"
    ".HHHBBRRHhh\n"
    ".HHBBRRHHhh\n"
    "..HBRRHHhh.\n"
    "...hhhhhh..",
    // floppy
    "bbSSSSSSbb\n"
    "bbSSkkSSbb\n"
    "bbSSkkSSbb\n"
    "bbbbbbbbbb\n"
    "bbbbbbbbbb\n"
    "bWWWWWWWWb\n"
    "bWwwwwwwWb\n"
    "bWWWWWWWWb\n"
    "bWwwwwwwWb",
    // cookie
    "...CCC...\n"
    ".CCTCCCc.\n"
    "CCCCCCTCc\n"
    "CTCCtCCCc\n"
    "CCCCCCCCc\n"
    "CCtCCTCcc\n"
    ".CCCCCcc.\n"
    "..ccccc..",
    // usb
    "..SSSS..\n"
    "..SkkS..\n"
    "..SSSS..\n"
    ".GGGGGG.\n"
    ".GGWWGg.\n"
    ".GGWWGg.\n"
    ".GGGGGg.\n"
    ".GGGGgg.\n"
    "..gggg..",
    // bulb
    "..YYYY..\n"
    ".YYWWYY.\n"
    "YYWYYYYy\n"
    "YYYYYYYy\n"
    "YYYyyYYy\n"
    ".YYyyYy.\n"
    "..YyyY..\n"
    "..ssss..\n"
    "..SSSS..\n"
    "...ss...",
    // mug
    "WWWWWWWw...\n"
    "wTTTTTTw...\n"
    "WWWWWWWwww.\n"
    "WWRWRWWw.Ww\n"
    "WRRRRRWw..w\n"
    "WWRRRWWw.Ww\n"
    "WWWRWWWwww.\n"
    "WWWWWWWw...\n"
    ".wwwwww....",
    // cactus
    "....PP.....\n"
    "...GGGg....\n"
    "GG.GGGg....\n"
    "GG.GWGg.GG.\n"
    "GGGGGGg.GG.\n"
    ".GGGGGGGGg.\n"
    "...GWGGgg..\n"
    "...GGGg....\n"
    "..OOOOOOo..\n"
    "...OOOOo...\n"
    "...OOOOo...",
    // teapot
    "......OO......\n"
    "....PPPPPp....\n"
    "P..PPPPPPPppp.\n"
    "PP.PPWPPPPp..p\n"
    ".PPPWPPPPPp..p\n"
    "..PPPPPPPPp.pp\n"
    "...PPPPPPPppp.\n"
    "....PPPPPpp...\n"
    "....pppppp....",
    // gem
    "..HHHHHHHH..\n"
    ".HWWHHHHHhh.\n"
    "HHHHHHHHhhhh\n"
    ".hHHWHHhhhh.\n"
    "..hHHHHhhh..\n"
    "...hHHhhh...\n"
    "....hhhh....\n"
    ".....hh.....",
    // pizza
    "TTTTTTTTTTTT\n"
    "CYYYYYYYYYYc\n"
    ".YYRRYYYYYy.\n"
    ".YYRRYYRRYy.\n"
    "..YYYYYRRy..\n"
    "..YYYRRYYy..\n"
    "...YYRRYy...\n"
    "...YYYYYy...\n"
    "....YYYy....\n"
    ".....Yy.....\n"
    ".....y......",
    // alarm
    ".RR....RR.\n"
    "RRRRRRRRRr\n"
    ".RWWWWWWr.\n"
    "RRWWKWWWRr\n"
    "RWWWKWWWWr\n"
    "RWWWKKKWWr\n"
    "RWWWWWWWWr\n"
    ".RWWWWWWr.\n"
    "..RRRRrr..\n"
    ".RR....rr.",
    // cursor
    "W.......\n"
    "WW......\n"
    "WkW.....\n"
    "WkkW....\n"
    "WkkkW...\n"
    "WkkkkW..\n"
    "WkkkkkW.\n"
    "WkkkWWWW\n"
    "WkWkkW..\n"
    "WW.WkkW.\n"
    "W...WW..",
    // mail
    "WWWWWWWWWWRR\n"
    "WwWWWWWWWRRR\n"
    "WWwWWWWWwwRR\n"
    "WWWwWWWwWWWw\n"
    "WWWWwwwWWWWw\n"
    "WWWWWWWWWWWw\n"
    "WWWWWWWWWWWw\n"
    "wwwwwwwwwwww",
    // trophy
    ".YYYYYYYYy.\n"
    "YYYWYYYYyyY\n"
    "Y.YWYYYYy.Y\n"
    "YYYWYYYYyyy\n"
    "..YYYYYYy..\n"
    "...YYYYy...\n"
    "....YYy....\n"
    ".....y.....\n"
    "...tttttt..\n"
    "...tttttt..",
    // esc
    ".SSSSSSSSSS.\n"
    "SWWWWWWWWWWS\n"
    "SWKKWKKWKKWS\n"
    "SWKWWKWWKWWS\n"
    "SWKKWWKWKWWS\n"
    "SWKWWWKWKWWS\n"
    "SWKKWKKWKKWS\n"
    "SWWWWWWWWWWS\n"
    "sSSSSSSSSSSs\n"
    ".ssssssssss.",
    // moon
    "....CCCC..\n"
    "..CCCCC...\n"
    ".CCCcC....\n"
    ".CCCC.....\n"
    "CCcCC.....\n"
    "CCCCC.....\n"
    "CCCCCC...C\n"
    ".CCcCCCCCC\n"
    ".CCCCCcCc.\n"
    "..cCCCCc..\n"
    "....ccc...",
};

const char ART_BROOM[] =
    ".tt.....\n"
    ".tt.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    ".TT.....\n"
    "RRRR....\n"
    "CCCCC...\n"
    "CCcCCc..\n"
    "CcCCcCC.\n"
    "CCcCcCCc";

const char ART_BROOM_STRAW[] =
    "RRRR...\n"
    "CCCCC..\n"
    "CCcCCc.\n"
    "CcCCcCC";

const char ART_LAPTOP[] =
    ".......SSSSSSS\n"
    "......SSHHHHHS\n"
    "......SHHHHHHS\n"
    ".....SSHHHHHHS\n"
    ".....SHHHHHHSS\n"
    "....SSSSSSSSS.\n"
    "SSSSSSSSSSSs..\n"
    "ssssssssssss..";

const char ART_GLASSES[] =
    ".YYYY....YYYY.\n"
    "YY..YYYYYY..YY\n"
    "Y....Y..Y....Y\n"
    "Y....Y..Y....Y\n"
    "YY..YY..YY..YY\n"
    ".YYYY....YYYY.";

const char ART_BOX[] =
    "...cccccccccc......cccccccccc...\n"
    "..cCCCCCCCCCCc....cCCCCCCCCCCc..\n"
    ".cCCCCCCCCCCCCc..cCCCCCCCCCCCCc.\n"
    "tTTTTTTTTTTTCCCCCCTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTCCCCCCTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTCCCCCCTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTCCCcCcTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTkkkkkkTTTTTTTTTTTTkkkkkkTTTt\n"
    "TTTTkkkkkkTTTTTTTTTTTTkkkkkkTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTRTTTTTTTTTTTTTTTTTTTTTTkTTkTTt\n"
    "TRRRTTTTTTTTTTTTTTTTTTTTkkkkkkTt\n"
    "TTRTTTTTTTTTTTTTTTTTTTTTTkTTkTTt\n"
    "TTRTTTTTTTTTTTTTTTTTTTTTTkTTkTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTt\n"
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTtt\n"
    "tttttttttttttttttttttttttttttttt";

const char ART_BALLOON[] =
    "....AAAAAA....\n"
    "..AAAAAAAAAA..\n"
    ".AAWWAAAAAAAa.\n"
    ".AWWAAAAAAAAa.\n"
    "AAWAAAAAAAAAaa\n"
    "AAAAAAAAAAAAaa\n"
    "AAAAAAAAAAAAaa\n"
    "AAAAAAAAAAAAaa\n"
    ".AAAAAAAAAAaa.\n"
    ".AAAAAAAAAAaa.\n"
    "..AAAAAAAAaa..\n"
    "...AAAAAAaa...\n"
    "....AAAAaa....\n"
    ".....aaaa.....\n"
    "......aa......\n"
    ".....aaaa.....";

const char ART_UMBRELLA[] =
    "............tt............\n"
    ".........AAAWWWaa.........\n"
    "......AAAAAWWWWWAaaa......\n"
    "....AAAAAAAWWWWWAAAaaa....\n"
    "..WWAAAAAAWWWWWWWAAAaaWW..\n"
    ".WWWWAAAAAWWWWWWWAAAaWWWW.\n"
    "WWWWWAAAAAWWWWWWWAAAaWWWWW\n"
    "WW.WWW.AAA.WWWWW.AAA.WW.WW";

const char ART_BOOMBOX[] =
    "....ssssssssss....\n"
    "...s..........s...\n"
    "kkkkkkkkkkkkkkkkkk\n"
    "kSSSkkAAAAAAkkSSSk\n"
    "SSsSSkAWWWWAkSSsSS\n"
    "SsKsSkAAAAAAkSsKsS\n"
    "SSsSSkkYkRkGkSSsSS\n"
    "kSSSkkkkkkkkkkSSSk\n"
    "kkkkkkkkkkkkkkkkkk";

const char ART_TENT[] =
    "..................YY..................\n"
    ".................AAaa.................\n"
    "................AAAAaa................\n"
    "...............AAAAAaaa...............\n"
    "..............AAAAAAaaaa..............\n"
    ".............AAAAAKKaaaaa.............\n"
    "............AAAAAKKKKaaaaa............\n"
    "...........AAAAAAKKKKaaaaaa...........\n"
    "..........AAAAAAKKKKKKaaaaaa..........\n"
    ".........AAAAAAKKKKKKKKaaaaaa.........\n"
    "........AAAAAAAKKKKKKKKaaaaaaa........\n"
    ".......AAAAAAAKKKKKKKKKKaaaaaaa.......\n"
    "......AAAAAAAKKKKKKKKKKKKaaaaaaa......\n"
    ".....AAAAAAAAKKKKKKKKKKKKaaaaaaaa.....\n"
    "....AAAAAAAAKKKKKKKKKKKKKKaaaaaaaa....\n"
    "...AAAAAAAAKKKKKKKKKKKKKKKKaaaaaaaa...\n"
    "..AAAAAAAAAKKKKKKKKKKKKKKKKaaaaaaaaa..\n"
    ".AAAAAAAAAKKKKKKKKKKKKKKKKKKaaaaaaaaa.";

const char ART_FIRE1[] =
    ".....R....\n"
    "....RR....\n"
    "...RROR...\n"
    "..RROOR.R.\n"
    ".RROOYORR.\n"
    ".ROOYYOOR.\n"
    ".ROYWWYOR.\n"
    "..OYWWYO..\n"
    "tTTtTTtTTt\n"
    ".tt.TT.tt.";

const char ART_FIRE2[] =
    "....R.....\n"
    "..R.RR....\n"
    "..RRORR...\n"
    ".RROOOR...\n"
    ".ROYOORRR.\n"
    "RROYYOOOR.\n"
    ".ROYWWYOR.\n"
    "..OYWWYO..\n"
    "tTTtTTtTTt\n"
    ".tt.TT.tt.";

const char ART_MALLOW[] =
    ".......WW\n"
    "......WWW\n"
    ".....tWW.\n"
    "....t....\n"
    "...t.....\n"
    "..t......\n"
    ".t.......";

const char ART_BOWL[] =
    "HHHHHHHHHHHHHH\n"
    "BBBBHHBBBBHHBB\n"
    ".bbbbbbbbbbbb.\n"
    "..bbbbbbbbbb..\n"
    "...bbbbbbbb...";

const char ART_COTTON[] =
    "...PPPPP..\n"
    ".PPPWPPPP.\n"
    "PPWWPPPPPp\n"
    "PPWPPPPPPp\n"
    "PPPPPPPPpp\n"
    ".PPPPPPpp.\n"
    "..PPPppp..\n"
    "....WW....\n"
    "....Ww....\n"
    "....Ww....";

const char ART_BERRY[] =
    "...gg...\n"
    ".GgGgGg.\n"
    ".RRRRRR.\n"
    "RRCRRCRr\n"
    "RRRRRRRr\n"
    ".RCRRCr.\n"
    "..RRRr..\n"
    "...rr...";

const char ART_DONUT[] =
    "..PPPPPP..\n"
    ".PPYPPWPP.\n"
    "PPPPPPPPBp\n"
    "PWPP..PPPp\n"
    "PPPP..PYPp\n"
    "CPBPPPPPpc\n"
    ".CCPPPPcc.\n"
    "..cccccc..";

const char ART_SACK[] =
    "...tt....\n"
    "..CttC...\n"
    "...tt....\n"
    "..TTTT...\n"
    ".TTTTTTt.\n"
    "TTTTTTTTt\n"
    "TTTYYTTTt\n"
    "TTTYYTTTt\n"
    "TTTTTTTtt\n"
    ".TTTTTtt.";

const char ART_BRIEFCASE[] =
    "....ttt....\n"
    "...t...t...\n"
    "TTTTTTTTTTT\n"
    "TTTTTTTTTTt\n"
    "ttttYYttttt\n"
    "TTTTYYTTTTt\n"
    "TTTTTTTTTTt\n"
    "TTTTTTTTTtt";

const char ART_FISH[] =
    "..BBBB..B\n"
    ".BBBBBBBB\n"
    "BKBBBBBbb\n"
    "BBBHHHbbb\n"
    ".HHHHbb.b\n"
    "...bb....";

const char ART_HEART[] =
    ".RR.RR.\n"
    "RWRRRRr\n"
    "RRRRRRr\n"
    ".RRRRr.\n"
    "..RRr..\n"
    "...r...";

const char ART_NOTE1[] =
    "..WWW\n"
    "..W.W\n"
    "..W.W\n"
    ".WW.W\n"
    "WWWWW\n"
    ".W.WW";

const char ART_NOTE2[] =
    ".W..\n"
    ".WW.\n"
    ".W.W\n"
    ".W..\n"
    "WW..\n"
    "WW..";

const char ART_Z[] =
    "WWWW\n"
    "..W.\n"
    ".W..\n"
    "WWWW";

const char ART_STAR[] =
    "...Y...\n"
    "...Y...\n"
    "..YYY..\n"
    "YYYWYYY\n"
    "..YYY..\n"
    "...Y...\n"
    "...Y...";

const char ART_SWEAT[] =
    "..H\n"
    ".HH\n"
    "HHH\n"
    "HHh\n"
    ".h.";

const char ART_PUFF1[] =
    "..WW..\n"
    ".WWWW.\n"
    "WWWWWw\n"
    ".WWWw.";

const char ART_PUFF2[] =
    ".W..\n"
    "WWw.\n"
    ".w..";

const char ART_CRUMB[] =
    "CC\n"
    "Cc";

const char ART_BUBBLE[] =
    "...WWWWWWWWW...\n"
    ".WWWWWWWWWWWWW.\n"
    ".WWWWWWWWWWWWW.\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWW\n"
    "WWWWWWWWWWWWWWw\n"
    ".WWWWWWWWWWWWw.\n"
    ".wWWWWWWWWWWww.\n"
    "...wWWWwwwww...\n"
    "....WWw........\n"
    "....Ww.........\n"
    "....w..........";

const char ART_SYM_BANG[] =
    "RRR\n"
    "RRR\n"
    "RRR\n"
    "RRr\n"
    ".R.\n"
    "...\n"
    "RRr\n"
    "RRr";

const char ART_SYM_WHAT[] =
    ".bbb.\n"
    "bb.bb\n"
    "...bb\n"
    "..bb.\n"
    "..b..\n"
    ".....\n"
    "..b..";

const char ART_SYM_DOTS[] =
    "KK.KK.KK\n"
    "KK.KK.KK";

const char ART_SYM_HEART[] =
    ".RR.RR.\n"
    "RRRRRRR\n"
    "RRRRRRr\n"
    ".RRRRr.\n"
    "..RRr..\n"
    "...r...";

const char ART_SYM_X[] =
    "RR..RR\n"
    ".RRRR.\n"
    "..RR..\n"
    ".RRRR.\n"
    "RR..RR";

const char ART_SYM_FISH[] =
    ".BBB..B\n"
    "BKBBBBB\n"
    "BBBBBbb\n"
    ".bbb..b";

const char ART_SYM_BULB[] =
    ".YYYY.\n"
    "YYWYYY\n"
    "YYYYYy\n"
    ".YYYy.\n"
    "..ss..\n"
    "..ss..";

const char ART_SYM_MOON[] =
    "..YYY.\n"
    ".YYY..\n"
    ".YYY..\n"
    ".YYYYY\n"
    "..YYY.";

const char ART_TINY[] =
    ".44....44.\n"
    "4154..4514\n"
    "4522222254\n"
    ".22212222.\n"
    "2455145542\n"
    "4W5554W554\n"
    "445W445W44\n"
    ".44466444.\n"
    "..444444..\n"
    "...2222...\n"
    "..224422..\n"
    "..15..51..";

const char ART_RECEIPT[] =
    "WWWWWWW\n"
    "WkkkkkW\n"
    "WWWWWWW\n"
    "WkkkWkW\n"
    "WkkWWkW\n"
    "WWWWWWW\n"
    "WkkkkkW\n"
    "WWWWWWW\n"
    "W.W.W.W";

const char ART_UFO[] =
    "...........HHHHHH...........\n"
    ".........HHWHHHHHHh.........\n"
    "........HHWHHHHHHHhh........\n"
    "........HHHHHHHHHHhh........\n"
    "....SSSSSSSSSSSSSSSSSSss....\n"
    ".SSSSSSSSSSSSSSSSSSSSSSSsss.\n"
    "SSYYSSSSYYSSSSYYSSSSYYSSssss\n"
    ".sssssssssssssssssssssssss..\n"
    ".....ssssssssssssssssss.....";

const char ART_BALLOON_S[] =
    "..AAAA..\n"
    ".AWWAAa.\n"
    "AAWAAAaa\n"
    "AAAAAAaa\n"
    "AAAAAAaa\n"
    ".AAAAaa.\n"
    "..AAaa..\n"
    "...aa...";

const char ART_COTTON_S[] =
    ".PP..\n"
    "PPPp.\n"
    ".Ppp.\n"
    "..W..\n"
    "..W..";

const char ART_PAW[] =
    ".555.\n"
    "55555\n"
    "55555";

const char ART_PIGEON[] =
    "........ssss..\n"
    ".......ssssss.\n"
    ".......ssOsssY\n"
    ".......ggssss.\n"
    "s.....gvvgss..\n"
    "ssSSSSSvvSss..\n"
    ".sSSSSSSSSSs..\n"
    "..sSSssssSSs..\n"
    "...sSSSSSSs...\n"
    "....OO.OO.....";

const char ART_BOBBER[] =
    ".RR.\n"
    "RRRr\n"
    "WWWw\n"
    ".ww.";
