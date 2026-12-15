/* Exercise the built binary and game-kit host on an isolated pseudoterminal.
 * Supply Kitty's two handshake replies and consume inline graphics in real
 * time so this test needs no monitor, audio device, user data or controller. */
#include "kilix_game_test.h"
#include "kilix_game_loop.h"

#include <assert.h>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

static bool send_input(int fd,const char *reply)
{
    return kilix_test_write_all(fd,reply,strlen(reply));
}

static bool exchange(kilix_test_pty *pty,pid_t child)
{
    const char *const expected[]={
        "i=31,a=q", "i=31,a=q", ",s=640,v=348,", ",s=720,v=420,", "\033[?1049l"
    };
    char buffer[16384];
    size_t retained=0;
    int step=0;
    int64_t end=kilix_game_monotonic_ns()+15000000000LL;
    int master=pty->master_fd;
    while(kilix_game_monotonic_ns()<end) {
        struct pollfd event={.fd=master,.events=POLLIN};
        int ready=poll(&event,1,200);
        if (ready<0 && errno==EINTR) continue;
        if (ready<0) return false;
        if (!ready) continue;
        ssize_t n=read(master,buffer+retained,sizeof buffer-retained);
        if (n<=0) return false;
        size_t len=retained+(size_t)n;
        const char *target=expected[step];
        if (!kilix_test_contains(buffer,len,target,strlen(target))) {
            retained=len<64?len:64;
            memmove(buffer,buffer+len-retained,retained);
            continue;
        }
        retained=0;
        switch(step++) {
        case 0:
            /* Simulate a tab still initializing. Only DA arrives. */
            if (!send_input(master,"\033[?1;2c")) return false;
            break;
        case 1:
            if (!send_input(master,"\033_Gi=31;OK\033\\\033[?1;2c")) return false;
            break;
        case 2: {
            if (!send_input(master,"\033[?31u\033[13;1:1u\033[13;1:3u")) return false;
            struct winsize size={.ws_col=90,.ws_row=36,.ws_xpixel=720,.ws_ypixel=432};
            if (ioctl(pty->slave_fd,TIOCSWINSZ,&size) || kill(child,SIGWINCH)) return false;
            break;
        }
        case 3:
            /* Ctrl+C closes every game regardless of its menu shortcuts. */
            if (!send_input(master,"\033[99;5:1u\033[99;5:3u")) return false;
            break;
        case 4: return true;
        }
    }
    fprintf(stderr,"terminal test timed out waiting for step %d\n",step);
    return false;
}

int main(int argc,char **argv)
{
    assert(argc==2);
    kilix_test_pty pty;
    assert(kilix_test_pty_open(&pty,80,30,640,360));
    struct termios before,after;
    assert(!tcgetattr(pty.slave_fd,&before));
    pid_t child=fork();
    assert(child>=0);
    if (!child) {
        if (dup2(pty.slave_fd,STDIN_FILENO)<0 || dup2(pty.slave_fd,STDOUT_FILENO)<0)
            _exit(125);
        kilix_test_pty_close(&pty);
        unsetenv("KITTYFB_SKIP_PROBE");
        unsetenv("KILIX_FIGHTER_ASSETS");
        setenv("KITTYFB_TRANSPORT","inline",1);
        unsetenv("KILIX_WRESTLING_ASSETS");
        unsetenv("KILIX_BOXING_ASSETS");
        execl(argv[1],argv[1],"--no-save","--no-audio","--no-pads",
              (char *)NULL);
        _exit(126);
    }
    bool ok=exchange(&pty,child);
    if (!ok) (void)kill(child,SIGKILL);
    int status=0;
    assert(waitpid(child,&status,0)==child);
    assert(ok && WIFEXITED(status) && WEXITSTATUS(status)==0);
    assert(!tcgetattr(pty.slave_fd,&after));
    assert(before.c_lflag==after.c_lflag && before.c_iflag==after.c_iflag &&
           before.c_oflag==after.c_oflag && before.c_cflag==after.c_cflag);
    kilix_test_pty_close(&pty);
    puts("PASS terminal startup retry, Kitty keys, resize, quit and mode restoration");
    return 0;
}
