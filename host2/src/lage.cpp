// Verzeichnis der eigenen Haltungen
#include "lage.h"
#include <map>
std::map<std::string,const Lage*>&lagen(){static std::map<std::string,const Lage*> m;return m;}
const Lage*lageJetzt(){if(lage().empty())return nullptr;auto i=lagen().find(lage());if(i==lagen().end()){fprintf(stderr,"LAGE=%s gibt es nicht\n",lage().c_str());exit(1);}return i->second;}
bool maskeAn(){static const bool a=getenv("MASKE")!=nullptr;return a;} // MASKE=1: er trägt die Sturmhaube und singt mit (maske.cpp)
