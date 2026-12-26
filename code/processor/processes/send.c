#include <fcntl.h>           /* For O_* constants */
#include <sys/stat.h>        /* For mode constants */
#include <mqueue.h>
#include <stddef.h>

int main() {
  mqd_t q = mq_open("/foo", O_WRONLY | O_CREAT, S_IRWXU, NULL);
  mq_send(q, "hi", 3, 0);
  mq_close(q);
}
