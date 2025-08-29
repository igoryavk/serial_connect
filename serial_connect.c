#include <stdio.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <string.h>

int main()
{
    int fd;
    struct termios settings;

    printf("\033[32mПрограмма считывания параметров COM-порта\n\033[0m");

    fd = open("/dev/ttyUSB1", O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
        perror("Ошибка открытия порта");
        return 1;
    }
    
    tcgetattr(fd, &settings);
    
    // Настраиваем параметры скорости порта 
    cfsetispeed(&settings, B115200);
    cfsetospeed(&settings, B115200);

    //--Настройка управляющих флагов-- 
    
    // Настраиваем размер символа
    settings.c_cflag &= ~(CSIZE);
    settings.c_cflag |= CS8;

    // Настраиваем последовательный порт без контроля четности
    settings.c_cflag &= ~(PARENB);

    // Настраиваем использование одного стопового бита
    settings.c_cflag &= ~(CSTOPB);

    // Отключаем аппаратное управление потоком 
    settings.c_cflag &= ~(CRTSCTS);

    // Включаем флаг приема данных
    settings.c_cflag |= CREAD;

    // Включаем флаг игнорирования управляющих символов модема
    settings.c_cflag |= CLOCAL;

    //--Настройка флагов управления входными данными--
    
    // Отключаем программное управление потоком
    settings.c_iflag &= ~(IXON | IXOFF | IXANY);
    
    settings.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL);
    
    //--Настройка флагов управления ихсодящими данными--

    // Отключаем обработку выходных данных 
    settings.c_oflag &= ~OPOST;

    //--Настройка Локальных флагов управления --
    settings.c_lflag &= ~(ICANON | ECHO | ECHOE);

    settings.c_cc[VMIN] = 1;
    settings.c_cc[VTIME] = 0;

    if (tcsetattr(fd, TCSANOW, &settings) != 0) {
        perror("Ошибка настройки порта");
        close(fd);
        return 1;
    }

    char buf[256];
    int bytes;
    char output_buffer[512]; // Буфер для формирования вывода
    int output_pos = 0;

    while (1)
    {
        bytes = read(fd, buf, sizeof(buf) - 1);
        if (bytes < 0) {
            perror("Ошибка чтения");
            break;
        }
        
        buf[bytes] = '\0';
        
        // Обрабатываем каждый символ в буфере
        for (int j = 0; j < bytes; j++) {
            // Проверяем, начинается ли последовательность "plc"
            static int match_pos = 0;
            static const char *target = "Enter passphrase to stop autoboot";
            
            if (buf[j] == target[match_pos]) {
                match_pos++;
                if (match_pos == strlen(target)) {
                    // Нашли полное совпадение - выводим зеленым
                    if (output_pos > 0) {
                        output_buffer[output_pos] = '\0';
                        printf("%s", output_buffer);
                        output_pos = 0;
                    }
                    printf("\033[32m%s\033[0m", target);
                    match_pos = 0;
                }
            } else {
                // Не совпадает - сбрасываем счетчик совпадений
                if (match_pos > 0) {
                    // Выводим накопленные символы, которые частично совпадали
                    for (int k = 0; k < match_pos; k++) {
                        if (output_pos < sizeof(output_buffer) - 1) {
                            output_buffer[output_pos++] = target[k];
                        }
                    }
                    match_pos = 0;
                }
                
                // Добавляем текущий символ в буфер вывода
                if (output_pos < sizeof(output_buffer) - 1) {
                    output_buffer[output_pos++] = buf[j];
                }
            }
        }
        
        // Периодически выводим накопленные данные
        if (output_pos > 0 && output_pos % 50 == 0) {
            output_buffer[output_pos] = '\0';
            printf("%s", output_buffer);
            output_pos = 0;
        }
    }

    // Выводим оставшиеся данные перед закрытием
    if (output_pos > 0) {
        output_buffer[output_pos] = '\0';
        printf("%s", output_buffer);
    }

    close(fd);
    return 0;
}