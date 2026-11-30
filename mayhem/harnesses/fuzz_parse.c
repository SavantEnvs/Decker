// Lil's `parse` / `format` primitives (l_parse / l_format in c/lil.h): format-pattern engine,
// %j JSON, %J LOVE (with embedded %%IMG/%%SND/%%DAT blocks) and the other format codes.
// Input: the format string, a newline, then the data to parse; the result is formatted back.
#include "common.h"
int LLVMFuzzerTestOneInput(const unsigned char*d,size_t n){
	const unsigned char*nl=memchr(d,'\n',n);if(!nl)return -1;
	size_t fn=nl-d;
	fuzz_begin();
	lv*env=fuzz_env();init(env);
	lv*fmt=lmutf8(fuzz_str(d,fn)->sv),*data=lmutf8(fuzz_str(nl+1,n-fn-1)->sv);
	lv*r=l_parse(fmt,data);
	l_format(fmt,r);
	fuzz_end();return 0;
}
