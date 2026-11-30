// readxml / readcsv (c/lil.h) and their writers. First byte selects the reader; for CSV the next
// two lines are the column spec and delimiter, the rest is the CSV text.
#include "common.h"
static lv*line(const unsigned char**d,size_t*n){
	const unsigned char*nl=memchr(*d,'\n',*n);size_t k=nl?(size_t)(nl-*d):*n;
	lv*r=lmutf8(fuzz_str(*d,k)->sv);*d+=k+(nl?1:0),*n-=k+(nl?1:0);return r;
}
int LLVMFuzzerTestOneInput(const unsigned char*d,size_t n){
	if(n<1)return -1;
	int mode=d[0];d++,n--;
	fuzz_begin();
	lv*env=fuzz_env();init(env);
	if(mode&1){
		lv*x=n_readxml(NULL,l_list(lmutf8(fuzz_str(d,n)->sv)));
		n_writexml(NULL,lml2(x,(mode&2)?ONE:LNIL));
	}else{
		lv*spec=line(&d,&n),*delim=line(&d,&n);
		lv*text=lmutf8(fuzz_str(d,n)->sv);
		lv*a=(mode&2)?lml3(text,spec,delim):lml2(text,spec);
		lv*t=n_readcsv(NULL,a);
		n_writecsv(NULL,(mode&2)?lml3(t,spec,delim):lml2(t,spec));
	}
	fuzz_end();return 0;
}
