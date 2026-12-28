// Prüfbogen: je Filmschnitt fünf Bilder mit Glitch-Streifen, Name oben links als Reihenfolge der Ausgabe. TEIL=x ./clipbogen out.raw 3 9 12 (Nummern)
#include "../src/clip.h"
float kickAt(double){return 0;}
int main(int c,char**v){FILE*f=fopen(v[1],"ab");for(int a=2;a<c;a++){Clip K;if(!K.load(atoi(v[a])))return 1;for(int k=0;k<5;k++){int n=(K.n-9)*(k+.5)/5;const uint8_t*p=&K.d[(size_t)n*960*540];std::vector<uint8_t> o(320*180);for(int y=0;y<180;y++)for(int x=0;x<320;x++){float s=0;for(int j=0;j<9;j++)s+=K.lut[p[(y*3+j/3)*960+x*3+j%3]];o[y*320+x]=255*powf(std::min(1.f,s/9*1.15f),.45f);}fwrite(o.data(),1,o.size(),f);}}fclose(f);}
