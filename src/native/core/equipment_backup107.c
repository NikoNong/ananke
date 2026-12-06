#include <stdint.h>
#include <stddef.h>

/* Keep a verified pre-change HQ copy in the game's own save directory. */
typedef unsigned long GP;
static int path107(char out[384],const char *root,const char *name){
    if(root[0]!='/')return 0;
    unsigned n=0;
    while(root[n]&&n<300){if((unsigned char)root[n]<32)return 0;out[n]=root[n];n++;}
    if(root[n])return 0;
    if(out[n-1]!='/')out[n++]='/';
    do{out[n++]=*name;}while(*name++);
    return 1;
}
static int transfer107(int fd,void *buf,size_t n,int write,GP b){
    long (*io)(int,void *,size_t)=*(void **)(b+(write?0x8eb3c8:0x8f1558));
    size_t done=0;
    while(done<n){
        long r=io(fd,(unsigned char *)buf+done,n-done);
        if(r<0&&*((int *(*)(void))*(GP *)(b+0x8f0ea8))()==4)continue;
        if(r<=0||(size_t)r>n-done)return 0;
        done+=(size_t)r;
    }
    return 1;
}
int equipment_backup107(GP b){
    const char *root=(const char *)(b+0x9600e0);
    char src[384],tmp[384],dst[384];
    if(!path107(src,root,"headquarter.sav")||!path107(tmp,root,".crownless-gear.tmp")||
       !path107(dst,root,"crownless_gear_before.sav"))return 0;
    int (*openf)(const char *,int,int)=*(void **)(b+0x8eb6b8);
    int (*closef)(int)=*(void **)(b+0x8ec018);
    long (*readf)(int,void *,size_t)=*(void **)(b+0x8f1558);
    int (*compare)(const void *,const void *,size_t)=*(void **)(b+0x8f0cc8);
    int fd=openf(src,0xa0000,0);
    if(fd<0)return 0;
    uint32_t head[7];uint8_t *payload=0,byte=0,md[16];
    int ok=transfer107(fd,head,28,0,b)&&head[0]==0x45415359u&&head[1]==117&&head[2]>0&&head[2]<=8u*1024*1024;
    if(ok){
        payload=((void *(*)(size_t))(b+0x158ee0))(head[2]);
        ok=payload&&transfer107(fd,payload,head[2],0,b)&&readf(fd,&byte,1)==0;
    }
    if(closef(fd)!=0)ok=0;
    if(ok){
        uint64_t ctx[32];
        int (*update)(void *,const void *,size_t)=(void *)(b+0x51ab3c);
        ok=((int (*)(void *))(b+0x519e74))(ctx)&&update(ctx,payload,head[2])&&update(ctx,"ew6android",10)&&
           ((int (*)(void *,void *))(b+0x51ac94))(md,ctx)&&!compare(md,head+3,16);
    }
    if(ok){
        fd=openf(tmp,0x1a1241,0600); /* O_SYNC | O_CLOEXEC | O_NOFOLLOW | O_CREAT | O_TRUNC | O_WRONLY */
        ok=fd>=0;
        if(ok){
            ok=transfer107(fd,head,28,1,b)&&transfer107(fd,payload,head[2],1,b);
            if(closef(fd)!=0)ok=0;
        }
    }
    if(ok){
        uint8_t verify[4096];
        fd=openf(tmp,0xa0000,0);ok=fd>=0;
        if(ok){
            ok=transfer107(fd,verify,28,0,b)&&!compare(verify,head,28);
            for(size_t off=0;ok&&off<head[2];){
                size_t n=head[2]-off;if(n>sizeof(verify))n=sizeof(verify);
                ok=transfer107(fd,verify,n,0,b)&&!compare(verify,payload+off,n);off+=n;
            }
            ok=ok&&readf(fd,&byte,1)==0;
            if(closef(fd)!=0)ok=0;
        }
    }
    if(payload)((void (*)(void *))(b+0x159f50))(payload);
    if(!ok)return 0;
    return ((int (*)(const char *,const char *))*(GP *)(b+0x8ebf18))(tmp,dst)==0;
}
