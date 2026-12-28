// Schnittplan der Mitte: Strophe 1, Drop 1 zweite Hälfte und Roller, Strophe 2, Brücke, letzter Drop. Jede Zeile hängt an einer Textzeile.
// Zwischen zwei Zimmerbildern nur HART (es wird nur eins gerechnet). um({...},hb): hb und a müssen denselben Rest durch 4 haben, sonst laufen die Körner neben dem Beat.
#pragma once
constexpr double raveAb(double a,int k){double m=a;while(m>=4)m-=4;return (m+4*k)*60/172.59;} // Einstieg in den Rave (LAGE, Anker Schlag 8), der im Beat bleibt; k: Takte später
#define RAVE(c,a,k) c,nullptr,raveAb(a,k),1
static const Cut PLAN_S[]={
  {-90,-87.5, 0,"neu/innen_einstieg",1.0,1, HART,0,-.3f,HAND},
  {-87.5,-85.5,0,"neu/mk4333",1.2,.7,           HART,0,-.8f,HAND},                      // „Both fell in love, I ain't slept since“: Licht wischt vorbei
  {-85.5,-80, ZIMMER(9),                        HART,0,.4f},                            // „I ain't slept since they met“: er wach vor dem Fenster
  {-80,-76.5, ZIMMER(38),                       HART,0,.7f},                            // „a room that I let“: das Zimmer
  {-76.5,-74, 0,"neu/mk303",.6,.6,              HART,0,-.4f,HAND,1.15f,.45f,.42f},      // „Two little lovers“
  {-74,-72,   ZIMMER(37),                       HART,0,.3f},                            // Kleiderhaufen, Fensterlicht
  {-72,-70,   0,"neu/px7231380",3.2,1,          HART,0,-.5f,HAND,1.3f,.5f,.5f},         // „deep in debt“: der Schein
  {-70,-69,   ZIMMER(20),                       HART,0,2.1f},                           // der tätowierte Arm, noch leer
  {-69,-64,   ZIMMER(36),                       HART,0,.5f},                            // Glas, Handy
  {-64,-62,   0,"neu/mk101048",1.6,1,           HART,0,-.6f,HAND|NEON,1.25f,.5f,.40f},   // „She likes to talk“: sie in der Zelle
  {-62,-61,   0,"neu/mk1388",.5,1,              HART,0,0,HAND},                         // „he won't let her finish“: er fällt ihr ins Wort
  {-61,-59.25,0,"neu/mk101048",3.2,1,           HART,0,-.6f,HAND|NEON,1.45f,.5f,.36f},
  um({-59.25,-56,ZIMMER(26),                    HART,0,.2f},-35.25),                     // „Both want forever“: dazwischen er
  {-56,-53.5, 0,"neu/mk343",.30,.8,             LICHT,1.4,-.3f,0,1.15f,.5f,.45f},       // „Both want forever“
  {-53.5,-51, 0,"neu/innen_rasen",2.0,.7, HART,0,-.85f,HAND},
  {-51,-48,   ZIMMER(28),                       SCHATTEN,1.4,.4f}};
static const Cut PLAN_R[]={
  // Drop 1, zweite Runde: jetzt sind sie überall
  {32,34.5,   ZIMMER(9),                        HART,0,.3f},
  {34.5,36,   0,"neu/mk4344",2.6,1,             HART,0,0,HAND|NACHZUG,1.25f,.4f,.6f},
  {36,38,     ZIMMER(24),                       HART,0,.2f},
  {38,39.5,   0,"neu/mk46893",.4,1,             HART,0,-.2f,HAND,1.1f},                  // „Mandy loves Charlie“
  {39.5,40.5, 0,"neu/mk33901",9.0,1,            HART,0,0,HAND|RUCK},
  {40.5,43,   ZIMMER(34),                       HART,0,0},                              // „Charlie loves Mandy“
  {43,44,     0,"neu/mk332",1.4,1,              HART,0,0,HAND|NACHZUG},
  {44,46.5,   5,"neu/mk344",2.6,1,              HART,0,.2f},                            // „Nobody loves me“: die zwei laufen über ihn hinweg
  {46.5,48,   ZIMMER(27),                       HART,0,.3f},
  bogen({48,50.5,ZIMMER(3),                        HART,0,0},0),                            // von oben: es wirft ihn hoch
  {50.5,52,   0,"neu/ecstasy_usaf_2000",235.5,1,HART,0,0,HAND,1.35f,.5f,.4f},
  {52,54,     RAVE(46,52,1),                    HART,0,0},
  {54,56,     0,"neu/mk303",3.0,1,              HART,0,-.8f,HAND|GLATT,1.15f,.45f,.4f},       // „They get da night“
  {56,58.5,   0,"neu/nachtbus_253",432.0,1.4,   HART,0,0,HAND|NACHZUG},
  {58.5,60,   0,"neu/mk3918",7.4,1,             HART,0,.6f,HAND},
  um({60,64,  ZIMMER(28),                       LICHT,1.8,.2f},412),                    // „I get da morning sun“
  // Roller, ohne Text: die Nacht holt ihn zurück
  {64,66.5, RAVE(53,64,1), HART,0,0},
  {66.5,68,   0,"neu/mk341",3.4,1,              HART,0,0,HAND|NACHZUG,1.1f},
  bogen({68,70.5,ZIMMER(27),                       HART,0,.3f},0),
  {70.5,72,   0,"neu/mk332",4.6,1,              HART,0,0,HAND},
  {72,74.5, 0,"neu/innen_spalt_weiss",2.4,1, HART,0,-.3f,HAND},
  {74.5,76,   0,"neu/mk4333",4.2,.8,            RUTSCH,0,-.7f,HAND},
  {76,76.75,  ZIMMER(26),                       HART,0,0,0,1,.5f,.5f,.45f,.45f,.75f,.15f,1.5f}, // derselbe Kopf wie vor dem Drop
  {76.75,78,  0,"neu/mk1388",1.7,1,             HART,0,-.7f,HAND|NACHZUG},
  {78,80, 0,"neu/innen_sturm",1.0,1, HART,0,-.35f,HAND,1.2f,.5f,.42f},
  {80,82.5, RAVE(54,80,2), HART,0,0},
  {82.5,84,   0,"neu/mk20917",1.0,1,             HART,0,-1.2f,HAND},
  {84,86.5,   0,"neu/mk51801",.3,1,            HART,0,-.2f,HAND,1.15f},                    // echtes Pulver: die beiden prallen aufeinander
  {86.5,88,   0,"neu/mk33901",12.0,1,           HART,0,0,HAND|NACHZUG,1.2f},
  {88,89.5, 0,"neu/innen_rasen",3.4,1, HART,0,-.4f,HAND},
  {89.5,90.5, 0,"neu/mk343",2.5,1,              HART,0,-.4f,HAND|RUCK,1.25f,.5f,.42f},
  {90.5,92,   ZIMMER(35),                       HART,0,.1f},                              // vom Fußende: jetzt auch die Beine
  {92,95.5,   ZIMMER(19),                       HART,0,.2f},                              // Luft holen
  {95.5,96.2, -1,nullptr,0,1,                   HART,0,0}};
static const Cut PLAN_Z[]={
  {96,98.5,   0,"neu/mk3918",12.9,.9,           HART,0,.2f,HAND,1.1f},                  // „Third wheel“: einer allein vor den Rücklichtern der anderen
  um({98.5,101,ZIMMER(29),                      LICHT,1.4,.2f},406.5),                  // „first light“
  {101,102.5, 0,"neu/hackney_bus",19.6,1,       HART,0,-1.2f,HAND,1.2f,.6f,.3f},        // „birds sing“: Himmel, kahler Baum
  um({102.5,104,ZIMMER(38),                     HART,0,.4f},410.5),                     // „curtains“
  {104,106, RAVE(54,104,1), HART,0,0},
  {106,107.5, 0,"neu/innen_sturm",2.2,1, HART,0,-.35f,HAND,1.2f,.5f,.42f},
  {107.5,110, 5,"neu/mk46893",8.4,1,            HART,0,.3f},                            // „turnt into another person“
  {110,112, ZIMMERAB(55,.5), HART,0,0},
  um({112,114,ZIMMER(40),                       LICHT,0,.1f},412),                      // „Sun's up“
  {114,116,   0,"neu/px7231380",13.2,1,         HART,0,-.4f,HAND,1.5f,.55f,.55f},      // „funds down“
  {116,120,   ZIMMER(26),                       HART,0,.1f,0,1.08f,.5f,.5f},            // „face looks different“: die Maske
  {120,125,   ZIMMERAB(41,1.95),                HART,0,0},                              // „Face ID needs a second opinion“
  {125,126.5, 0,"neu/mk101036",.4,1,            HART,0,1.6f,HAND|NEON,1.2f,.55f,.4f},   // der Hörer
  {126.5,128, 0,"neu/mk51806",.4,1,            HART,0,-.2f,HAND,1.15f},
  {128,131,   ZIMMER(3),                        HART,0,.2f},                            // „Two guests, one bed“
  {131,132.5, 0,"neu/mk4333",2.9,.8,            HART,0,-.8f,HAND},                      // „both checked out“
  {132.5,136,ZIMMERAB(49,1.2),                   HART,0,0},                              // einer bleibt liegen: zusammengekauert, die Decke bis über die Schulter
  {136,138.5, ZIMMERAB(56,.6), HART,0,0},
  um({138.5,141,ZIMMER(36),                     HART,0,.1f},410.5),
  {141,142.5, 0,"neu/px7231380",.6,1,           HART,0,-.7f,HAND,1.7f,.35f,.55f},
  um({142.5,144,ZIMMER(25),                     HART,0,.4f,0,1,.5f,.5f,.5f,1.02f,.42f,2.4f,0},-81.5),
  {144,146.75, 0,"neu/innen_rasen",4.75,.7, HART,0,-.9f,HAND},
  {146.75,148.5,ZIMMER(34),                     HART,0,.1f},                            // „overtime“
  {148.5,149.5, 0,"neu/innen_sturm",3.0,1, HART,0,-.35f,HAND,1.2f,.5f,.42f},
  {149.5,152, ZIMMERAB(51,.3),                  HART,0,.4f},                            // „head's on strike“: Knie angezogen, Hände vor dem Gesicht
  {152,155.5, 0,"neu/mk303",7.6,.6,             HART,0,-.4f,HAND,1.15f,.45f,.42f},      // „Both had da time of my life“
  {155.5,157.5,0,"neu/mk341",8.8,.6,             HART,0,-1.0f,HAND},
  {157.5,160, 3,"neu/mk343",4.6,.6,             HART,0,.2f},                            // „last night“
  // Die Drums sind weg: „My life … Not theirs.“ Sie lassen los.
  um({160,164,ZIMMER(24),                       HART,0,.2f},392),
  um({164,169,ZIMMER(31),                       HART,0,.4f},396),                       // nur er, und was von ihm abfällt
  um({169,176,ZIMMER(5),                        HART,0,0},405)};
static const Cut PLAN_K[]={
  {176,180.5, 0,"neu/mk343",3.9,.5,             SCHATTEN,2.0,-.3f,0,1.2f,.5f,.42f},     // „They fall in love“
  {180.5,184, ZIMMERAB(55,2.2), HART,0,0},
  um({184,188.5,ZIMMER(34),                     HART,0,0},412),                         // „I lend a heart“
  {188.5,192, 0,"neu/innen_spalt_leer",1.2,1, HART,0,0,HAND},
  {192,197,   0,"neu/mk42511",5.4,.8,           PULVER,1.6,.4f,0,1.15f,.5f,.45f},     // „They share a kiss“
  um({197,200,ZIMMER(25),                       HART,0,.5f,0,1,.5f,.5f,.5f,1.02f,.42f,2.4f,0},-75),                 // seine Hand, allein
  {200,205.5,ZIMMERAB(49,.4),                   HART,0,.3f},                            // „I lend a heart“: die Faust hält den Saum vor dem Mund
  {205.5,208, 0,"neu/mk303",12.7,.7,            SCHATTEN,1.4,-.8f,HAND,1.2f,.5f,.42f},  // die zwei, dicht beieinander
  {208,212,   0,"neu/mk1623",.4,1,              HART,0,-.2f,HAND,1.1f,.5f,.35f},        // „They get to leave“
  {212,216, 0,"neu/innen_leer",1.2,1, SCHATTEN,1.8,0,HAND},
  um({216,220.5,ZIMMER(38),                     SCHATTEN,2.0,.3f},412),                 // „I get to stay“
  um({220.5,224,ZIMMER(3),                      HART,0,0},408.5),
  {224,228.5, 0,"neu/mk42255",6.0,.7,           SCHATTEN,2.0,-.3f,0,1.1f,.5f,.45f},     // „They sleep together“
  um({228.5,232,ZIMMER(29),                     PULVER,1.6,.1f},412.5),
  {232,237,   ZIMMERAB(42,3.2),                 HART,0,0,TRAUM},                        // „I'm wide awake“
  um({237,240,ZIMMER(26),                       HART,0,0,0,1.15f,.5f,.55f},413),         // „But who loves me?“
  // Der Bass ist weg. Dann fangen sie wieder an, alle Küsse noch einmal, immer kürzer
  {240,244.5, 0,"neu/mk3918",11.0,.7,           SCHATTEN,2.0,.5f},
  um({244.5,248,ZIMMER(20),                     SCHATTEN,1.6,.5f},-31.5),
  um({248,250.5,ZIMMER(5),                      HART,0,.1f},-28),
  {250.5,252.5,0,"neu/mk343",5.2,.8,             HART,0,-.4f,HAND,1.25f,.5f,.42f},
  um({252.5,254.5,ZIMMER(33),                   HART,0,.3f},-35.5),                      // noch einmal: „But who loves me?“
  {254.5,256, 0,"neu/mk303",8.9,1,              HART,0,-.4f,HAND,1.15f,.12f,.42f},
  um({256,257.5,ZIMMER(9),                      HART,0,.4f},-16),
  {257.5,258.5,0,"neu/mk42511",7.6,1,           HART,0,.4f,HAND,1.3f,.5f,.4f},
  um({258.5,259.75,ZIMMER(20),                  HART,0,.5f},-13.5),
  {259.75,260.5,0,"neu/mk344",5.8,1,            HART,0,0,HAND,1.25f},
  um({260.5,261.5,ZIMMER(7),                    HART,0,.6f},-7.5),
  {261.5,262, 0,"neu/mk42255",9.2,1,            HART,0,-.3f,HAND,1.5f,.45f,.45f},
  um({262,262.75,ZIMMER(33),                    HART,0,0},-6),
  {262.75,263.25,0,"neu/mk303",14.6,1,          HART,0,-.5f,HAND,1.2f},
  {263.25,264,0,"neu/hackney_abriss",59.2,1,    HART,0,-1.1f,0,1.9f,.53f,.46f},          // der letzte Block steht. Stille
  {264,271.5, ZIMMERAB(52,.4),                  HART,0,.2f},                            // Stille. „But who loves me?“ hinter den eigenen Händen
  {271.5,271.85,-1,nullptr,0,1,                 HART,0,0},
  {271.85,272,0,"neu/hackney_abriss",37.36,2.6, HART,0,-.8f,HAND,1.6f,.53f,.50f}};    // ein Bild früher: der Turm steht genau auf dem Einsatz
static const Cut PLAN_F[]={
  // Letzter Drop: der zweite Block fällt. Jetzt nehmen sie ihn ganz (massR in goo.cpp), dazu Blicke, die es vorher nicht gab: 2 Flug über den Körper, 6 das Bett dreht sich, 8 über den Scheitel, 39 auf Hauthöhe
  {272,274.5, 0,"neu/hackney_abriss",37.5,2.6, HART,0,-.8f,HAND,1.6f,.53f,.50f},
  bogen({274.5,277,ZIMMER(6),                      HART,0,0},0),                             // das ganze Bett dreht sich, es wirft ihn hoch
  {277,278.5, RAVE(53,277,2), HART,0,0},
  bogen({278.5,280.5,ZIMMER(9),                    HART,0,.2f,0,1.15f,.5f,.45f},4),
  {280.5,283, 4,"neu/mk303",5.4,.5,             HART,0,.3f},                            // „Mandy loves Charlie“
  {283,284, 0,"neu/innen_rasen",5.6,1, HART,0,-.4f,HAND},
  {284,286.5, ZIMMER(39),                       HART,0,.4f},
  {286.5,288, 5,"neu/mk4344",8.6,1,             HART,0,.3f},                            // „Charlie loves Mandy“
  {288,290.5, ZIMMER(26),                       HART,0,0,0,1.12f,.48f,.55f},             // „Nobody loves me“
  {290.5,292, 0,"neu/mk33901",14.4,1,           HART,0,0,HAND|RUCK},
  {292,294,   ZIMMER(35),                       HART,0,.1f},                            // die Beine gehören ihnen
  {294,296,   0,"neu/mk51806",1.8,1,           HART,0,-.2f,HAND|SPIEGEL,1.15f},
  {296,298.5, 18,"neu/mk344",7.6,1,             HART,0,.3f},
  {298.5,300, ZIMMER(24),                       HART,0,0},
  {300,301,   0,"neu/mk1388",8.9,1,             HART,0,0,HAND|NACHZUG},
  {301,304,   3,"neu/mk341",7.5,.5,             HART,0,.3f},                            // „When da morning comes“
  bogen({304,306.5,ZIMMER(31),                     HART,0,.1f},0),                          // „Mandy loves Charlie“
  {306.5,308, 0,"neu/innen_sturm",3.6,1, HART,0,-.35f,HAND,1.2f,.5f,.42f},
  {308,310.5, 5,"neu/nachtbus_253",216.5,1,     HART,0,.4f},
  {310.5,312, ZIMMER(39),                       HART,0,.4f},
  {312,314, RAVE(54,312,2), HART,0,0},
  {314,315.5, 0,"neu/mk341",6.7,.6,             HART,0,-.9f,HAND},
  bogen({315.5,318,ZIMMER(6),                      HART,0,.1f},11.5),
  {318,319,   0,"neu/mk332",9.6,1,              HART,0,0,HAND|NACHZUG},
  {319,320,   ZIMMER(7),                        HART,0,0},
  {320,322.5, 0,"neu/nachtbus_253",458.0,1.6,   HART,0,0,HAND|NACHZUG},                 // „They get da night“
  {322.5,325, 18,"neu/mk4344",.6,1,             HART,0,.3f},
  {325,326.5, ZIMMERAB(56,2.4), HART,0,0},
  {326.5,328, 0,"neu/mk4344",4.2,1,             HART,0,-.4f,HAND|NACHZUG,1.2f},
  um({328,332,ZIMMER(40),                       LICHT,1.8,.1f},416),                    // „I get da morning sun“
  // Die Musik wird lauter, der Schnitt schneller. „They fall in love / I fall apart“: sie auf ihm, dann er
  {332,334.5, RAVE(53,332,1), HART,0,0},
  {334.5,336, ZIMMERAB(55,3.8), HART,0,0},
  {336,338.5, 4,"neu/mk343",2.55,.7,            HART,0,.3f},                            // im Profil: ein Gesicht von vorn wird auf ihm zur Maske
  {338.5,339.5,0,"neu/mk332",5.6,1,             HART,0,0,HAND|NACHZUG},
  {339.5,341, ZIMMER(39),                       HART,0,.4f},
  {341,342.5, 0,"neu/hackney_abriss",40.8,1.2,  HART,0,-.9f,HAND,1.5f,.45f,.52f},       // beide weg
  {342.5,344, ZIMMER(18),                       HART,0,.1f},
  {344,348,   5,"neu/mk42511",2.4,.8,           HART,0,.4f},                            // „They fall in love“: der Kuss läuft über ihn hinweg, lang
  bogen({348,352,ZIMMER(6),                        HART,0,.1f},0),                            // „I fall apart“: es wirft ihn hoch, lang
  {352,354.5, 3,"neu/mk42255",2.2,.7,           HART,0,.3f,0,1.6f,.72f,.12f},           // ohne das weiße Kissen
  {354.5,355.5,0,"neu/mk332",7.4,1,             HART,0,0,HAND|NACHZUG},
  {355.5,357, ZIMMER(34),                       HART,0,0},
  {357,358.5, 0,"neu/mk20917",3.0,1,            HART,0,-.6f,HAND},
  {358.5,360, 0,"neu/mk51801",2.6,1,           HART,0,-.2f,HAND|SPIEGEL,1.15f},
  {360,364,   18,"neu/mk303",1.9,.6,            HART,0,.4f},                            // sie auf ihm, lang
  {364,368, ZIMMERAB(56,3.4), HART,0,0},
  // Es wird leer
  {368,373,   0,"neu/mk3918",1.0,.8,            SCHATTEN,1.6,.5f},
  {373,377,   ZIMMER(38),                       SCHATTEN,1.4,.65f},
  {377,380.5, 0,"neu/nachtbus_253",226.0,1,     SCHATTEN,1.4,0},
  {380.5,384.2,ZIMMER(3),                       SCHATTEN,1.4,.1f}};
#undef RAVE
#undef ZIMMER
#undef ZIMMERAB
