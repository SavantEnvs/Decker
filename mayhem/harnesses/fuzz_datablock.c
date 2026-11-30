// Encoded data blocks, the binary payloads of decks and of the LOVE format: "%%IMG0-2" images,
// "%%SND0" sounds, "%%DAT" arrays (decoded by idecode) and "%%FNT" fonts (font_read), all in c/dom.h.
// The decoded value is re-encoded through its `encoded` attribute.
#include "common.h"
int LLVMFuzzerTestOneInput(const unsigned char*d,size_t n){
	fuzz_begin();
	lv*env=fuzz_env();init(env);
	lv*s=lmutf8(fuzz_str(d,n)->sv);
	lv*x=idecode(s);
	if(!x||linil(x))x=font_read(s);
	if(x&&!linil(x)&&lii(x))ifield(x,"encoded");
	fuzz_end();return 0;
}
