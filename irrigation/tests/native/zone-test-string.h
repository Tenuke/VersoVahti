#pragma once
#include <ctype.h>
#include <stdlib.h>
// Bounded Arduino String substitute for transport parsing; never used by firmware.
class String {
  char text[256]={};
public:
  String(const char* value=""){assert(strlen(value)<sizeof(text));strcpy(text,value);}
  const char* c_str()const{return text;}
  unsigned int length()const{return (unsigned int)strlen(text);}
  char operator[](int i)const{return text[i];}
  bool operator==(const char* value)const{return !strcmp(text,value);}
  bool startsWith(const char* value)const{return !strncmp(text,value,strlen(value));}
  int indexOf(char c,unsigned int from=0)const{if(from>=length())return -1;const char* p=strchr(text+from,c);return p?int(p-text):-1;}
  String substring(unsigned int from,unsigned int to=255)const{
    if(from>=length())return String();if(to>length())to=length();if(to<from)to=from;
    char value[256]={};memcpy(value,text+from,to-from);return String(value);
  }
  void trim(){unsigned int n=length();while(n && isspace((unsigned char)text[n-1]))text[--n]='\0';unsigned int p=0;while(isspace((unsigned char)text[p]))++p;if(p)memmove(text,text+p,strlen(text+p)+1);}
};
