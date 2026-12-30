// SPDX-License-Identifier: MIT
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <linux/dma-buf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include <stddef.h>
#define M0_MAGIC 0x304d4244u
#define M0_VERSION 1u
struct packet { uint32_t magic, version; uint64_t dev, ino, size, offset, length; };
struct m0_ack { uint32_t magic, status; int32_t error; char operation[64]; };
#define M0_ACK_MAGIC 0x30414d44u
static int send_ack(int c,uint32_t status,int e,const char *op) {
 if(c<0)return 0;
 struct m0_ack a={.magic=M0_ACK_MAGIC,.status=status,.error=e};
 snprintf(a.operation,sizeof(a.operation),"%s",op);
 return send(c,&a,sizeof(a),MSG_NOSIGNAL)==(ssize_t)sizeof(a)?0:-1;
}
static int error(int c,const char *op) { int e=errno; fprintf(stderr,"M0_RESULT=UNKNOWN operation=%s errno=%d detail=%s\n",op,e,strerror(e)); (void)send_ack(c,0,e,op); errno=e; return 1; }
static int receive_fd(int c) {
 struct packet p; struct iovec iov={&p,sizeof(p)};
 union { struct cmsghdr h; unsigned char b[CMSG_SPACE(sizeof(int)*4)]; } ctl;
 struct msghdr m; memset(&m,0,sizeof(m)); memset(&ctl,0,sizeof(ctl));
 m.msg_iov=&iov; m.msg_iovlen=1; m.msg_control=ctl.b; m.msg_controllen=sizeof(ctl.b);
 ssize_t n=recvmsg(c,&m,MSG_CMSG_CLOEXEC);
 if(n<0)return error(c,"recvmsg");
 if(n!=(ssize_t)sizeof(p)||(m.msg_flags&(MSG_TRUNC|MSG_CTRUNC))||p.magic!=M0_MAGIC||p.version!=M0_VERSION||!p.length||p.length>SIZE_MAX||p.offset>INT64_MAX||p.length>UINT64_MAX-p.offset){errno=EPROTO;return error(c,"packet_validation");}
 int fd=-1; unsigned count=0;
 for(struct cmsghdr *h=CMSG_FIRSTHDR(&m);h;h=CMSG_NXTHDR(&m,h)){
  if(h->cmsg_level!=SOL_SOCKET||h->cmsg_type!=SCM_RIGHTS||h->cmsg_len<CMSG_LEN(sizeof(int)))continue;
  size_t cnt=(h->cmsg_len-CMSG_LEN(0))/sizeof(int); int *fds=(int*)CMSG_DATA(h);
  for(size_t i=0;i<cnt;i++){if(count++==0)fd=fds[i];else close(fds[i]);}
 }
 if(count!=1||fd<0){if(fd>=0)close(fd);errno=EPROTO;return error(c,"exactly_one_scm_rights_fd_required");}
 struct stat st; if(fstat(fd,&st)){close(fd);return error(c,"fstat");}
 printf("M0_FD dev=%"PRIu64" ino=%"PRIu64" size=%"PRIu64"\n",(uint64_t)st.st_dev,(uint64_t)st.st_ino,(uint64_t)st.st_size);
 if((uint64_t)st.st_dev!=p.dev||(uint64_t)st.st_ino!=p.ino||(uint64_t)st.st_size!=p.size||p.offset+p.length>(uint64_t)st.st_size){close(fd);errno=ESTALE;return error(c,"identity_or_bounds");}
 long ps=sysconf(_SC_PAGESIZE); if(ps<=0||p.offset%(uint64_t)ps){close(fd);errno=EINVAL;return error(c,"offset_alignment");}
 void *map=mmap(NULL,(size_t)p.length,PROT_READ,MAP_SHARED,fd,(off_t)p.offset);
 if(map==MAP_FAILED){close(fd);return error(c,"mmap_dma_buf");}
 struct dma_buf_sync sync={.flags=DMA_BUF_SYNC_START|DMA_BUF_SYNC_READ};
 if(ioctl(fd,DMA_BUF_IOCTL_SYNC,&sync)){int e=errno;munmap(map,(size_t)p.length);close(fd);errno=e;return error(c,"dma_buf_sync_start");}
 volatile const unsigned char *b=map; unsigned char first=b[0],last=b[p.length-1];
 sync.flags=DMA_BUF_SYNC_END|DMA_BUF_SYNC_READ;
 if(ioctl(fd,DMA_BUF_IOCTL_SYNC,&sync)){int e=errno;munmap(map,(size_t)p.length);close(fd);errno=e;return error(c,"dma_buf_sync_end");}
 printf("M0_MAP=PASS length=%"PRIu64" first=%02x last=%02x\n",p.length,first,last);
 munmap(map,(size_t)p.length);close(fd);
 if(send_ack(c,1,0,"complete"))return error(c,"ack_send_pass");
 puts("M0_RESULT=PASS");return 0;
}
int main(int argc,char **argv){
 if(argc!=2){fprintf(stderr,"usage: %s @apkarchy-m0\n",argv[0]);return 2;}
 if(argv[1][0]!='@'||argv[1][1]=='\0'){errno=EINVAL;return error(-1,"abstract_socket_name");}
 size_t name_len=strlen(argv[1]+1);
 if(name_len>sizeof(((struct sockaddr_un*)0)->sun_path)-1){errno=ENAMETOOLONG;return error(-1,"abstract_socket_name");}
 int s=socket(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0);if(s<0)return error(-1,"socket");
 struct sockaddr_un a;memset(&a,0,sizeof(a));a.sun_family=AF_UNIX;a.sun_path[0]='\0';memcpy(a.sun_path+1,argv[1]+1,name_len);
 socklen_t addr_len=(socklen_t)(offsetof(struct sockaddr_un,sun_path)+1+name_len);
 if(bind(s,(struct sockaddr*)&a,addr_len)||listen(s,1)){int e=errno;close(s);errno=e;return error(-1,"bind_listen");}
 printf("M0_SOCKET=ABSTRACT name=%s\n",argv[1]);puts("M0_LISTEN=READY");
 int c=accept4(s,NULL,NULL,SOCK_CLOEXEC);if(c<0){int e=errno;close(s);errno=e;return error(-1,"accept");}
 int rc=receive_fd(c);close(c);close(s);return rc;
}
