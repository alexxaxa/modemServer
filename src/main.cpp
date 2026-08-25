

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include <map>
#include <list>
#include <iostream>
#include <fstream>

#include "pattern.h"

#define MAX_LINE 256
#define TIME_OUT_READ 1000
/*

#define MAX_EXPECTATIONS 64
#define MAX_PATTERN 64
#define MAX_RESPONSE 256
*/

static	std::map<std::string, speed_t > ttySpeed = {
        {"1200", B1200},
		{"1800", B1800},
		{"2400", B2400},
		{"4800", B4800},
		{"9600", B9600},
		{"19200", B19200},
		{"38400", B38400},
		{"57600", B57600},
		{"115200", B115200},
		{"230400", B230400},
		{"1152000", B1152000}
    };

static uint64_t ts_last;

std::list<pattern *> listPattern;

//текущее время в mks
static uint64_t getTimeMks()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
	return(ts.tv_sec * 1000000 + ts.tv_nsec / 1000);
}

//загрузка конфигурации
bool loadConfig(const char *config_path)
{
	char buffer[MAX_LINE];
	FILE *file = fopen(config_path, "r");
    if (file == NULL) {
        printf("Ошибка открытия файла::%s\n", config_path);
        return false;
    }
	
    while (fgets(buffer, sizeof(buffer), file) != NULL) {
		char *pos = strpbrk(buffer, "=");
		if (!pos) continue; 
		pattern * patternCurr = new pattern;
		*pos = {0};									//разделяем строку на две
		patternCurr->createPattern(buffer, ++pos);
		listPattern.push_back(patternCurr);
    }

    fclose(file);
    return true;
}

//поиск ответа
std::string find_response(char * cmd)
{
	for( auto It : listPattern)
	{
		std::string res = It->patternCmp(cmd);
		if(!res.empty()) {
			return res;
		}
	}
	return("");
}


int main(int argc, char **argv) {
    char *tty_path = "/dev/ttyUSB0";
    const char *config_path = "../ATcom.txt";
	speed_t  ttyspeed = B9600;
	
	if(argc > 2) {
		tty_path = argv[1];
		auto it = ttySpeed.find(argv[2]);
		if (it != ttySpeed.end()) {
			ttyspeed = it->second;
		}
	}
	
    if (!loadConfig(config_path)) {
        fprintf(stderr, "Failed to load expectations\n");
        return EXIT_FAILURE;
    }
	//проверка на вызов теста
	if(argc == 2 && !strcmp(argv[1], "test")) {
		char buffer[MAX_LINE];
		bool testOK = false;
		
		FILE *file = fopen("../testATcom.txt", "r");
		if (file == NULL) {
			printf("Ошибка открытия файла::testATcom.txt\n");
			return false;
		}
		while (fgets(buffer, sizeof(buffer), file) != NULL) {
			char *pos = strpbrk(buffer, "=");
			if (!pos) continue; 
			*pos = {0};
			pos++;
			testOK = false;
			for(auto patternCurr : listPattern) {
				std::string answer = patternCurr->patternCmp(buffer);
				if(!answer.empty()) {
					testOK = true;
					printf("request:%s - answer:%s need:%s\n", buffer, answer.c_str(), pos);
					break;
				}
			}
			if(!testOK)
			{
				printf("request:%s - answer:%s need:%s\n", buffer, "", pos);
			}
		}

		fclose(file);
		return true;
	}

    int fd = open(tty_path, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        perror("open tty");
        return EXIT_FAILURE;
    }
	
	struct termios tty;
    if (tcgetattr(fd, &tty) != 0) {
        perror("tcgetattr");
        return -1;
    }
	
	if (cfsetospeed(&tty, ttyspeed) < 0 || cfsetispeed(&tty, ttyspeed) < 0) return -1;


    char buffer[MAX_LINE] = {0};
    size_t pos = 0;

    printf("start server on %s\n", tty_path);
	
	ts_last = getTimeMks();
	
    while (1) {
        ssize_t n = read(fd, buffer + pos, sizeof(buffer) - pos - 1);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                usleep(TIME_OUT_READ);
                continue;
            }
            perror("read");
            break;
        }
		
		if(n == 0)
		{
			if((getTimeMks() - ts_last) > TIME_OUT_READ * 10)
			{
				perror("read timeout");
			}
			usleep(1000);
            continue;
		}
		ts_last = getTimeMks();
        pos += n;
        buffer[pos] = '\0';

        /* Ищем полные строки, разделённые \r или \n */
        char *start = buffer;
        while (pos > 0) {
            char *eol = strpbrk(start, "\r\n");
            if (!eol) break; /* ждём больше данных */

            size_t len = eol - start;
            if (len > 0 && len < MAX_LINE) {
                char cmd[MAX_LINE] = {0};
                strncpy(cmd, start, len);
                cmd[len] = '\0';

                /* Убираем возможные \r\n из команды */
                size_t l = strlen(cmd);
////whay				
//                while (l > 0 && (cmd[l-1] == '\r' || cmd[l-1] == '\n')) {
//                    cmd[--l] = '\0';
//                }

                printf("Received: %s\n", cmd);

                std::string resp = find_response(cmd);
                if (!resp.empty()) {
                    write(fd, resp.c_str(), resp.size());
                }
            }

            start = eol + 1;
            pos -= (start - buffer);
            memmove(buffer, start, pos + 1);
        }
    }

    close(fd);
	for( auto It : listPattern)
	{
		delete (It);
	}
    return EXIT_SUCCESS;
}