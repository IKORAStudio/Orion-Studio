
#include <stdio.h>
#include <string.h>
int orion_str_len(const char*); char* orion_char_to_str(int); int orion_utf8_single(const char*);
static int fails=0;
#define CHECK(c) do{ if(!(c)){ printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } }while(0)
int main(){
  CHECK(orion_str_len("")==0); CHECK(orion_str_len("abc")==3);
  CHECK(orion_str_len("h\xc3\xa9llo w\xc3\xb6rld")==11);
  CHECK(orion_str_len("\xf0\x9f\x98\x80""a")==2);
  CHECK(strcmp(orion_char_to_str(65),"A")==0); CHECK(strcmp(orion_char_to_str(0),"")==0);
  CHECK(strcmp(orion_char_to_str(0xE9),"\xc3\xa9")==0);
  CHECK(strcmp(orion_char_to_str(0x20AC),"\xe2\x82\xac")==0);
  CHECK(strcmp(orion_char_to_str(0x1F600),"\xf0\x9f\x98\x80")==0);
  CHECK(strcmp(orion_char_to_str(0x110000),"")==0); CHECK(strcmp(orion_char_to_str(-5),"")==0);
  CHECK(orion_utf8_single("A")==65); CHECK(orion_utf8_single("")==-1); CHECK(orion_utf8_single("AB")==-1);
  CHECK(orion_utf8_single("\xc3\xa9")==0xE9); CHECK(orion_utf8_single("\xc3\xa9""a")==-1);
  CHECK(orion_utf8_single("\xe2\x82\xac")==0x20AC); CHECK(orion_utf8_single("\xf0\x9f\x98\x80")==0x1F600);
  CHECK(orion_utf8_single("\xff")==-1); CHECK(orion_utf8_single("\xc3")==-1); CHECK(orion_utf8_single("\x80")==-1);
  CHECK(orion_utf8_single("\xc0\x80")==-1);        /* overlong */
  CHECK(orion_utf8_single("\xe0\x80\x80")==-1);    /* overlong */
  CHECK(orion_utf8_single("\xed\xa0\x80")==-1);    /* surrogate */
  CHECK(orion_utf8_single("\xf4\x90\x80\x80")==-1);/* > U+10FFFF */
  CHECK(orion_utf8_single("\xe2\x82")==-1);        /* terpotong */
  for(int cp=1; cp<=0x10FFFF; cp+=7){ if(cp>=0xD800&&cp<=0xDFFF) continue; char*s=orion_char_to_str(cp); if(orion_utf8_single(s)!=cp){printf("roundtrip %x\n",cp);fails++;break;} if(orion_str_len(s)!=1){printf("len %x\n",cp);fails++;break;} }
  printf(fails? "RUNTIME TEST FAILED\n":"RUNTIME TEST OK\n"); return fails!=0;
}