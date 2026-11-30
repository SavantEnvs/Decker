// GIF reader: readgif() in c/dom.h (GIF87a/89a, LZW, palettes, frame disposal), as read["x.gif" hint]
// calls it through n_readgif. The first byte picks the hint (color / gray / frames / gray_frames),
// the rest is the file.
#include "common.h"
int LLVMFuzzerTestOneInput(const unsigned char*d,size_t n){
	if(n<1)return -1;
	int mode=d[0];d++,n--;
	// n_readgif's own precondition: files shorter than 13 bytes are never handed to readgif().
	if(n<13)return -1;
	fuzz_begin();
	lv*env=fuzz_env();init(env);
	char*t=calloc(n,1);memcpy(t,d,n); // readgif() takes ownership and frees the buffer
	readgif(t,(int)n,mode&1,(mode>>1)&1);
	fuzz_end();return 0;
}
