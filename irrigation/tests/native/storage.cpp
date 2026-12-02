#include <cassert>
#include <string>
#include <map>
#include <vector>
#include "../../history_storage.h"
#include "../../config_reader.h"

// Fake device I/O, real compiled production transaction and NVS reader.
struct IO {
  std::map<std::string,std::string> files;
  std::vector<std::string> calls;
  std::string fail, opened;
  bool absent=false;
  int open(const char* p) { calls.push_back("open"); opened=p; if(fail=="open")return 0; files[p]=""; return 1; }
  size_t write(int,const void* p,size_t n) { calls.push_back("write"); if(fail=="write")--n; files[opened]=std::string((const char*)p,n); return n; }
  int flush(int) { calls.push_back("flush"); return fail=="flush"?-1:0; }
  int sync(int) { calls.push_back("sync"); return fail=="sync"?-1:0; }
  int close(int) { calls.push_back("close"); return fail=="close"?-1:0; }
  int rename(const char* a,const char* b) { calls.push_back("rename"); if(fail=="rename")return -1;files[b]=files[a];files.erase(a);return 0; }
  int remove(const char* p) { calls.push_back("remove");absent=!files.count(p);if(absent || fail=="remove")return -1;files.erase(p);return 0; }
  bool missing() { return absent; }
  void pause() {}
};
int error=0, opened=0, closed=0;
uint32_t stored=42;
esp_err_t nvs_open(const char*,int,nvs_handle_t* h){*h=1;++opened;return error;}
void nvs_close(nvs_handle_t){++closed;}
esp_err_t nvs_get_i32(nvs_handle_t,const char*,int32_t* v){*v=(int32_t)stored;return error;}
esp_err_t nvs_get_u32(nvs_handle_t,const char*,uint32_t* v){*v=stored;return error;}
esp_err_t nvs_get_u8(nvs_handle_t,const char*,uint8_t* v){*v=(uint8_t)stored;return error;}
int main() {
  const char* destination="/littlefs/vh000.bin";
  const char* temporary="/littlefs/vh.tmp";
  for(const char* fail:{"open","write","flush","sync","close","rename",""}) {
    IO io; io.fail=fail;io.files[destination]="old";
    bool ok=historyWriteBatch(io,temporary,destination,"new",3);
    assert(ok==io.fail.empty());
    assert(io.files[destination]==(ok?"new":"old"));
    bool closedFile=false,renamed=false;
    for(auto& call:io.calls){assert(call!="remove");if(call=="close")closedFile=true;if(call=="rename")renamed=true;}
    assert(closedFile==(io.fail!="open"));
    assert(renamed==(io.fail=="rename"||ok));
  }
  IO io;io.files[destination]="old";io.files[temporary]="partial";io.fail="remove";
  assert(!historyClearFiles(io,3));assert(io.files[destination]=="old");
  io.fail="";assert(historyClearFiles(io,3));assert(io.files.empty());
  assert(historyClearFiles(io,3)); // Absent files are a successful idempotent clear.
  for(int failure:{0,1,2,3}) {
    error=0;CheckedConfigReader reader;assert(reader.begin("cfg",true));
    error=failure;stored=1;
    assert(reader.getUInt("maxp",80)==(failure?80u:1u));
    assert(reader.getInt("th",35)==(failure?35:1));
    assert(reader.getBool("p0",false)==!failure);
    assert(reader.isKey("ac0")==!failure);
    assert(reader.failed()==(failure>1));
    error=0;stored=17;assert(reader.getULong("chk",900)==17);
    assert(reader.failed()==(failure>1)); // Later success cannot erase a read error.
    reader.end();
  }
  assert(opened==closed);
  puts("PASS: native production storage transaction failure injection and checked NVS reader.");
}
