CFLAGS=-pthread -ggdb -Wall -Werror -O2
OBJECTS=mpsc.o
HEADERS=$(patsubst %.o,%.h,$(OBJECTS))
TESTS=test1 test2 test3 test4 test5 test6 test7 test8 test9 test10 test11 test12 test_multi

all: $(TESTS)

$(TESTS): %: %.o $(OBJECTS) $(HEADERS)
	$(CC) -o $@ $< $(OBJECTS)

$(OBJECTS): $(HEADERS)

clean:
	rm -f *.o $(TESTS)
