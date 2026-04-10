#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <strings.h>

#define BLOCKLEN 256
#define BAUDRATE B57600

int sendChar(int port)
{
  char sende_buffer[BLOCKLEN];
  int x;
  int bytes;

  for (x = 0; x <= BLOCKLEN - 1; x++)
  {
    sende_buffer[x] = 'U';
  }

  bytes = write(port, sende_buffer, BLOCKLEN);
  if (bytes != BLOCKLEN)
  {
    return 1;
  }
  return 0;
}

void xr232INIT(int fd)
{
  struct termios oldtio, newtio;
  tcgetattr(fd, &oldtio);
  bzero(&newtio, sizeof(newtio));
  /*
    BAUDRATE: Set bps rate.
    CRTSCTS : output hardware flow control
    CS8     : 8n1 (8bit, no parity, 1 stopbit)
    CLOCAL  : local connection, no modem control
    CREAD   : enable receiving characters
  */
  newtio.c_cflag = BAUDRATE | CRTSCTS | CS8 | CLOCAL | CREAD;
  newtio.c_oflag = 0;
  tcsetattr(fd, TCSANOW, &newtio);
  sleep(3);
}

void xr232REINIT(int port)
{
  int i = 0;
  i |= TIOCM_RTS; /* Pin RTS will be deactivated (-12V) */
  i |= TIOCM_DTR; /* Pin DTR will be deactivated (-12V) */
  ioctl(port, TIOCMBIC, &i);
}

int main(int argc, char **argv)
{
  if (argc < 2)
  {
    printf("Usage: xr232 <size_in_mb>\n");
    printf("Example: xr232 100  (creates a 100 MB entropy file)\n");
    return 1;
  }

  int num = atoi(argv[1]);
  if (num <= 0)
  {
    printf("ERROR! Size must be a positive number in MB.\n");
    return 1;
  }

  int bytes;
  char buffer[BLOCKLEN];
  unsigned long y = 0;
  unsigned long target = (unsigned long)1024 * 1024 * num;

  int port = open("/dev/ttyUSB0", O_RDWR | O_NOCTTY);
  if (port == -1)
  {
    printf("ERROR! No device found at /dev/ttyUSB0\n");
    return 1;
  }
  printf("Device found!\n");

  FILE *zfz_datei = fopen("raw_entropy_file.entr", "w+b");
  if (zfz_datei == NULL)
  {
    printf("ERROR! File not created!\n");
    close(port);
    return 1;
  }

  xr232INIT(port);
  printf("Starting entropy collection (%d MB target)...\n", num);

  while (1)
  {
    sendChar(port);
    usleep(2000);
    bytes = read(port, buffer, BLOCKLEN);
    if (bytes <= 0)
      continue;

    y += bytes;

    if (y >= 1024 * 1024)
      printf("collected: %lu MB\n", y / (1024 * 1024));
    else if (y >= 1024)
      printf("collected: %lu KB\n", y / 1024);
    else
      printf("collected: %lu bytes\n", y);

    fwrite(buffer, bytes, 1, zfz_datei);

    if (y >= target)
      break;
  }

  printf("...\n");
  xr232REINIT(port);
  close(port);
  fclose(zfz_datei);
  printf("Done! %lu MB written to raw_entropy_file.entr\n", y / (1024 * 1024));
  return 0;
}
