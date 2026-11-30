// Lil script: lexer, parser and VM (c/lil.h) with the document-model interfaces of c/dom.h
// (image, sound, array, deck, csv/xml, eval). Entry point: a Lil program text, as lilt runs it.
#include "common.h"
int LLVMFuzzerTestOneInput(const unsigned char*d,size_t n){
	fuzz_begin();
	char*t=malloc(n+1);memcpy(t,d,n);t[n]=0;
	lv*env=fuzz_env();init(env);
	lv*prog=parse(t);free(t);
	if(!perr()){issue(env,prog);fuzz_run(200000);}
	fuzz_end();return 0;
}
