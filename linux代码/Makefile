CC=gcc
#CC=arm-none-linux-gnueabi-gcc
AFLAGS= -c -g -m32
LDFLAGS= -lpthread -m32 -lpaho-mqtt3c -lrt -lm
OBJS=main.o  mqtt.o parse_config.o cJSON.o 

smart_home:$(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)
	
$(OBJS):%.o:%.c
	$(CC) $(AFLAGS) $< -o $@

.PHONY:clean lib
clean:
	rm *.o smart_home

lib:
	ar crs libmylib.a 
#gcc main.c -o server -L.. -lmylib -lpthread
