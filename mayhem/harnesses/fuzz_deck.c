// Deck file format (.deck / .deck.html): deck_read() in c/dom.h, which parses the LOVE-encoded
// deck, card, widget, contraption and module records and their embedded image/sound/font blobs.
// The deck is written back and re-read, then the first card's `view` event runs its embedded scripts.
#include "common.h"
int LLVMFuzzerTestOneInput(const unsigned char*d,size_t n){
	fuzz_begin();
	lv*env=fuzz_env();init(env);
	lv*deck=deck_read(fuzz_str(d,n));
	deck_read(deck_write(deck,0));
	lv*cards=ifield(deck,"cards");
	if(cards->c){
		lv*b=lmblk();blk_cat(b,event_invokev(cards->lv[0],lmistr("view"),lml(0),NULL,1));
		lv*root=lmenv(NULL);primitives(root,deck),constants(root);issue(root,b);fuzz_run(100000);
	}
	fuzz_end();return 0;
}
