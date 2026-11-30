// lilt's read[] of a .wav file: n_readfile's suffix dispatch into n_readwav (c/lilt.c), lilt's own
// SDL-free WAV reader, in both the default (sound) and "samples" (array) modes. lilt.c is compiled
// in whole with its main() renamed (build.sh passes -Dmain=lilt_main); the input is staged in a
// scratch file under $TMPDIR with a .wav suffix, since the reader takes a path.
#include "../../c/lilt.c"
#include <stdlib.h>
int LLVMFuzzerTestOneInput(const unsigned char*d,size_t n){
	static int once=0;if(!once){init_interns();once=1;}
	seed=0x12345;do_panic=0;tnames=0;op_count=0;
	const char*tmp=getenv("TMPDIR");if(!tmp||!*tmp)tmp="/tmp";
	char path[4096];snprintf(path,sizeof(path),"%s/decker-fuzz-XXXXXX.wav",tmp);
	int fd=mkstemps(path,4);if(fd<0)return 0;
	size_t off=0;while(off<n){ssize_t w=write(fd,d+off,n-off);if(w<=0)break;off+=(size_t)w;}
	close(fd);
	lv*env=lmenv(NULL);init(env);
	lv*name=lmutf8(path);
	n_readfile(NULL,l_list(name));
	n_readfile(NULL,lml2(name,lmistr("samples")));
	unlink(path);
	halt();lv_collect();return 0;
}
