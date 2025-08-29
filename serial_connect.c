#include <stdio.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>


int main()
{
    int fd;
    struct termios settings;

    printf("\033[32mПрограмма считывания параметров COM-порта\n\033[0m");

    fd=open("/dev/ttyUSB1",O_RDWR|O_NOCTTY|O_SYNC);
    
    tcgetattr(fd,&settings);
    
    //Настраиваем параметры скорости порта 
    cfsetispeed(&settings,B115200);
    cfsetospeed(&settings,B115200);

    //--Настройка управляющих флагов-- 
    
    //Настраиваем размер символа
    settings.c_cflag &= ~(CSIZE);
    settings.c_cflag |= CS8;

    //Настраиваем последовательный порт без контроля четности
    settings.c_cflag &= ~(PARENB);

    //Настраиваем использование одного стопового бита
    settings.c_cflag &= ~(CSTOPB);

    //Отключаем аппаратное управление потоком 
    settings.c_cflag &= ~(CRTSCTS);

    //Включаем флаг приема данных
    settings.c_cflag |= CREAD;

    //Включаем флаг игнорирования управляющих символов модема
    settings.c_cflag |= CLOCAL;

    //--Настройка флагов управления входными данными--
    
    //Отключаем программное управление потоком
    settings.c_iflag &= ~(IXON|IXOFF|IXANY);
    
    settings.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL);
    
    //--Настройка флагов управления ихсодящими данными--

    //Отключаем обработку выходных данных 
    settings.c_oflag &= ~OPOST;

    //--Настройка Локальных флагов управления --
    settings.c_lflag &= ~(ICANON | ECHO | ECHOE);

    settings.c_cc[VMIN]=1;
    settings.c_cc[VTIME]=0;

    tcsetattr(fd,TCSANOW,&settings);

    char buf[256];
    int bytes;

    const char *target="plc";
    int i=0;
    int follow=0;

    while (1)
    {
        bytes=read(fd,buf,sizeof(buf)-1);
        buf[bytes]='\0';

        if (buf[0]==target[i] && i<3)
        {
            printf("\033[31m%s\033[0m",buf);
            i++;
            follow=1;
        }
        else
        {
            printf("%s",buf);
            i=0;
        }
    }

    close(fd);
    
    
    



    return 0;
}