#ifndef CROWNLESS_SAVE_SYNC_H
#define CROWNLESS_SAVE_SYNC_H
/* The engine entry at 0x175a46c returns the raw Linux syscall result.
 * Android may interrupt fsync before any writeback error; retry EINTR
 * on the same still-open fd. All other errors remain failures. */
static inline long save_sync_fd(long (*sync)(long),int fd){
 if(fd<0)return -1;
 long result;
 do { result=sync(fd); } while(result==-4);
 return result;
}
#endif
