#include <time.h>
int INHERENT_futimes(){ return 0; }
int Futimes(int fd,time_t as,int au,time_t ms,int mu){
	return -1;
}
