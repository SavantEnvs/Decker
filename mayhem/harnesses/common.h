// Shared host shims for Decker's header-only interpreter (c/lil.h) and document model (c/dom.h).
// dom.h expects the host (decker.c / lilt.c) to provide these callbacks; they are copied from
// c/lilt.c, minus anything that touches the filesystem, a shell, or the terminal.
#include "lil.h"
#include "dom.h"
void go_notify(lv*deck,lv*args,int dest){(void)deck,(void)args,(void)dest;}
void field_notify(lv*field){(void)field;}
lv* n_panic(lv*self,lv*z){(void)self,(void)z;return LNIL;}
lv* n_alert(lv*self,lv*z){(void)self,(void)z;return ONE;}
lv* n_open (lv*self,lv*z){(void)self,(void)z;return lmistr("");}
lv* n_save (lv*self,lv*z){(void)self,(void)z;return LNIL;}
lv* n_play (lv*self,lv*z){(void)self;lv*x=l_first(z);return x;}
lv* n_readfile(lv*self,lv*a){(void)self,(void)a;return LNIL;}
lv* n_print(lv*self,lv*a){(void)self;return l_first(a);}
lv* n_show(lv*self,lv*a){(void)self;str s=str_new();EACH(z,a){show(&s,a->lv[z],a->c==1);}lmstr(s);return l_first(a);}
lv*interface_app(lv*self,lv*i,lv*x){(void)i;return x?x:LNIL;(void)self;}

// A sandboxed global environment: lilt's globals() minus shell/read/write/dir/path/exit/input/import,
// which would give a fuzz input process and filesystem access.
static lv*fuzz_env(void){
	lv*env=lmenv(NULL);
	dset(env,lmistr("show"),lmnat(n_show,NULL));
	dset(env,lmistr("print"),lmnat(n_print,NULL));
	dset(env,lmistr("eval"),lmnat(n_eval,NULL));
	dset(env,lmistr("random"),lmnat(n_random,NULL));
	dset(env,lmistr("array"),lmnat(n_array,NULL));
	dset(env,lmistr("image"),lmnat(n_image,NULL));
	dset(env,lmistr("sound"),lmnat(n_sound,NULL));
	dset(env,lmistr("keystore"),lmnat(n_keystore,NULL));
	dset(env,lmistr("newdeck"),lmnat(n_newdeck,NULL));
	dset(env,lmistr("readcsv"),lmnat(n_readcsv,NULL));
	dset(env,lmistr("writecsv"),lmnat(n_writecsv,NULL));
	dset(env,lmistr("readxml"),lmnat(n_readxml,NULL));
	dset(env,lmistr("writexml"),lmnat(n_writexml,NULL));
	constants(env);return env;
}

// Process-global interpreter state an input can change, reset before each input so every
// result depends only on that input: the PRNG seed (random.seed), the panic flag, the parser's
// temp-name counter (@t%d, which would otherwise drift between inputs and eventually overflow),
// the VM op counter (readable as sys.ops), and dom.h's sleep/attribute-nesting flags. The
// interned-symbol table only grows with C string literals, so it is effectively read-only;
// hash_n/hash_v/hash_i and order_vec/order_dir are scratch that every user sets before use.
static void fuzz_begin(void){
	static int once=0;if(!once){init_interns();once=1;}
	seed=0x12345;do_panic=0;tnames=0;op_count=0;
	sleep_frames=0;sleep_play=0;pending_popstate=0;in_attr=0;
}
// Bounded run of whatever was issue()d: the same loop lilt's import[] uses. The op cap only
// bounds a single Lil program's work (it is the interpreter's own quota, like Decker's frame
// budget), it is not a timer.
static void fuzz_run(int limit){
	int c=0;while(running()&&c<limit){runop(),c++;if(c%100==0)lv_collect();}
}
static void fuzz_end(void){halt();lv_collect();}
static lv*fuzz_str(const unsigned char*d,size_t n){lv*s=lms(n);memcpy(s->sv,d,n);return s;}
